#!/usr/bin/env python3
"""
Golden-image regression for the gallery.

`Ds.Gallery shotquit` already produces exactly the artefact this needs: one PNG
containing every widget in every variant. Diffing it against a committed
reference catches the class of bug that compiles perfectly and looks wrong -
the white-on-white toggle that shipped in 0.1.0 being the precedent.

Deliberately dependency-free: it reads PNGs with the standard library rather
than requiring Pillow on every contributor's machine and every CI runner.
Comparison is per-pixel with a tolerance, because font rasterization differs by
a hair across driver versions and an exact match would cry wolf.

    python Tools/compare_screenshots.py current.png --reference docs/screenshots/gallery-dark.png
    python Tools/compare_screenshots.py current.png --reference ref.png --update
"""

from __future__ import annotations

import argparse
import shutil
import struct
import sys
import zlib
from pathlib import Path


def read_png(path: Path) -> tuple[int, int, bytes]:
    """Decode a PNG to (width, height, RGBA bytes). Enough of the format for this job."""
    data = path.read_bytes()
    if data[:8] != b"\x89PNG\r\n\x1a\n":
        raise ValueError(f"{path} is not a PNG")

    pos = 8
    width = height = 0
    depth = colour = 0
    idat = bytearray()
    palette = b""

    while pos < len(data):
        (length,) = struct.unpack(">I", data[pos:pos + 4])
        kind = data[pos + 4:pos + 8]
        body = data[pos + 8:pos + 8 + length]
        pos += 12 + length

        if kind == b"IHDR":
            width, height, depth, colour = struct.unpack(">IIBB", body[:10])
            if depth != 8:
                raise ValueError(f"{path}: only 8-bit PNGs are supported (got {depth})")
        elif kind == b"PLTE":
            palette = body
        elif kind == b"IDAT":
            idat += body
        elif kind == b"IEND":
            break

    channels = {0: 1, 2: 3, 3: 1, 4: 2, 6: 4}.get(colour)
    if channels is None:
        raise ValueError(f"{path}: unsupported colour type {colour}")

    raw = zlib.decompress(bytes(idat))
    stride = width * channels
    out = bytearray()
    previous = bytearray(stride)
    offset = 0

    for _ in range(height):
        filter_type = raw[offset]
        offset += 1
        line = bytearray(raw[offset:offset + stride])
        offset += stride

        # The five PNG scanline filters, in the order the spec numbers them.
        if filter_type == 1:
            for i in range(channels, stride):
                line[i] = (line[i] + line[i - channels]) & 0xFF
        elif filter_type == 2:
            for i in range(stride):
                line[i] = (line[i] + previous[i]) & 0xFF
        elif filter_type == 3:
            for i in range(stride):
                left = line[i - channels] if i >= channels else 0
                line[i] = (line[i] + ((left + previous[i]) >> 1)) & 0xFF
        elif filter_type == 4:
            for i in range(stride):
                a = line[i - channels] if i >= channels else 0
                b = previous[i]
                c = previous[i - channels] if i >= channels else 0
                p = a + b - c
                pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
                pred = a if (pa <= pb and pa <= pc) else (b if pb <= pc else c)
                line[i] = (line[i] + pred) & 0xFF
        elif filter_type != 0:
            raise ValueError(f"{path}: unknown scanline filter {filter_type}")

        previous = line
        out += line

    # Normalise everything to RGBA so the comparison has one shape to handle.
    rgba = bytearray()
    for i in range(width * height):
        pixel = out[i * channels:(i + 1) * channels]
        if colour == 6:
            rgba += pixel
        elif colour == 2:
            rgba += pixel + b"\xff"
        elif colour == 0:
            rgba += bytes([pixel[0]] * 3) + b"\xff"
        elif colour == 4:
            rgba += bytes([pixel[0]] * 3) + bytes([pixel[1]])
        elif colour == 3:
            index = pixel[0] * 3
            rgba += palette[index:index + 3] + b"\xff"

    return width, height, bytes(rgba)


def compare(current: Path, reference: Path, channel_tolerance: int,
            pixel_budget: float) -> int:
    cw, ch, cpix = read_png(current)
    rw, rh, rpix = read_png(reference)

    if (cw, ch) != (rw, rh):
        print(f"FAIL size: {cw}x{ch} against a {rw}x{rh} reference.")
        print("      A size change is almost always a layout regression, not a rendering one.")
        return 1

    differing = 0
    worst = 0
    total = cw * ch
    for i in range(0, total * 4, 4):
        for c in range(3):  # alpha is forced opaque by the capture path
            delta = abs(cpix[i + c] - rpix[i + c])
            if delta > worst:
                worst = delta
            if delta > channel_tolerance:
                differing += 1
                break

    ratio = differing / total if total else 0.0
    print(f"{cw}x{ch}: {differing} of {total} pixels differ ({ratio:.4%}), "
          f"largest channel delta {worst}")

    if ratio > pixel_budget:
        print(f"FAIL: over the {pixel_budget:.2%} budget.")
        print("      If the change is intended, re-run with --update and commit the reference.")
        return 1

    print("PASS")
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("current", type=Path, help="freshly captured screenshot")
    parser.add_argument("--reference", type=Path, required=True, help="committed reference")
    parser.add_argument("--tolerance", type=int, default=8,
                        help="per-channel tolerance, 0-255 (default 8)")
    parser.add_argument("--budget", type=float, default=0.002,
                        help="fraction of pixels allowed to differ (default 0.002)")
    parser.add_argument("--update", action="store_true",
                        help="overwrite the reference with the current capture")
    args = parser.parse_args()

    if not args.current.exists():
        print(f"compare_screenshots: {args.current} does not exist - did the capture run?",
              file=sys.stderr)
        return 2

    if args.update:
        args.reference.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(args.current, args.reference)
        print(f"Updated {args.reference}")
        return 0

    if not args.reference.exists():
        print(f"compare_screenshots: no reference at {args.reference}. "
              "Run once with --update to create it.", file=sys.stderr)
        return 2

    return compare(args.current, args.reference, args.tolerance, args.budget)


if __name__ == "__main__":
    raise SystemExit(main())
