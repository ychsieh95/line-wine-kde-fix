#!/usr/bin/env python3
"""Build a safe stand-in for "Noto Color Emoji" so LINE doesn't crash under Wine.

Usage:
    python3 make_notoemj.py seguiemj.ttf notoemj.ttf

The input is the font built by make_seguiemj.py. Requires fonttools.

Why it is needed (tested with kron4ek-wine-11.21 + LINE 26.7's Qt 6.6):
  1. "Noto Color Emoji" from the Bottles runtime only holds bitmaps, so Wine's
     GetOutlineTextMetrics returns nothing for it. Qt doesn't check that and
     reads uninitialised memory, which crashes LINE at random.
  2. Wine loads the bottle's Fonts folder first and keeps the font with the
     higher version when two share a name. This copy uses that name and a high
     version, so LINE gets outlines instead of the bitmap font.
"""
import sys

from fontTools.ttLib import TTFont

FAMILY = "Noto Color Emoji"
VERSION = 99.0


def main(in_path, out_path):
    font = TTFont(in_path)
    name = font["name"]
    for pid, eid, lid in ((3, 1, 0x409), (1, 0, 0)):
        name.setName(FAMILY, 1, pid, eid, lid)
        name.setName(f"{FAMILY} stand-in (OpenMoji)", 3, pid, eid, lid)
        name.setName(FAMILY, 4, pid, eid, lid)
        name.setName(f"Version {VERSION:.3f}", 5, pid, eid, lid)
        name.setName("NotoColorEmoji", 6, pid, eid, lid)
    font["head"].fontRevision = VERSION
    font.save(out_path)
    print(f"{out_path}: family {FAMILY!r}, version {VERSION}")


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    main(*sys.argv[1:])
