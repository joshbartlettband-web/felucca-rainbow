#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Rainbow mode's expansion packs: more friends for those who want them (kid.c, "expansion packs").

    python3 tools/make_pack.py christmas [OUT_DIR]      (default build/packs)

reads tools/packs/christmas.json (names in every language, sounds, skies, beats, save IDs) and tools/packs/christmas.py
(the pictures, drawn as the built-in friends are), and writes OUT_DIR/christmas.rbpk, the bytes of a user sample slot
(eng_sample.c): its 480-byte header, padding to 512, then each friend (kid.c kp_friend_t), and OUT_DIR/christmas.png,
the friends with their names. The site's pack page sends the .rbpk over USB (editor.c ED_SMP_*); the browser version
copies it into its flash.

Save IDs: 128 .. 255, each friend its own, never used again by another pack (tools/packs/README.md keeps the list).
"""
import json
import re
import struct
import sys
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools" / "packs"))
import gen_kid_art as g          # noqa: E402
import gen_kid_lang              # noqa: E402

LANGS = ["en", "pt", "de", "fr", "es", "it", "nl", "sv", "no", "da", "ja", "ru"]   # kid.c KP_LANGS, in its order
MAGIC, VERSION = 0x4B504252, 1   # "RBPK" (kid.c KP_MAGIC)
FRIEND_SIZE = 1764               # sizeof(kp_friend_t)
SLOT = 0x14000                   # a user slot (eng_sample.c SMP_USER_SIZE), data from 512
LATIN = re.compile(r"[A-Z0-9 !?#\-" + re.escape(gen_kid_lang.ACCENTS) + r"]+")


def enum_values(text, first):
    """name -> value of the C enum that starts with `first`"""
    m = re.search(r"enum\s*\{\s*" + first + r"\b(.*?)\}", text, re.S)
    names = [first] + re.findall(r"\b([A-Z][A-Z0-9_]*)\b", m.group(1))
    return {n: i for i, n in enumerate(dict.fromkeys(names))}    # (MD_N = MD_E1 + 8: MD_E1 stays where it first is)


def source(name):
    """a source file without its comments (a name in one would shift every number after it)"""
    return re.sub(r"/\*.*?\*/|//[^\n]*", "", (ROOT / "firmware" / "src" / name).read_text(), flags=re.S)


def tables():
    core, kid, mod = source("core.h"), source("kid.c"), source("mod.c")
    t = {}
    t.update(enum_values(core, "P_LEVEL") if re.search(r"enum\s*\{\s*P_LEVEL", core) else {})
    m = re.search(r"enum\s*\{(.*?P_E0.*?)\}", core, re.S)            # the parameter ids (core.h)
    names = re.findall(r"\b(P_[A-Z0-9_]+)\b", m.group(1))
    t.update({n: i for i, n in enumerate(names)})
    t.update(enum_values(kid, "KS_RAINBOW"))
    t.update(enum_values(kid, "KB_DANCE"))
    t.update(enum_values(mod, "MS_OFF"))
    t.update(enum_values(mod, "MD_OFF"))
    return t


def fits_band(name, adv):
    """as gen_kid_art.py's check: one line at 3x, two lines at 3x split at a space, or one long word at 2x"""
    cuts = [i for i, ch in enumerate(name) if ch == " "]
    cut = min(cuts, key=lambda i: abs(i - len(name) // 2)) if cuts else 0
    one = len(name) * 3 * adv - 3 <= 232
    two = cut and len(name) < 24 and max(cut, len(name) - cut - 1) * 3 * adv - 3 <= 232
    small = not cut and len(name) * 2 * adv - 2 <= 232
    return one or two or small


def check_name(code, name):
    if not name or len(name) > 20:
        raise SystemExit(f"make_pack: {code}: {name!r}: 1 to 20 letters")
    if code == "ja":
        ok, adv = all("\u3041" <= ch <= "\u30fc" or LATIN.fullmatch(ch) for ch in name), 8
    elif code == "ru":
        ok, adv = all(ch == "Ё" or "А" <= ch <= "Я" or LATIN.fullmatch(ch) for ch in name), 6
    else:
        ok, adv = bool(LATIN.fullmatch(name)), 6
    if not ok:
        raise SystemExit(f"make_pack: {code}: {name!r}: capitals, digits, spaces and hyphens only (the band's font)")
    if not fits_band(name, adv):
        raise SystemExit(f"make_pack: {code}: {name!r}: too long for the band, even on two lines")


def picture(name, draw, sing):
    """the picture as gen_kid_art.py makes one: its palette, its pixels, eyes, mouth, tint and hat place"""
    orig = g.Pic.done

    def done(self):                                              # (where `sing` lands once done() has moved it)
        self.mouths.append((1000, 1000, 0))
        r = orig(self)
        x, y, _ = self.mouths.pop()
        self.off = (x - 1000, y - 1000)
        return r
    g.Pic.done = done
    try:
        pic = draw()
    finally:
        g.Pic.done = orig
    im, cols, idx = pic.im, [], []
    for y in range(g.N):
        for x in range(g.N):
            p = im.getpixel((x, y))
            if not p[3]:
                idx.append(0)
                continue
            if p[:3] not in cols:
                cols.append(p[:3])
            idx.append(cols.index(p[:3]) + 1)
    if len(cols) > 15:
        raise SystemExit(f"make_pack: {name}: {len(cols)} colours, 15 at most")
    key = name.upper()
    if sing:                                                     # (a mouth for a face drawn without a smile)
        g.SING[key] = (sing[0] + pic.off[0], sing[1] + pic.off[1], sing[2], sing[3])
    eyes, mouth = g.face(key, im, pic, cols)
    pal = [0] + [g.rgb565(c) for c in cols] + [0] * (15 - len(cols))
    return im, pal, idx, eyes, mouth, cols, g.rgb565(g.tint(im)), g.hat_anchor(key, im)


def friend_bytes(f, draw, t):
    im, pal, idx, eyes, mouth, cols, tint, hat = picture(f["key"], draw, f.get("sing"))
    glow = sum(1 << (cols.index(g.C[c]) + 1) for c in f.get("glow", ()) if g.C[c] in cols)
    s = f["sound"]
    tw = []
    for p, v in s.get("tw", []):
        tw += [t[p] if isinstance(p, str) else p, t[v] if isinstance(v, str) else v]
    if len(tw) > 24:
        raise SystemExit(f"make_pack: {f['key']}: 12 tweaks at most")
    tw = (tw + [-1] + [0] * 26)[:26]
    if len(s["preset"]) > 11:
        raise SystemExit(f"make_pack: {f['key']}: a preset's name has 11 letters at most")
    names = []
    for code in LANGS:
        n = f["names"][code]
        check_name(code, n)
        u = [ord(ch) for ch in n]
        names += (u + [0] * 20)[:20]
    pix = bytes((idx[i] << 4) | idx[i + 1] for i in range(0, len(idx), 2))
    b = struct.pack("<4I16H4H26h12s8Bb3B", *eyes, *pal, mouth, glow, 0, tint, *tw, s["preset"].encode(),
                    f["save_id"], s["eng"], s["level"], t[s["sky"]], t[s["beat"]], s.get("kit", 0), s.get("glide", 0),
                    s.get("dist", 0), s.get("vib", 0), *hat)
    b += struct.pack(f"<{12 * 20}H", *names) + pix
    assert len(b) == FRIEND_SIZE, len(b)
    return b, im


def main(pid, out):
    spec = json.loads((ROOT / "tools" / "packs" / f"{pid}.json").read_text())
    mod = __import__(pid)
    t = tables()
    ids = [f["save_id"] for f in spec["friends"]]
    if len(set(ids)) != len(ids) or not all(128 <= i <= 255 for i in ids):
        raise SystemExit("make_pack: save IDs: 128 to 255, each its own")
    if not 1 <= len(ids) <= 16:
        raise SystemExit("make_pack: 1 to 16 friends")
    data, ims = b"", []
    for f in spec["friends"]:
        b, im = friend_bytes(f, mod.PICTURES[f["key"]], t)
        data += b
        ims.append((f["names"]["en"], im))
    if 512 + len(data) > SLOT:
        raise SystemExit("make_pack: too big for a user slot")
    head = struct.pack("<5I16s", MAGIC, VERSION, len(spec["friends"]), len(data), zlib.crc32(data) & 0xFFFFFFFF,
                       spec["name"].encode()[:16])
    head += bytes(480 - len(head))
    out.mkdir(parents=True, exist_ok=True)
    (out / f"{pid}.rbpk").write_bytes(head + bytes(32) + data)
    poster(ims, out / f"{pid}.png")
    print(f"pack: {pid}, {len(ims)} friends, {512 + len(data)} B -> {out / (pid + '.rbpk')}")


def poster(ims, path):
    from PIL import Image, ImageDraw, ImageFont
    cell = 144
    W = Image.new("RGB", (cell * len(ims), cell + 26), (36, 24, 48))
    d = ImageDraw.Draw(W)
    try:
        font = ImageFont.truetype(str(ROOT / "assets" / "fonts" / "InterTight[wght].ttf"), 13)
        font.set_variation_by_axes([700])
    except Exception:
        font = None
    for k, (n, im) in enumerate(ims):
        big = im.resize((cell - 16, cell - 16), Image.NEAREST)
        W.paste(big, (k * cell + 8, 8), big)
        w = d.textlength(n, font=font)
        d.text((k * cell + (cell - w) / 2, cell + 4), n, fill=(214, 196, 236), font=font)
    W.save(path)


if __name__ == "__main__":
    main(sys.argv[1], Path(sys.argv[2]) if len(sys.argv) > 2 else ROOT / "build" / "packs")
