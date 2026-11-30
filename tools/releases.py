#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Rainbow mode's releases (RELEASES.md): checks the list and hands its newest release to the toy, the site, the
installer and the workflow.

  releases.py check                 the list is in order, and each name is one of the toy's own friends
  releases.py current [FIELD]       the newest release: number (4.1), name, date, tag (rainbow-4.1), title, suffix (rb4.1)
  releases.py header OUT.h          for kid.c: RAINBOW_RELEASE "4" and RAINBOW_FRIEND KID_PIC_DISCO_MOTH
  releases.py notes [NUMBER]        a release's notes as Markdown (its GitHub release)
  releases.py page OUT_DIR          the website's What's new page (OUT_DIR/index.html, and each friend's picture)
  releases.py fill FILE...          @RELEASE@, @RELEASE_NAME@ and @RELEASE_DATE@ in the site's pages
  releases.py label VERSION         a firmware version (1.1.5-rb4) as the installer says it: Rainbow mode 4 · Disco Moth

A whole number is a what's-new update, named after a friend, a letter further along the alphabet each time (1 A, 2 B ..
26 Z, then A again). A fix between two of them is N.1, N.2 and keeps N's name.
"""
import html
import json
import re
import sys
from datetime import datetime
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
LIST = ROOT / "RELEASES.md"
RETIRED = {"DISCO MOTH": "QUEEN BUTTERFLY"}   # a friend who became another: the old releases keep the old name
HEAD = re.compile(r"^## (\d+(?:\.\d+)?) · (.+?) · ([A-Z][a-z]+ \d{1,2}, \d{4})\s*$")


def parse(path=LIST):
    """the releases, newest first: {number, name, date, notes}"""
    rels, cur = [], None
    for ln in path.read_text(encoding="utf-8").splitlines():
        if ln.startswith("## "):
            m = HEAD.match(ln)
            cur = None
            if m:
                cur = {"number": m[1], "name": m[2], "date": datetime.strptime(m[3], "%B %d, %Y").date(), "notes": []}
                rels.append(cur)
            continue
        if cur is None:
            continue
        if ln.startswith("- "):
            cur["notes"].append(ln[2:].strip())
        elif ln.startswith("  ") and ln.strip() and cur["notes"]:
            cur["notes"][-1] += " " + ln.strip()                 # (a note's next line)
    return rels


def letter(whole):
    return chr(ord("A") + (whole - 1) % 26)


def friends():
    """the toy's own friends (not the look-alikes, nor their stand-ins), or None when gen_kid_art can't load (no PIL)"""
    sys.path.insert(0, str(ROOT / "tools"))
    try:
        import gen_kid_art as g
    except ImportError:
        return None
    names = [n for n, _ in g.FRIENDS]
    return {n for n in names if n not in g.STAND_INS}


def check(rels, known=None):
    errs = []
    if not rels:
        return ["RELEASES.md: no releases (each is a line '## 4 · Disco Moth · November 29, 2026')"]
    whole, fix, name, date = 0, 0, None, None
    for r in reversed(rels):                                 # (oldest first)
        n, label = r["number"], f'{r["number"]} · {r["name"]}'
        if "." in n:
            w, f = map(int, n.split("."))
            if w != whole or f != fix + 1:
                errs.append(f"{label}: after {whole}{'.' + str(fix) if fix else ''} comes {whole}.{fix + 1} or {whole + 1}")
            if r["name"] != name:
                errs.append(f"{label}: a fix keeps its release's name ({name})")
            fix = f
        else:
            w = int(n)
            if w != whole + 1:
                errs.append(f"{label}: after {whole} comes {whole + 1}")
            if not r["name"].upper().startswith(letter(w)):
                errs.append(f"{label}: release {w}'s friend starts with {letter(w)}")
            whole, fix, name = w, 0, r["name"]
            if known is not None and RETIRED.get(r["name"].upper(), r["name"].upper()) not in known:
                close = sorted(k.title() for k in known if k.startswith(letter(w)))
                errs.append(f"{label}: not one of the toy's own friends (with {letter(w)}: {', '.join(close) or 'none yet'})")
        if date and r["date"] < date:
            errs.append(f"{label}: dated before the release under it")
        date = r["date"]
        if not r["notes"]:
            errs.append(f"{label}: no notes (a line '- ...' for each change)")
    return errs


def by_number(rels, n):
    for r in rels:
        if r["number"] == n:
            return r
    raise SystemExit(f"RELEASES.md: no release {n}")


def pic_macro(name):
    return "KID_PIC_" + re.sub(r"[^A-Z0-9]+", "_", name.upper()).strip("_")


def when(d):
    return f"{d:%B} {d.day}, {d.year}"


def fields(r):
    return {"number": r["number"], "name": r["name"], "date": when(r["date"]), "tag": "rainbow-" + r["number"],
            "title": f'Rainbow mode {r["number"]} · {r["name"]}', "suffix": "rb" + r["number"]}


def header(r):
    return ("/* Rainbow mode's release (RELEASES.md, tools/releases.py): hold HOME, and the band shows it */\n"
            f'#define RAINBOW_RELEASE "{r["number"]}"\n'
            f'#define RAINBOW_FRIEND {pic_macro(r["name"])}   /* {r["name"]} */\n')


def notes_md(r):
    return "\n".join(f"- {n}" for n in r["notes"]) + "\n"


def label(rels, version):
    m = re.search(r"-rb(\d+(?:\.\d+)?)$", version)
    if not m:
        return f"Felucca {version}"
    try:
        return fields(by_number(rels, m[1]))["title"]
    except SystemExit:
        return f"Rainbow mode {m[1]}"


def page(rels, out):
    """What's new: every release, newest first, each with its friend's picture"""
    out = Path(out)
    out.mkdir(parents=True, exist_ok=True)
    pics = {}
    try:
        sys.path.insert(0, str(ROOT / "tools"))
        import gen_kid_art as g
        art = dict(g.FRIENDS)
        for r in rels:
            key = RETIRED.get(r["name"].upper(), r["name"].upper())
            if "." not in r["number"] and key in art:
                fn = re.sub(r"[^a-z0-9]+", "-", r["name"].lower()).strip("-") + ".png"
                art[key]().im.convert("RGBA").save(out / fn)
                pics[r["name"]] = fn
    except ImportError:                                      # (no PIL: the page, without the pictures)
        pass
    cols = ["--red", "--orange", "--yellow", "--green", "--blue", "--purple"]
    cards = []
    for i, r in enumerate(rels):
        f = fields(r)
        now = RETIRED.get(r["name"].upper())
        img = (f'<img src="{pics[r["name"]]}" width="96" height="96" alt="{html.escape(r["name"])}">'
               if r["name"] in pics else "")
        lis = "".join(f"<li>{html.escape(n)}</li>" for n in r["notes"])
        kind = "a fix" if "." in r["number"] else ""
        cards.append(f'<section class="rel" style="--c: var({cols[i % 6]})" id="{f["tag"]}">{img}<div>'
                     f'<h2><span>{r["number"]}</span> {html.escape(r["name"])}</h2>'
                     f'<p class="date">{f["date"]}{" · " + kind if kind else ""}'
                     f'{" · now the " + html.escape(now.title()) if now else ""}</p><ul>{lis}</ul></div></section>')
    doc = f"""<!doctype html>
<!-- Made by tools/releases.py from RELEASES.md. -->
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>What's new in Rainbow mode</title>
<meta name="description" content="Every Rainbow mode release, each named after one of its friends.">
<style>
  :root {{ --bg: #241830; --panel: #2f2040; --panel-2: #3a2850; --ink: #fff; --soft: #d6c4ec; --dim: #9c86bb;
          --red: #ec3440; --orange: #ff8c1e; --yellow: #ffd82e; --green: #50c85a; --blue: #3880f4; --purple: #9658e2;
          --font: ui-rounded, "SF Pro Rounded", "Nunito", "Segoe UI", system-ui, -apple-system, sans-serif; color-scheme: dark; }}
  * {{ box-sizing: border-box; }}
  html, body {{ background: var(--bg); }}
  body {{ margin: 0; color: var(--ink); font: 18px/1.55 var(--font); }}
  a {{ color: var(--yellow); }}
  .stripe {{ height: 10px; background: linear-gradient(90deg, var(--red) 0 16.66%, var(--orange) 0 33.33%, var(--yellow) 0 50%,
            var(--green) 0 66.66%, var(--blue) 0 83.33%, var(--purple) 0); }}
  main {{ width: 100%; max-width: 760px; margin: 0 auto; padding: 0 16px 56px; }}
  h1 {{ font-size: clamp(2.2rem, 8vw, 3.4rem); line-height: 1.05; margin: 36px 0 10px; }}
  .lede {{ color: var(--soft); margin: 0 0 28px; }}
  .rel {{ display: flex; gap: 18px; align-items: flex-start; background: var(--panel); border-radius: 18px; padding: 18px;
         margin: 0 0 16px; box-shadow: inset 4px 0 0 var(--c); }}
  .rel img {{ flex: none; width: 96px; height: 96px; image-rendering: pixelated; background: var(--panel-2); border-radius: 14px; }}
  .rel h2 {{ margin: 0; font-size: 1.5rem; line-height: 1.2; }}
  .rel h2 span {{ color: var(--c); }}
  .date {{ margin: 2px 0 8px; color: var(--dim); font-size: .95rem; }}
  .rel ul {{ margin: 0; padding-left: 20px; color: var(--soft); }}
  .rel li {{ margin: 0 0 6px; }}
  @media (max-width: 520px) {{ .rel {{ flex-direction: column; }} }}
</style>
</head>
<body>
<div class="stripe"></div>
<main>
<h1>What's new</h1>
<p class="lede">Every release of Rainbow mode gets a number and a friend, a letter further along the alphabet each time.
On the FM-1, hold HOME to see which one you have. <a href="../">Back to Rainbow mode</a></p>
{chr(10).join(cards)}
</main>
</body>
</html>
"""
    (out / "index.html").write_text(doc, encoding="utf-8")
    return len(pics)


def fill(rels, files):
    f = fields(rels[0])
    for p in files:
        p = Path(p)
        s = p.read_text(encoding="utf-8")
        s = s.replace("@RELEASE_NAME@", html.escape(f["name"])).replace("@RELEASE_DATE@", f["date"]).replace("@RELEASE@", f["number"])
        p.write_text(s, encoding="utf-8")


def main(argv):
    if not argv:
        raise SystemExit(__doc__)
    rels, cmd, args = parse(), argv[0], argv[1:]
    if cmd == "check":
        known = friends()
        errs = check(rels, known)
        for e in errs:
            print("RELEASES.md:", e)
        if errs:
            raise SystemExit(1)
        f = fields(rels[0])
        print(f"releases: {len(rels)}, the newest {f['title']} ({f['date']})"
              + ("" if known is not None else " (friends not checked: no PIL)"))
        return
    errs = check(rels)
    if errs:
        raise SystemExit("RELEASES.md: " + "; ".join(errs))
    if cmd == "current":
        f = fields(rels[0])
        print(f[args[0]] if args else json.dumps(f))
    elif cmd == "header":
        Path(args[0]).write_text(header(rels[0]), encoding="utf-8")
    elif cmd == "notes":
        sys.stdout.write(notes_md(by_number(rels, args[0]) if args else rels[0]))
    elif cmd == "page":
        n = page(rels, args[0])
        print(f"what's new: {len(rels)} releases, {n} pictures -> {args[0]}/index.html")
    elif cmd == "fill":
        fill(rels, args)
    elif cmd == "label":
        print(label(rels, args[0]))
    else:
        raise SystemExit(__doc__)


if __name__ == "__main__":
    main(sys.argv[1:])
