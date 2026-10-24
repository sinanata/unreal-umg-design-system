#!/usr/bin/env python3
"""
Check that every icon in the set can actually be used by the design system.

The icons are not imported assets - Slate rasterizes the SVG file directly, and
the tint cascade multiplies the theme colour into whatever the file draws. That
makes two things load-bearing in a way a picture of the icon does not show:

  * **White fill.** A black-fill icon renders black no matter what tone you set,
    and the failure is invisible on a dark screenshot.
  * **A square viewBox.** The rasterizer sizes by the box, so a non-square or
    absent one silently distorts the glyph at some sizes and not others.

Both have shipped as bugs in icon sets before. This catches them in a second,
without an engine.

    python Tools/validate_svg.py
"""

from __future__ import annotations

import re
import sys
import xml.etree.ElementTree as ET
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
ICONS = ROOT / "Resources" / "Icons"

SVG_NS = "{http://www.w3.org/2000/svg}"
NAME_PATTERN = re.compile(r"^[a-z][a-z0-9_]*$")
# Anything that reads as white; the tint multiplies, so only white passes through.
WHITE = {"white", "#fff", "#ffffff", "#FFF", "#FFFFFF"}
MAX_BYTES = 16 * 1024
# The set is drawn to one hand: a 24-unit box, and lines no thinner than a
# detail and no fatter than a handle. A script cannot judge a drawing, but it
# can hold the two rules that make icons from different sittings sit together.
GRID = 24.0
STROKE_RANGE = (1.0, 5.0)


def check(path: Path) -> list[str]:
    problems: list[str] = []
    name = path.stem

    if not NAME_PATTERN.match(name):
        problems.append("name must be snake_case, starting with a letter")

    size = path.stat().st_size
    if size > MAX_BYTES:
        problems.append(f"{size} bytes is over the {MAX_BYTES} budget - simplify the paths")

    try:
        root = ET.parse(path).getroot()
    except ET.ParseError as error:
        return problems + [f"is not valid XML: {error}"]

    if not root.tag.endswith("svg"):
        return problems + ["root element is not <svg>"]

    box = root.get("viewBox")
    if not box:
        problems.append("has no viewBox - the rasterizer cannot size it")
    else:
        parts = box.replace(",", " ").split()
        if len(parts) != 4:
            problems.append(f"viewBox '{box}' is malformed")
        else:
            try:
                width, height = float(parts[2]), float(parts[3])
                if abs(width - height) > 0.01:
                    problems.append(f"viewBox is {width}x{height}; icons must be square")
                elif abs(width - GRID) > 0.01:
                    problems.append(
                        f"viewBox is {width:g} units; the set is drawn on a {GRID:g}-unit box "
                        "so that one stroke weight means one thing")
            except ValueError:
                problems.append(f"viewBox '{box}' has non-numeric values")

    # Every colour the file paints with, whether as a fill or a stroke.
    # Both are valid: the rasterizer strokes paths, and the tint multiplies the
    # rasterized result rather than any single paint attribute - so an outline
    # icon tints exactly like a solid one.
    paints: set[str] = set()
    has_geometry = False
    for element in root.iter():
        tag = element.tag.replace(SVG_NS, "")
        if tag not in {"path", "circle", "rect", "ellipse", "polygon", "polyline", "line"}:
            continue
        has_geometry = True
        for attribute in ("fill", "stroke"):
            value = element.get(attribute)
            if value and value.lower() != "none":
                paints.add(value)
        weight = element.get("stroke-width")
        if weight and element.get("stroke", "none").lower() != "none":
            try:
                if not STROKE_RANGE[0] <= float(weight) <= STROKE_RANGE[1]:
                    problems.append(
                        f"stroke-width {weight} is outside {STROKE_RANGE[0]:g}-{STROKE_RANGE[1]:g}; "
                        "a line that thin vanishes at 16px and one that fat is a shape")
            except ValueError:
                problems.append(f"stroke-width '{weight}' is not a number")
        style = element.get("style", "")
        for match in re.finditer(r"(?:fill|stroke)\s*:\s*([^;]+)", style):
            value = match.group(1).strip()
            if value.lower() != "none":
                paints.add(value)

    if not has_geometry:
        problems.append("draws nothing")

    non_white = {p for p in paints if p.lower() not in {w.lower() for w in WHITE}}
    if non_white:
        problems.append(
            f"paints with {sorted(non_white)} - icons must be white so the theme tint "
            "multiplies through; a coloured icon ignores its tone entirely")
    if has_geometry and not paints:
        problems.append(
            "paints nothing - every shape has fill=none and no stroke, so the icon is invisible")

    return problems


def main() -> int:
    if not ICONS.is_dir():
        print(f"validate_svg: no icon directory at {ICONS}", file=sys.stderr)
        return 2

    files = sorted(ICONS.glob("*.svg"))
    if not files:
        print("validate_svg: no icons found", file=sys.stderr)
        return 2

    failures = 0
    for path in files:
        for problem in check(path):
            print(f"{path.relative_to(ROOT)}: {problem}")
            failures += 1

    stray = [p for p in ICONS.iterdir() if p.is_file() and p.suffix.lower() != ".svg"]
    for path in stray:
        print(f"{path.relative_to(ROOT)}: only .svg files belong in the icon set")
        failures += 1

    if failures:
        print(f"\nvalidate_svg: {failures} problem(s) across {len(files)} icons")
        return 1

    print(f"validate_svg: {len(files)} icons, all valid")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
