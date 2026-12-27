#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The island film's pictures: the cast's 48 x 48 art (tools/gen_kid_art.py) and the toy's 5 x 7 font (kid.c KID_FONT)
as pics.js, for world.js to build its voxel friends and letters from.
  python3 tools/video/island/gen_pics.py
"""
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(ROOT / "tools"))
import gen_kid_art as g                                       # noqa: E402

# the films' cast: the key world.js uses, the friend's name (a stand-in's too), and a hat from the toy's (a costume), if any
CAST = {"STAR": "STAR", "DUCKY": "DUCKY", "KITTY": "KITTY", "BUNNY": "BUNNY", "ELEPHANT": "ELEPHANT", "BEAR": "BEAR",
        "FROG": "FROG", "APRIL": "APRIL", "OWL": "OWL", "PEACOCK": "PEACOCK", "BEATBOT": "BEAT BOT", "SHEEP": "SHEEP",
        # Halloween (halloween.mjs): the spooky friends, and the first film's friends in costume
        "PUMPKIN": "PUMPKIN", "GHOST": "GHOST", "BAT": "BAT", "SPIDER": "SPIDER", "WOLF": "WOLF", "SKELETON": "SKELETON",
        "SLIMY": "SLIMY", "FLYTRAP": "FLYTRAP", "SCIENTIST": "SCIENTIST",
        "DUCKY_WIZARD": ("DUCKY", "WIZARD"), "KITTY_WIZARD": ("KITTY", "WIZARD"), "BUNNY_TOPHAT": ("BUNNY", "TOP HAT"),
        "FROG_CROWN": ("FROG", "CROWN"), "APRIL_WESTERN": ("APRIL", "WESTERN"),
        # The Bear and the Balloon (honey.mjs): Bear, Bear covered in mud, the bees' Bee, the Butterfly, and Robin (kid())
        "BEE": "BEE", "BUTTERFLY": "BUTTERFLY", "BEAR_MUD": "BEAR MUD", "ROBIN": "ROBIN",
        # Dance Party (party.mjs): the dance squad
        "WOBBLE": "WOBBLE", "QUEEN_BUTTERFLY": "QUEEN BUTTERFLY", "BOOMBOX": "BOOMBOX", "POM_POM": "POM-POM", "STRETCH": "STRETCH",
        "PIANO_PAL": "PIANO PAL", "PANDA": "PANDA",
        # The Christmas Sack (holiday.mjs): Santa (santa()), the Snowman, and the Christmas pack's friends (PACK_CAST)
        "SANTA": "SANTA", "SNOWMAN": "SNOWMAN",
        # The Seven-Note Bridge and Home on the Range (storybook.mjs, prairie.mjs): the ones who welcome the packs' friends
        "CHICK": "CHICK", "TURTLE": "TURTLE", "COW": "COW", "FLUTE_BIRD": "FLUTE BIRD", "UNICORN": "UNICORN"}

# the expansion packs' friends in the films: the key, the pack (tools/packs/NAME.json, NAME.py) and the friend's key there.
# Every friend of the pack comes, the ones added later too, as XMAS_ and its key in capitals ("christmas tree": XMAS_CHRISTMAS_TREE)
PACKS = {"XMAS": "christmas", "BOOK": "storybook", "PRAIRIE": "prairie"}


def kid():
    """Robin, a child in a yellow smock: drawn for the films in the toy's way (gen_kid_art.Pic), not one of the toy's friends"""
    p = g.Pic()
    p.rect(18, 39, 21, 43, "tan"); p.rect(26, 39, 29, 43, "tan")                 # legs
    p.ell(19, 44, 3, 2, "red"); p.ell(28, 44, 3, 2, "red")                        # shoes
    p.rect(16, 34, 31, 39, "blue"); p.rect(23, 37, 24, 39, "dblue")               # shorts
    p.poly([(17, 23), (30, 23), (34, 36), (13, 36)], "yellow")                    # the smock
    p.poly([(27, 23), (30, 23), (34, 36), (30, 36)], "dyellow")
    p.poly([(17, 25), (11, 33), (13, 35), (18, 29)], "yellow"); p.ell(12, 35, 2, 2, "tan")   # arms, hands
    p.poly([(30, 25), (36, 33), (34, 35), (29, 29)], "dyellow"); p.ell(35, 35, 2, 2, "tan")
    p.rect(20, 23, 27, 25, "white")                                               # a collar
    p.ball(24, 14, 11, 10, "tan", "dtan")                                         # head
    p.ell(24, 8, 11, 6, "brown")                                                  # hair, with a fringe
    p.poly([(13, 9), (14, 14), (17, 10), (20, 13), (23, 9), (26, 13), (29, 10), (32, 13), (35, 9), (35, 6), (13, 6)], "brown")
    p.eye(20, 15, 3); p.eye(28, 15, 3)
    p.smile(24, 20, 2)
    p.cheek(16, 19); p.cheek(32, 19)
    return p.done()


def santa():
    """Santa, drawn for the films in the toy's way (gen_kid_art.Pic): red suit, white beard, a hat with a bobble"""
    p = g.Pic()
    p.ell(18, 43, 4, 2, "black"); p.ell(30, 43, 4, 2, "black")                    # boots
    p.rect(16, 37, 31, 41, "red"); p.rect(23, 39, 24, 41, "dred")                 # trousers
    p.ell(9, 29, 4, 7, "red"); p.ell(39, 29, 4, 7, "dred")                        # arms
    p.ell(8, 36, 3, 3, "black"); p.ell(40, 36, 3, 3, "black")                     # mittens
    p.ball(24, 30, 13, 10, "red", "dred")                                         # the coat
    p.rect(22, 22, 26, 40, "white")                                               # its fur trim
    p.rect(11, 33, 37, 35, "black")                                               # the belt and buckle
    p.rect(20, 32, 27, 36, "gold"); p.rect(22, 33, 25, 35, "black")
    p.ell(24, 21, 11, 8, "white")                                                 # the beard
    p.ball(24, 14, 8, 7, "tan", "dtan")                                           # the face
    p.ell(20, 18, 4, 2, "white"); p.ell(28, 18, 4, 2, "white")                    # the moustache
    p.ell(24, 16, 2, 2, "lred")                                                   # nose
    p.poly([(15, 8), (33, 8), (38, 4), (28, 2), (20, 4)], "red")                  # the hat, flopping to the side
    p.rect(14, 7, 34, 10, "white")
    p.ball(39, 5, 3, 3, "white", "dwhite")
    p.eye(20, 13, 2); p.eye(28, 13, 2)
    p.smile(24, 22, 2)
    p.cheek(16, 15); p.cheek(32, 15)
    return p.done()


def pack_friends():
    """the packs' friends (PACKS): the key, and the picture as tools/make_pack.py draws it, with its eyes and mouth"""
    sys.path.insert(0, str(ROOT / "tools" / "packs"))
    import make_pack                                          # noqa: E402
    out, order = {}, {}
    for pre, pid in PACKS.items():
        spec = json.loads((ROOT / "tools" / "packs" / f"{pid}.json").read_text())
        mod = __import__(pid)
        for f in spec["friends"]:
            im, pal, idx, eyes, mouth, cols, tint, hat = make_pack.picture(f["key"], mod.PICTURES[f["key"]], f.get("sing"))
            glow = [g.C[c] for c in f.get("glow", []) if c in g.C]
            key = pre + "_" + re.sub(r"[^A-Z0-9]+", "_", f["key"].upper())
            out[key] = (im, cols, eyes, mouth, glow)
            order.setdefault(pid, []).append({"key": key, "name": f["names"]["en"]})
    return out, order


def bear_mud():
    """the Bear, rolled in mud: a little black cloud (its eyes and cheeks still its own)"""
    p = dict(g.FRIENDS)["BEAR"]()
    mud = {g.C["brown"]: (70, 56, 52), g.C["dbrown"]: (44, 34, 32), g.C["tan"]: (98, 82, 74), g.C["dtan"]: (80, 64, 58)}
    im = p.im
    for y in range(im.height):
        for x in range(im.width):
            r, gg, b, a = im.getpixel((x, y))
            if a and (r, gg, b) in mud:
                im.putpixel((x, y), mud[(r, gg, b)] + (255,))
    return p


def with_hat(name, im, hat):
    """the picture with a hat of the toy's on, as kid.c draws it (KID_HAT_AT): HAT_UP rows of headroom over it"""
    sprite = g.hat_sprite(dict(g.HATS)[hat])
    cx, y, hw = g.hat_anchor(name, im)
    hh = g.HAT_H * hw // g.HAT_W
    out = g.Image.new("RGBA", (g.N, g.N + g.HAT_UP), (0, 0, 0, 0))
    out.paste(im, (0, g.HAT_UP))
    for ry in range(-g.HAT_UP, g.N):
        for rx in range(g.N):
            hx, hy = rx - (cx - hw // 2), ry - (y - hh)
            if 0 <= hx < hw and 0 <= hy < hh:
                px = sprite.getpixel((hx * g.HAT_W // hw, hy * g.HAT_W // hw))
                if px[3]:
                    out.putpixel((rx, ry + g.HAT_UP), px)
    return out


def main():
    fn = dict(g.FRIENDS + list(g.STAND_INS.values()) + [("ROBIN", kid), ("BEAR MUD", bear_mud), ("SANTA", santa)])
    shimmer = [g.C[k] for k in g.SHIMMER]
    out = {}
    for key, who in CAST.items():
        name, hat = (who, None) if isinstance(who, str) else who
        pic = fn[name]()
        im = pic.im
        if hat:
            im = with_hat(name, im, hat)
        w, h = im.size
        pal, idx = [], []
        for y in range(h):
            for x in range(w):
                r, gg, b, a = im.getpixel((x, y))
                if not a:
                    idx.append(0)
                    continue
                if (r, gg, b) not in pal:
                    pal.append((r, gg, b))
                idx.append(pal.index((r, gg, b)) + 1)
        eyes, mouth = g.face(name, pic.im, pic, pal)              # (where it blinks and sings, as kid.c does it)
        up = g.HAT_UP if hat else 0
        out[key] = {"w": w, "h": h, "pal": ["#%02x%02x%02x" % c for c in pal], "px": "".join(chr(48 + i) for i in idx),
                    "shim": [pal.index(c) + 1 for c in shimmer if c in pal],
                    "eyes": [[e & 63, ((e >> 6) & 63) + up, (e >> 12) & 7, (e >> 15) & 7, (e >> 18) & 15] for e in eyes if e],
                    "mouth": [mouth & 63, ((mouth >> 6) & 63) + up, (mouth >> 12) & 7] if mouth else None}
    packed, order = pack_friends()
    for key, (im, cols, eyes, mouth, glow) in packed.items():
        pal = [tuple(c) for c in cols]
        px = []
        for y in range(g.N):
            for x in range(g.N):
                c = im.getpixel((x, y))
                px.append(chr(48 + (pal.index(c[:3]) + 1 if c[3] else 0)))
        out[key] = {"w": g.N, "h": g.N, "pal": ["#%02x%02x%02x" % c for c in pal], "px": "".join(px),
                    "shim": [pal.index(c) + 1 for c in glow if c in pal],
                    "eyes": [[e & 63, (e >> 6) & 63, (e >> 12) & 7, (e >> 15) & 7, (e >> 18) & 15] for e in eyes if e],
                    "mouth": [mouth & 63, (mouth >> 6) & 63, (mouth >> 12) & 7] if mouth else None}
    src = (ROOT / "firmware/src/kid.c").read_text()
    i = src.index("static const uint8_t KID_FONT[][7] = {")
    j = src.index("/* accented", i)
    rows = re.findall(r"\{((?:0x[0-9A-F]{2}, ){6}0x[0-9A-F]{2})\}", src[i:j])
    font = {ch: [int(v, 16) for v in r.split(", ")] for ch, r in zip("ABCDEFGHIJKLMNOPQRSTUVWXYZ13#!58-?794", rows)}
    # a few the toy has no need of, in its style, for the films' captions and credits
    font.update({"0": [0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E], "2": [0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F],
                 "6": [0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E], ".": [0, 0, 0, 0, 0, 0x0C, 0x0C],
                 ",": [0, 0, 0, 0, 0x0C, 0x04, 0x08], "'": [0x04, 0x04, 0x08, 0, 0, 0, 0]})
    dest = Path(__file__).with_name("pics.js")
    dest.write_text("export const PICS = " + json.dumps(out) + ";\nexport const FONT = " + json.dumps(font) +
                    ';\nexport const OUTLINE = "#341a3a";\n' +
                    "// the packs' friends in the pack's order (holiday.mjs): the key above, and the English name\n" +
                    "export const PACK_FRIENDS = " + json.dumps(order) + ";\n")
    print(f"{len(out)} pictures, {len(font)} letters -> {dest}")


if __name__ == "__main__":
    main()
