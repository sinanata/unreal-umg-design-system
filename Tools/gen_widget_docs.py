#!/usr/bin/env python3
"""
Generate docs/WIDGETS.md from the widget headers.

A hand-written property reference is wrong the moment someone adds a property
and forgets the doc - which is always, eventually. Reading the headers means
the reference cannot drift: the doc comment above a UPROPERTY *is* the
documentation, and it is right there when the property is edited.

`--check` regenerates and diffs, so a property that ships undocumented fails
the pre-PR gate rather than quietly rotting.

    python Tools/gen_widget_docs.py            # write docs/WIDGETS.md
    python Tools/gen_widget_docs.py --check    # fail if it would change

Four things this parser learned the hard way, each of which shipped a wrong
page before it was fixed:

  * A doc comment is bounded by its own `*/`. `/\\*\\*(.*?)\\*/` under DOTALL is
    not: it happily runs from one comment's opening, through a whole class
    body, to the closing `*/` of the *next* class - which is how DsToggle came
    to be documented with the source text of DsToggleBase.
  * A class body ends at its own closing brace, not where the next class's doc
    comment happens to start. Slicing on the latter dropped every property
    declared after the last comment in the class - DsListView::RowGap and all
    four of DsDragChip's were simply absent.
  * A widget's page has to carry what it inherits. The designer shows an
    inherited property in the same panel as a declared one, and a reader
    looking up DsToggle wants bIsChecked on the page they are reading.
  * A default is whatever the CDO ends up holding, which is the header's
    initializer only until a constructor overwrites it. Reading the header
    alone told DsScreen's page that it has a border and a Surface tier; its
    constructor sets neither.

`sanity_check` fails the run if the comment bounds regress, because the failure
mode is a plausible-looking page rather than a crash.
"""

from __future__ import annotations

import argparse
import re
import sys
from dataclasses import dataclass, field, replace
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
HEADERS = ROOT / "Source" / "UmgDesignSystem" / "Public" / "Widgets"
SOURCES = ROOT / "Source" / "UmgDesignSystem" / "Private" / "Widgets"
OUTPUT = ROOT / "docs" / "WIDGETS.md"


def doc_group(name: str) -> str:
    """A `/** ... */` comment that cannot run past its own terminator."""
    return rf"/\*\*(?P<{name}>(?:(?!\*/).)*)\*/"


CLASS_RE = re.compile(
    r"UCLASS\((?P<uclass>[^)]*)\)\s*"
    r"class\s+UMGDESIGNSYSTEM_API\s+(?P<name>U\w+)\s*:\s*public\s+(?P<base>\w+)")

PROPERTY_RE = re.compile(
    r"(?:" + doc_group("doc") + r"\s*)?"
    r"UPROPERTY\((?P<meta>(?:[^()]|\([^()]*\))*)\)\s*"
    r"(?P<type>[\w:<>,\s*]+?)\s+(?P<name>\w+)\s*(?:=\s*(?P<default>[^;]+))?;",
    re.DOTALL)

FUNCTION_RE = re.compile(
    r"(?:" + doc_group("doc") + r"\s*)?"
    r"UFUNCTION\((?P<meta>(?:[^()]|\([^()]*\))*)\)\s*"
    r"(?P<ret>[\w:<>,\s*&]+?)\s+(?P<name>\w+)\s*\((?P<args>[^()]*)\)",
    re.DOTALL)

# A constructor's `Member = Value;`, restricted to a plain value: anything with
# a call in it is setting stock-widget state rather than a documented default.
ASSIGN_RE = re.compile(r"^\s*(?P<name>\w+)\s*=\s*(?P<value>[\w:.+\-]+)\s*;", re.MULTILINE)

# Text that has no business appearing in prose: seeing it means a comment
# regex ran past the end of the comment it was reading.
LEAKED = ("UPROPERTY(", "UFUNCTION(", "GENERATED_BODY", "*/")


# ----------------------------------------------------------------------
# Reading C++
# ----------------------------------------------------------------------

def class_body(text: str, position: int) -> str:
    """
    The braced body of the class declared at `position`, brace-matched.

    Comments and literals are skipped so a brace inside either cannot end the
    body early.
    """
    open_brace = text.find("{", position)
    if open_brace < 0:
        return ""

    index, depth = open_brace, 0
    while index < len(text):
        pair = text[index:index + 2]
        if pair == "//":
            end = text.find("\n", index)
            index = len(text) if end < 0 else end + 1
            continue
        if pair == "/*":
            end = text.find("*/", index + 2)
            index = len(text) if end < 0 else end + 2
            continue
        if text[index] in "\"'":
            index = skip_literal(text, index)
            continue
        if text[index] == "{":
            depth += 1
        elif text[index] == "}":
            depth -= 1
            if depth == 0:
                return text[open_brace + 1:index]
        index += 1

    return text[open_brace + 1:]


def skip_literal(text: str, index: int) -> int:
    """The index just past the string or character literal starting here."""
    quote = text[index]
    index += 1
    while index < len(text):
        if text[index] == "\\":
            index += 2
            continue
        if text[index] == quote:
            return index + 1
        index += 1
    return index


def doc_before(text: str, position: int) -> str:
    """The `/** ... */` block immediately above `position`, if there is one."""
    head = text[:position].rstrip()
    if not head.endswith("*/"):
        return ""
    start = head.rfind("/**")
    # An earlier `*/` between the two would mean this is a different comment.
    if start < 0 or head.find("*/", start + 3) != len(head) - 2:
        return ""
    return head[start + 3:-2]


# ----------------------------------------------------------------------
# Turning comments into Markdown
# ----------------------------------------------------------------------

def comment_lines(raw: str) -> list[str]:
    """A block comment's lines with the leading ` * ` furniture removed."""
    lines = []
    for line in raw.splitlines():
        stripped = line.lstrip()
        if stripped.startswith("*"):
            stripped = stripped[1:]
            if stripped.startswith(" "):
                stripped = stripped[1:]
        else:
            stripped = line.strip()
        lines.append(stripped.rstrip())
    return lines


def clean_doc(raw: str | None) -> str:
    """Turn a C++ block comment into one paragraph of prose."""
    if not raw:
        return ""
    text = " ".join(line for line in comment_lines(raw) if line)
    return re.sub(r"\s+", " ", text).strip()


def format_doc(raw: str | None) -> list[str]:
    """
    A block comment as Markdown, keeping the shape the author gave it.

    Blank lines separate paragraphs and `-` starts a list item; flattening
    both into one run-on paragraph is what made DsModal's two-item list of
    design decisions unreadable.
    """
    if not raw:
        return []

    blocks: list[list[str]] = []       # each block is one paragraph or list item
    kinds: list[str] = []
    for line in comment_lines(raw):
        stripped = line.strip()
        if not stripped:
            blocks.append([])
            kinds.append("break")
            continue
        item = re.match(r"[-*]\s+(.*)", stripped)
        if item:
            blocks.append([item.group(1)])
            kinds.append("item")
        elif blocks and kinds[-1] in ("item", "text"):
            blocks[-1].append(stripped)
        else:
            blocks.append([stripped])
            kinds.append("text")

    out: list[str] = []
    previous = ""
    for block, kind in zip(blocks, kinds):
        if kind == "break":
            continue
        joined = re.sub(r"\s+", " ", " ".join(block)).strip()
        if not joined:
            continue
        # Markdown needs a blank line where the kind of block changes.
        if out and not (previous == "item" and kind == "item"):
            out.append("")
        out.append(f"- {joined}" if kind == "item" else joined)
        previous = kind
    return out


def first_sentence(text: str) -> str:
    if not text:
        return ""
    match = re.search(r"^(.*?[.!?])(?:\s|$)", text)
    return (match.group(1) if match else text).strip()


def cell(text: str) -> str:
    """Prose safe to drop into a table cell."""
    return text.replace("|", r"\|")


# ----------------------------------------------------------------------
# Model
# ----------------------------------------------------------------------

@dataclass
class Member:
    name: str
    type: str
    default: str
    doc: str


@dataclass
class Call:
    signature: str
    doc: str


@dataclass
class Widget:
    name: str
    base: str
    doc: str
    abstract: bool = False
    properties: list[Member] = field(default_factory=list)
    events: list[Member] = field(default_factory=list)
    functions: list[Call] = field(default_factory=list)
    # Constructor assignments, including to properties this class inherits.
    defaults: dict = field(default_factory=dict)


def constructor_defaults(source: str, class_name: str) -> dict[str, str]:
    """
    Defaults a class's constructor writes over its header initializers.

    UDsScreen declares nothing and configures everything this way; a page that
    reads only the header says it has a border, which it does not.
    """
    match = re.search(rf"\b{re.escape(class_name)}::{re.escape(class_name)}\s*\(", source)
    if not match:
        return {}
    return {assign.group("name"): assign.group("value")
            for assign in ASSIGN_RE.finditer(class_body(source, match.end()))}


def parse(path: Path, source: str = "") -> list[Widget]:
    text = path.read_text(encoding="utf-8")
    widgets: list[Widget] = []

    for match in CLASS_RE.finditer(text):
        body = class_body(text, match.end())
        widget = Widget(
            name=match.group("name"),
            base=match.group("base"),
            doc=doc_before(text, match.start()),
            abstract=bool(re.search(r"\bAbstract\b", match.group("uclass"))))
        overrides = constructor_defaults(source, widget.name) if source else {}
        widget.defaults = overrides

        for prop in PROPERTY_RE.finditer(body):
            meta = prop.group("meta")
            member = Member(
                name=prop.group("name"),
                type=" ".join(prop.group("type").split()),
                default=overrides.get(prop.group("name"),
                                      (prop.group("default") or "").strip()),
                doc=first_sentence(clean_doc(prop.group("doc"))))
            if "BlueprintAssignable" in meta:
                widget.events.append(member)
            elif "EditAnywhere" in meta or "BlueprintRead" in meta:
                widget.properties.append(member)

        for func in FUNCTION_RE.finditer(body):
            meta = func.group("meta")
            if "BlueprintCallable" not in meta and "BlueprintPure" not in meta:
                continue
            returns = " ".join(func.group("ret").split())
            args = " ".join(func.group("args").split())
            # `void` on a setter is noise; a return type anywhere else is not.
            prefix = "" if returns == "void" else f"{returns} "
            widget.functions.append(Call(
                f"{prefix}{func.group('name')}({args})",
                first_sentence(clean_doc(func.group("doc")))))

        widgets.append(widget)

    return widgets


def ancestors(widget: Widget, registry: dict[str, Widget]) -> list[Widget]:
    """Bases declared in this plugin, furthest first."""
    chain: list[Widget] = []
    seen = {widget.name}
    base = registry.get(widget.base)
    while base is not None and base.name not in seen:
        chain.append(base)
        seen.add(base.name)
        base = registry.get(base.base)
    return list(reversed(chain))


def with_inherited(widget: Widget, registry: dict[str, Widget], attribute: str) -> list:
    """
    A widget's members plus everything it inherits, base-first.

    Insertion order survives a re-assignment, so a subclass that redeclares a
    name replaces the entry without moving it.
    """
    merged: dict[str, object] = {}
    for owner in ancestors(widget, registry) + [widget]:
        for member in getattr(owner, attribute):
            key = member.name if isinstance(member, Member) else member.signature
            merged[key] = member
    return list(merged.values())


# ----------------------------------------------------------------------
# Rendering
# ----------------------------------------------------------------------

PREAMBLE = """\
Every widget here appears in the UMG designer under the **Design System**
category - bar those marked *abstract*, which are bases you subclass rather than
place - resolves its look from the active `UDsTheme`, and re-styles itself when
the theme changes. Sizes come from `UDsTheme::Metrics` and scale with the theme's
density, so none of the numbers below are fixed.

Each entry lists everything that widget offers, inherited members included: the
designer shows them in one panel, and so does this.

Every event below has a native C++ mirror beside it - `OnClicked` and
`OnClickedNative` - so C++ can bind a lambda where Blueprint binds a `UFUNCTION`.
A widget whose event comes from the stock widget underneath it (`DsSlider`,
`DsDropdown`) has neither, and lists no events here."""


def anchor(name: str) -> str:
    return f"#{name.lower()}"


def render(all_widgets: dict[str, list[Widget]], registry: dict[str, Widget]) -> str:
    out: list[str] = []
    out.append("# Widgets")
    out.append("")
    out.append("<!-- Generated by Tools/gen_widget_docs.py. Do not edit by hand:")
    out.append("     the doc comments in Source/UmgDesignSystem/Public/Widgets/*.h are the source,")
    out.append("     and `python Tools/gen_widget_docs.py --check` fails if they disagree. -->")
    out.append("")
    out.append(PREAMBLE)
    out.append("")

    # A table of contents, because this file is long by design.
    out.append("## Contents")
    out.append("")
    for path in sorted(all_widgets):
        for widget in all_widgets[path]:
            suffix = " (abstract)" if widget.abstract else ""
            out.append(f"- [{widget.name}]({anchor(widget.name)}){suffix}")
    out.append("")

    for path in sorted(all_widgets):
        for widget in all_widgets[path]:
            out.extend(render_widget(widget, registry))

    return "\n".join(out).rstrip() + "\n"


def render_widget(widget: Widget, registry: dict[str, Widget]) -> list[str]:
    out = [f"## {widget.name}", ""]

    base = f"[`{widget.base}`]({anchor(widget.base)})" if widget.base in registry \
        else f"`{widget.base}`"
    extends = f"*Extends {base}."
    if widget.abstract:
        extends += " Abstract - subclass it; it has no palette entry of its own."
    out.append(extends + "*")
    out.append("")

    doc = format_doc(widget.doc)
    if doc:
        out.extend(doc)
        out.append("")

    # A constructor override reaches inherited properties too: DsScreen turns
    # off the border it inherits from DsSurface without redeclaring it.
    properties = [replace(member, default=widget.defaults.get(member.name, member.default))
                  for member in with_inherited(widget, registry, "properties")]
    if properties:
        out.append("| Property | Type | Default | Notes |")
        out.append("| --- | --- | --- | --- |")
        for member in properties:
            default = f"`{member.default}`" if member.default else ""
            out.append(f"| `{member.name}` | `{member.type}` | {default} "
                       f"| {cell(member.doc)} |")
        out.append("")

    events = with_inherited(widget, registry, "events")
    if events:
        if any(event.doc for event in events):
            out.append("**Events:**")
            out.append("")
            for event in events:
                out.append(f"- `{event.name}`" + (f" - {event.doc}" if event.doc else ""))
        else:
            out.append("**Events:** " + ", ".join(f"`{e.name}`" for e in events))
        out.append("")

    functions = with_inherited(widget, registry, "functions")
    if functions:
        out.append("**Blueprint API:**")
        out.append("")
        for call in functions:
            out.append(f"- `{call.signature}`" + (f" - {call.doc}" if call.doc else ""))
        out.append("")

    return out


# ----------------------------------------------------------------------

def sanity_check(widgets: list[Widget]) -> list[str]:
    """Catch a parse that produced plausible-looking nonsense."""
    problems: list[str] = []
    for widget in widgets:
        texts = [("class doc", clean_doc(widget.doc))]
        texts += [(f"{m.name}", m.doc) for m in widget.properties + widget.events]
        texts += [(f"{c.signature}", c.doc) for c in widget.functions]
        for where, text in texts:
            for marker in LEAKED:
                if marker in text:
                    problems.append(
                        f"{widget.name}: {where} contains '{marker}' - "
                        "a comment regex ran past the end of its comment")
                    break
    return problems


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--check", action="store_true",
                        help="exit non-zero if the file would change")
    args = parser.parse_args()

    if not HEADERS.is_dir():
        print(f"gen_widget_docs: no headers at {HEADERS}", file=sys.stderr)
        return 2

    all_widgets: dict[str, list[Widget]] = {}
    for header in sorted(HEADERS.glob("Ds*.h")):
        source = SOURCES / f"{header.stem}.cpp"
        widgets = parse(header, source.read_text(encoding="utf-8") if source.exists() else "")
        if widgets:
            all_widgets[header.name] = widgets

    flat = [w for widgets in all_widgets.values() for w in widgets]
    registry = {w.name: w for w in flat}

    problems = sanity_check(flat)
    if problems:
        for problem in problems:
            print(f"gen_widget_docs: {problem}", file=sys.stderr)
        return 2

    rendered = render(all_widgets, registry)
    count = len(flat)

    if args.check:
        current = OUTPUT.read_text(encoding="utf-8") if OUTPUT.exists() else ""
        if current.replace("\r\n", "\n") != rendered:
            print("gen_widget_docs: docs/WIDGETS.md is out of date - "
                  "run `python Tools/gen_widget_docs.py` and commit the result", file=sys.stderr)
            return 1
        print(f"gen_widget_docs: up to date ({count} widgets)")
        return 0

    OUTPUT.parent.mkdir(parents=True, exist_ok=True)
    with open(OUTPUT, "w", encoding="utf-8", newline="\n") as handle:
        handle.write(rendered)
    print(f"gen_widget_docs: wrote {OUTPUT.relative_to(ROOT)} ({count} widgets)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
