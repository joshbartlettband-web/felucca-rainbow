#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Rainbow Waves: the crew's pictures, from Rainbow mode's own art (tools/gen_kid_art.py at the repository's root),
as RGB565 for the FM-1: crew_art.h, committed (the release builder needs no PIL). Run it again after the art changes:

  python3 tools/crew_art.py            (from waves/app)
"""
import sys
from pathlib import Path

APP = Path(__file__).resolve().parents[1]
ROOT = APP.parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import gen_kid_art as g  # noqa: E402

CREW = ["DUCKY", "KITTY", "POM-POM", "WOBBLE", "STRETCH", "QUEEN BUTTERFLY", "PEACOCK", "AXOLOTL", "COOL DUCKY",
        "UNICORN", "APRIL", "FLYTRAP", "NIGHT LIGHT", "BOOMBOX"]           # (dsp/crew.c's order)
KEY = 0xF81F                                                               # see-through


def rgb565(r, gr, b):
    v = (r >> 3) << 11 | (gr >> 2) << 5 | b >> 3
    return 0xF81E if v == KEY else v                                       # (a real magenta stays visible)


def main():
    art = dict(g.FRIENDS)
    out = ["/* Made by tools/crew_art.py from Rainbow mode's tools/gen_kid_art.py: do not edit. */", "#pragma once",
           "#include <stdint.h>", "#define CREW_ART_W 48", f"#define CREW_ART_KEY 0x{KEY:04X}u   /* see-through */",
           f"static const uint16_t CREW_ART[{len(CREW)}][48 * 48] = {{"]
    for name in CREW:
        im = art[name]().im.convert("RGBA")
        assert im.size == (48, 48), name
        px = [rgb565(r, gr, b) if a >= 128 else KEY for r, gr, b, a in (im.getpixel((x, y)) for y in range(48) for x in range(48))]
        out.append(f"    {{ /* {name} */")
        for y in range(48):
            out.append("        " + ",".join(f"0x{v:04X}" for v in px[y * 48:(y + 1) * 48]) + ",")
        out.append("    },")
    out.append("};")
    (APP / "crew_art.h").write_text("\n".join(out) + "\n", encoding="utf-8")
    print(f"crew_art.h: {len(CREW)} pictures")


if __name__ == "__main__":
    main()
