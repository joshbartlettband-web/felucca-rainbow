#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The site's pages about the friends, made from the toy itself so they never go stale: make_friends_pages.py SITE
  SITE/friends-sheet.png          every friend's picture, 48 x 48 each (the packs' too)
  SITE/index.html                 its <!--FRIENDS--> becomes the grid of friends
  SITE/under-the-hood/index.html  web/hood_page.html: what each friend's sound is made of (kid.c, tools/packs, and the
                                  words in tools/hood_words.py), played by the browser version itself
  SITE/packs/index.html           web/packs_page.html: the expansion packs, where PIXEL's QR code leads"""
import html
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
SRC = ROOT / "firmware" / "src"
COLS = 16
ENG_FILE = {0: "analog", 2: "phase", 3: "lofi", 4: "sample", 5: "formant", 6: "trio", 7: "wheel", 8: "grain", 9: "phys", 10: "drum",
            11: "noise", 12: "fm6"}
PARAM = {"P_ATK": "Attack", "P_DEC": "Decay", "P_SUS": "Sustain", "P_REL": "Release", "P_ED_FLT": "Envelope to filter",
         "P_ED_PIT": "Envelope to pitch", "P_LD_FLT": "Wobble on the filter", "P_DLY": "Echo", "P_REV": "Reverb"}
KNOB = {"CUT": "Filter", "RES": "Resonance", "DRV": "Drive", "DTN": "Detune", "MIX": "Mix", "NOIS": "Noise", "WAVE": "Wave", "KTR": "Filter follows the keys",
        "INT2": "2nd wave, semitones", "INT3": "3rd wave, semitones", "PW": "Pulse width", "BRIT": "Brightness", "ACC": "Accent", "MODE": "Mode",
        "FREQ": "Filter", "CRSH": "Crush", "VOWL": "First vowel", "VOWL2": "Second vowel", "TALK": "Time between them", "SHIFT": "Mouth size",
        "BUZZ": "Buzz", "BRTH": "Breath", "Q": "Sharpness", "ALG": "Wiring", "FB": "Feedback", "MLVL": "Shaking", "MRAT": "Shaking speed",
        "MEG": "Shaking fades", "DTUN": "Detune"}


def show(name):                      # QUEEN BUTTERFLY -> Queen Butterfly
    keep = {"T-REX": "T-Rex", "PIXIE": "Pixie", "POM-POM": "Pom-Pom"}
    return keep.get(name, " ".join(w.capitalize() for w in name.split()))


def strings(text, name):             # a C table of names
    m = re.search(re.escape(name) + r"\[[^\]]*\]\s*=\s*\{(.*?)\};", text, re.S)
    return re.findall(r'"([^"]*)"', m[1]) if m else []


def knobs(eng):                      # an engine's eight knobs: (label, the names of its values)
    text = (SRC / f"eng_{ENG_FILE[eng]}.c").read_text(encoding="utf-8")
    body = text[text.index(".edit = {"):]
    return [(m[1], strings(text, m[2]) if m[2].startswith("N_") else [])
            for m in re.finditer(r'\{"([^"]+)",\s*F_\w+,[^,]+,[^,]+,[^,]+,\s*(\w+),', body)][:8]


def settings(eng, s, tw):            # what was changed from the preset, in plain words
    out = []
    kn = knobs(eng)
    if s.get("vib"):
        out.append(["Vibrato", s["vib"]])
    if s.get("glide"):
        out.append(["Slide", s["glide"]])
    if s.get("dist"):
        out.append(["Drive", s["dist"]])
    routes = 0
    for p, v in tw:
        if re.fullmatch(r"P_E[0-7]", p):
            label, names = kn[int(p[3])]
            v = int(v)
            out.append([KNOB.get(label, label.capitalize()), names[v] if 0 <= v < len(names) else v])
        elif p == "P_VOICE":
            out.append(["Notes", "one at a time"])
        elif p in PARAM:
            out.append([PARAM[p], int(v)])
        elif p.endswith("AMT"):
            routes += 1
    if routes:
        out.append(["Hidden cables", routes])
    return out


def sounds():                        # kid.c's KID_SOUND, a dict a friend
    text = (SRC / "kid.c").read_text(encoding="utf-8")
    tweaks = {}
    for m in re.finditer(r"static const int16_t (TW_\w+)\[\] = \{(.*?)\};", text, re.S):
        v = [x.strip() for x in re.sub(r"/\*.*?\*/", "", m[2], flags=re.S).split(",")]
        tweaks[m[1]] = list(zip(v[0::2], v[1::2]))
    table = re.search(r"KID_SOUND\[KID_N\] = \{(.*?)\n\};", text, re.S)[1]
    kits = strings((SRC / "eng_drum.c").read_text(encoding="utf-8"), "N_DRUM_KIT")
    out = []
    for m in re.finditer(r'\{(\d+), "([^"]+)", (\d+), (KS_\w+), (KB_\w+)([^}]*)\}', re.sub(r"/\*.*?\*/", "", table, flags=re.S)):
        rest = [x.strip() for x in m[6].split(",") if x.strip()]
        rest += ["0"] * (5 - len(rest))
        s = dict(eng=int(m[1]), preset=m[2], sky=m[4], beat=m[5], vib=int(rest[0]), glide=int(rest[1]), dist=int(rest[2]))
        kit = int(rest[3])
        s["preset"] = (f"{kits[kit - 1]} kit" if kit else "Standard kit") if s["eng"] == 10 else m[2]
        s["set"] = settings(s["eng"], s, tweaks.get(rest[4], []))
        out.append(s)
    return out


def friends():
    """every friend for the pages, the secret one left out: the toy's own, then the packs'"""
    import gen_kid_art as g
    import hood_words as w
    own, table, all_ = [n for n, _ in g.FRIENDS], sounds(), []
    if len(own) != len(table):
        raise SystemExit(f"make_friends_pages: {len(own)} friends and {len(table)} sounds")
    fam = {n: f for f, names in g.FAMILIES.items() for n in names}
    for n in [n for names in g.FAMILIES.values() for n in names]:
        if n != g.SECRET_FRIEND:
            i = own.index(n)
            all_.append(dict(name=n, family=fam[n], pack=None, at=i, im=dict(g.FRIENDS)[n]().im, **table[i]))
    import importlib.util
    import make_pack as mp
    packs = []
    for f in sorted((ROOT / "tools" / "packs").glob("*.json")):
        p = json.loads(f.read_text(encoding="utf-8"))
        spec = importlib.util.spec_from_file_location(f.stem, f.with_suffix(".py"))
        mod = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(mod)
        packs.append(p)
        for k, x in enumerate(p["friends"]):
            s, en = x["sound"], x["names"]["en"]
            all_.append(dict(name=en, family=p["title"] + " pack", pack=p["id"], at=k, im=mod.PICTURES[x["key"]]().im, eng=s["eng"],
                             preset=s["preset"], sky=s["sky"], beat=s["beat"], set=settings(s["eng"], s, s.get("tw", []))))
    for i, f in enumerate(all_):
        f.update(id=re.sub(r"[^a-z0-9]+", "-", f["name"].lower()).strip("-"), show=show(f["name"]), n=i,
                 words=w.FRIENDS.get(f["name"], ""), move=w.MOVES.get(f["name"], ""))
        if not f["words"]:
            print(f"::warning::tools/hood_words.py has no words for {f['name']}")
    return all_, packs, w.ENGINES


def tile(f, rows, href, named=True):
    x, y = f["n"] % COLS / (COLS - 1) * 100, f["n"] // COLS / max(1, rows - 1) * 100
    name = html.escape(f["show"])
    label = f"<b>{name}</b>" if named else ""
    return (f'<a class="friend" href="{href}#{f["id"]}"{"" if named else f" title={chr(34)}{name}{chr(34)} aria-label={chr(34)}{name}{chr(34)}"}>'
            f'<i style="background-position:{x:.3f}% {y:.3f}%"></i>{label}</a>')


def main(site):
    from PIL import Image
    site = Path(site)
    fr, packs, engines = friends()
    rows = (len(fr) + COLS - 1) // COLS
    sheet = Image.new("RGBA", (COLS * 48, rows * 48))
    for f in fr:
        im = f.pop("im").convert("RGBA")
        sheet.paste(im, (f["n"] % COLS * 48 + (48 - im.width) // 2, f["n"] // COLS * 48 + 48 - im.height))
    sheet.save(site / "friends-sheet.png", optimize=True)
    own = [f for f in fr if not f["pack"]]
    css = f"background-size:{COLS * 100}% {rows * 100}%"

    page = site / "index.html"
    if page.is_file():
        s = page.read_text(encoding="utf-8")
        grid = "".join(tile(f, rows, "under-the-hood/", False) for f in own)
        page.write_text(s.replace("<!--FRIENDS-->", f'<div class="friends">{grid}</div>').replace("@NFRIENDS@", str(len(own)))
                         .replace("@SHEETCSS@", css), encoding="utf-8")

    from releases import parse
    data = dict(friends=fr, cols=COLS, rows=rows,
                engines={str(k): dict(code=v[0], title=v[1], words=v[2]) for k, v in engines.items()},
                packs=[p["id"] for p in packs], release=parse()[0]["number"])
    out = site / "under-the-hood"
    out.mkdir(parents=True, exist_ok=True)
    s = (ROOT / "web" / "hood_page.html").read_text(encoding="utf-8")
    (out / "index.html").write_text(s.replace("@DATA@", json.dumps(data, ensure_ascii=False).replace("</", "<\\/"))
                                     .replace("@NFRIENDS@", str(len(own))).replace("@SHEETCSS@", css), encoding="utf-8")

    cards = []
    for p in packs:
        tiles = "".join(tile(f, rows, "../under-the-hood/") for f in fr if f["pack"] == p["id"])
        film = (f'<video controls playsinline preload="none" poster="{p["id"]}-film.jpg" src="../{p["video"]}"></video>' if p.get("video") else "")
        cards.append(f'<section class="pack" id="{p["id"]}"><h2>{html.escape(p["title"])}</h2><p>{html.escape(p["blurb"])}</p>'
                     f'<div class="friends">{tiles}</div>{film}<p class="buttons"><a class="btn alt" href="../webapp/try/?pack={p["id"]}">'
                     f'Try {html.escape(p["title"])} in your browser</a></p></section>')
    (site / "packs").mkdir(exist_ok=True)
    s = (ROOT / "web" / "packs_page.html").read_text(encoding="utf-8")
    s = re.sub(r"<!--VIDEO-->(.*?)<!--/VIDEO-->", r"\1" if (site / "packs-video.mp4").is_file() else "", s, flags=re.S)
    (site / "packs" / "index.html").write_text(s.replace("@PACKS@", "\n".join(cards)).replace("@SHEETCSS@", css), encoding="utf-8")
    print(f"friends' pages: {len(own)} friends and {len(fr) - len(own)} in packs")


if __name__ == "__main__":
    main(sys.argv[1])
