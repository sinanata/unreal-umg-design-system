#!/usr/bin/env python3
"""
Enforce the design system's own rules on its own source.

AGENTS.md states these rules in prose and CONTRIBUTING.md repeats them; this
turns them into something a pull request either passes or does not. Every check
here exists because breaking it produced a real bug, a real inconsistency, or a
real review comment.

Runs in a second and needs no engine, so it is the first thing to run on a
change and the cheapest gate on a pull request.

    python Tools/lint_ds.py            # check
    python Tools/lint_ds.py --list     # show what is checked and why
"""

from __future__ import annotations

import argparse
import re
import sys
from dataclasses import dataclass, field
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
RUNTIME = ROOT / "Source" / "UmgDesignSystem"
WIDGETS_PUBLIC = RUNTIME / "Public" / "Widgets"
WIDGETS_PRIVATE = RUNTIME / "Private" / "Widgets"
STYLES_CPP = RUNTIME / "Private" / "DsStyles.cpp"

EVENT_RE = re.compile(r"UPROPERTY\([^)]*BlueprintAssignable[^)]*\)\s*\w+\s+(?P<name>\w+)\s*;")

# Files that legitimately carry raw values: the palette itself has to be
# authored somewhere, and the gallery composes a demo layout rather than a
# component.
# The palette has to be authored somewhere: these files ARE the source of the
# colour values, so a literal in them is the point rather than a violation.
PALETTE_SOURCES = {"DsTheme.cpp", "DsMetrics.h", "DsTypes.h", "DsGalleryPalettes.cpp"}
# FDsThemeEvents::Broadcast is the one place allowed to touch the delegate.
BROADCAST_OWNER = "DsTheme.cpp"
LAYOUT_SOURCES = {"DsGalleryWidget.cpp", "DsGalleryPalettes.cpp"}


@dataclass
class Problem:
    path: Path
    line: int
    rule: str
    message: str

    def __str__(self) -> str:
        rel = self.path.relative_to(ROOT)
        return f"{rel}:{self.line}: [{self.rule}] {self.message}"


@dataclass
class Linter:
    problems: list[Problem] = field(default_factory=list)

    def fail(self, path: Path, line: int, rule: str, message: str) -> None:
        self.problems.append(Problem(path, line, rule, message))

    # ------------------------------------------------------------------
    # Rules
    # ------------------------------------------------------------------

    def check_palette_category(self, header: Path, text: str) -> None:
        """
        Every placeable widget lands in one designer palette group.

        Without this the system arrives in a project scattered through Epic's
        own categories, and the "drop Ds widgets in" pitch stops being true.
        """
        classes = re.findall(r"class UMGDESIGNSYSTEM_API (U\w+)\s*:\s*public\s+(\w+)", text)
        if not classes:
            return
        placeable = [name for name, _ in classes
                     if "UCLASS(Abstract)" not in text.split(f"class UMGDESIGNSYSTEM_API {name}")[0][-80:]]
        if placeable and "GetPaletteCategory" not in text:
            self.fail(header, 1, "palette-category",
                      f"{', '.join(placeable)} must override GetPaletteCategory (WITH_EDITOR)")

    def check_native_event_mirrors(self, header: Path, text: str) -> None:
        """
        Every event has a C++ mirror, fired from every path the dynamic one is.

        A dynamic delegate binds a UFUNCTION and nothing else, so a screen
        holding a list of controls cannot tell which one fired without a member
        per row; the mirror is what lets a lambda capture the row instead. It
        is worth nothing if one code path forgets it - a radio unchecked by its
        own group is such a path, and a listener that missed it would see two
        options come on and none go off.

        Pairing is checked per file rather than per class, because one widget
        family lives in one header.
        """
        source = WIDGETS_PRIVATE / f"{header.stem}.cpp"
        source_text = source.read_text(encoding="utf-8") if source.exists() else ""

        for match in EVENT_RE.finditer(text):
            name = match.group("name")
            mirror = f"{name}Native"
            if not re.search(rf"\b{mirror}\s*;", text):
                self.fail(header, text.count("\n", 0, match.start()) + 1, "native-mirror",
                          f"'{name}' has no '{mirror}' beside it - C++ cannot bind "
                          "a lambda to a dynamic delegate")
                continue
            fired = len(re.findall(rf"(?<!\w){name}\.Broadcast\(", source_text))
            mirrored = len(re.findall(rf"(?<!\w){mirror}\.Broadcast\(", source_text))
            if fired != mirrored:
                self.fail(source, 1, "native-mirror",
                          f"'{name}' broadcasts from {fired} place(s) and '{mirror}' "
                          f"from {mirrored} - a C++ listener would miss a path")

    def check_theme_binding_pairs(self, source: Path, text: str) -> None:
        """
        Subscribe in RebuildWidget, unsubscribe in ReleaseSlateResources.

        A widget that subscribes and never unsubscribes leaves the global theme
        delegate calling into a dead Slate tree on the next palette swap.
        """
        binds = text.count("ThemeBinding.Bind(")
        unbinds = text.count("ThemeBinding.Unbind()")
        if binds and not unbinds:
            self.fail(source, 1, "theme-binding",
                      "ThemeBinding.Bind without a matching Unbind in ReleaseSlateResources")
        if unbinds and not binds:
            self.fail(source, 1, "theme-binding",
                      "ThemeBinding.Unbind without a Bind - dead code, or a missing subscription")

    def check_exposed_slots_cleared(self, source: Path, text: str) -> None:
        """
        A slot pointer taken with .Expose() dies with the panel that owns it.

        This one is not hypothetical: leaving GlassSlot set in DsSearchBox
        crashed the ConstructAll test with "The FChildren is destroyed" the
        first time the suite ran.
        """
        exposed = set(re.findall(r"\.Expose\((\w+)\)", text))
        if not exposed:
            return

        # Only UWidget members are at risk. A slot pointer held by a Slate
        # widget dies with the widget that owns it and can never outlive its
        # panel; the danger is specifically a UObject holding a pointer into a
        # Slate tree that ReleaseSlateResources just tore down.
        header = WIDGETS_PUBLIC / f"{source.stem}.h"
        header_text = header.read_text(encoding="utf-8") if header.exists() else ""
        exposed = {name for name in exposed
                   if re.search(rf"FSlot\s*\*\s*{re.escape(name)}", header_text)}
        if not exposed:
            return

        release = text.split("ReleaseSlateResources")
        if len(release) < 2:
            self.fail(source, 1, "exposed-slot",
                      f"exposes slot pointer(s) {sorted(exposed)} but has no ReleaseSlateResources")
            return
        body = release[-1]
        for name in sorted(exposed):
            if f"{name} = nullptr" not in body:
                self.fail(source, 1, "exposed-slot",
                          f"'{name}' is exposed but never set to nullptr in ReleaseSlateResources; "
                          "the next SynchronizeProperties would write through a dangling pointer")

    def check_no_literal_colors(self, source: Path, text: str) -> None:
        """
        Widgets read colours from the theme; they never author them.

        The exceptions are deliberate and few: fully transparent, and the
        white/black used as a tint identity in raw paint code.
        """
        if source.name in PALETTE_SOURCES:
            return
        for index, line in enumerate(text.splitlines(), start=1):
            if line.lstrip().startswith("//") or line.lstrip().startswith("*"):
                continue
            for match in re.finditer(r"(?<![\w:])FLinearColor\s*\(([^)]*)\)", line):
                args = match.group(1).strip()
                if not args:
                    continue
                # TFunction<FLinearColor(const UDsTheme&)> is a type, not a value.
                if re.search(r"[A-Za-z_]\w*\s*[&*]|const", args):
                    continue
                numbers = [a.strip() for a in args.split(",")]
                if all(n in {"0.0f", "0", "1.0f", "1"} for n in numbers if n):
                    continue
                self.fail(source, index, "literal-color",
                          f"literal colour FLinearColor({args}) - resolve a token instead")
            if re.search(r"UDsTheme::Hex\s*\(\s*0x", line) and source.name not in PALETTE_SOURCES:
                self.fail(source, index, "literal-color",
                          "hex colour outside the palette - add a token to UDsTheme instead")

    def check_no_metric_literals(self, text: str) -> None:
        """
        The stylesheet layer reads every size from the theme.

        This is the rule the system broke against itself in 0.1.0: control
        heights, icon sizes, and toggle geometry were literals inside
        FDsStyles, which is why density and touch targets were impossible.
        """
        allowed = {"0.0f", "1.0f", "0.5f", "2.0f"}  # identities, halves, and doubling
        for index, line in enumerate(text.splitlines(), start=1):
            stripped = line.strip()
            if stripped.startswith("//") or stripped.startswith("*") or stripped.startswith("/*"):
                continue
            for match in re.finditer(r"(?<![\w.])(\d+\.\d+f)", line):
                if match.group(1) not in allowed:
                    self.fail(STYLES_CPP, index, "metric-literal",
                              f"numeric literal {match.group(1)} in the style layer - "
                              "add it to FDsMetrics and read it from the theme")

    def check_no_direct_broadcast(self, source: Path, text: str) -> None:
        """
        Signal through FDsThemeEvents::Broadcast, not the delegate.

        The revision counter that lets widgets skip redundant restyles is
        bumped in Broadcast(); going straight to the delegate leaves every
        cached style stale and every early-out wrong.
        """
        if source.name == BROADCAST_OWNER:
            return
        for index, line in enumerate(text.splitlines(), start=1):
            if "OnThemeChanged.Broadcast()" in line and "FDsThemeEvents::Broadcast" not in line:
                self.fail(source, index, "broadcast-routing",
                          "call FDsThemeEvents::Broadcast() / RequestBroadcast() rather than "
                          "broadcasting the delegate directly")

    def check_no_shadowed_slot(self, source: Path, text: str) -> None:
        """
        A local named 'Slot' shadows UUserWidget::Slot and fails the build.

        Warnings are errors here, so this is a compile break rather than a
        style note - and it is easy to reintroduce.
        """
        for index, line in enumerate(text.splitlines(), start=1):
            if re.search(r"^\s*(?:const\s+)?\w[\w:<>*&\s]*\s+Slot\s*(?:=|;)", line):
                self.fail(source, index, "shadowed-slot",
                          "local named 'Slot' shadows UUserWidget::Slot (C4458, warnings-as-errors)")

    def check_accessibility(self, source: Path, text: str) -> None:
        """
        A widget that shows text should say what it is to a screen reader.

        Not every widget needs a label, so this only asks that a widget which
        builds an STextBlock has thought about it one way or the other.
        """
        if "SNew(STextBlock)" not in text and "SAssignNew(" not in text:
            return
        if "DsAccessibility::" in text:
            return
        if source.name in LAYOUT_SOURCES:
            return
        self.fail(source, 1, "accessibility",
                  "builds text but never calls DsAccessibility - label it, or mark it decorative")

    # ------------------------------------------------------------------

    def run(self) -> int:
        for header in sorted(WIDGETS_PUBLIC.glob("*.h")):
            text = header.read_text(encoding="utf-8")
            self.check_palette_category(header, text)
            self.check_no_literal_colors(header, text)
            self.check_native_event_mirrors(header, text)

        for source in sorted(WIDGETS_PRIVATE.glob("*.cpp")):
            text = source.read_text(encoding="utf-8")
            self.check_theme_binding_pairs(source, text)
            self.check_exposed_slots_cleared(source, text)
            self.check_no_literal_colors(source, text)
            self.check_no_direct_broadcast(source, text)
            self.check_no_shadowed_slot(source, text)
            self.check_accessibility(source, text)

        for source in sorted((RUNTIME / "Private").glob("*.cpp")):
            text = source.read_text(encoding="utf-8")
            self.check_no_direct_broadcast(source, text)
            self.check_no_shadowed_slot(source, text)

        if STYLES_CPP.exists():
            self.check_no_metric_literals(STYLES_CPP.read_text(encoding="utf-8"))

        if not self.problems:
            print("lint_ds: clean")
            return 0

        by_rule: dict[str, int] = {}
        for problem in self.problems:
            print(problem)
            by_rule[problem.rule] = by_rule.get(problem.rule, 0) + 1

        print()
        print(f"lint_ds: {len(self.problems)} problem(s)")
        for rule, count in sorted(by_rule.items()):
            print(f"  {rule}: {count}")
        return 1


RULES = """
palette-category   every placeable widget overrides GetPaletteCategory
native-mirror      every event has a C++ mirror, fired wherever the dynamic one is
theme-binding      ThemeBinding.Bind is paired with Unbind
exposed-slot       .Expose()d slot pointers are nulled in ReleaseSlateResources
literal-color      widgets read colours from tokens, never author them
metric-literal     the style layer has no numeric literals; sizes are tokens
broadcast-routing  theme changes go through FDsThemeEvents::Broadcast
shadowed-slot      no local named 'Slot' (C4458 with warnings-as-errors)
accessibility      a widget that shows text labels it or marks it decorative
"""


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--list", action="store_true", help="print the rules and exit")
    args = parser.parse_args()

    if args.list:
        print(RULES.strip())
        return 0

    if not RUNTIME.exists():
        print(f"lint_ds: cannot find {RUNTIME}", file=sys.stderr)
        return 2

    return Linter().run()


if __name__ == "__main__":
    raise SystemExit(main())
