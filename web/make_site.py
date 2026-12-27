#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments
"""Make the site (GitHub Pages):

  index.html                  redirect to the installer (the old URL keeps working)
  firmware/felucca-VER.fwsc   the package (+ LICENSE, LICENSING.md, LICENSES/: the package holds
                              JieLi SDK files under Apache-2.0, see LICENSING.md)
  webapp/installer/index.html index_pkg.html, self-contained (fm1pkg.js, fm1ota.js, metadata and the packs inlined)
  webapp/editor/index.html    editor.html (+ fukiai.ttf, FUKIAI-LICENSE.txt)
  firmware/m-bootloader-X.Y.fwsc  m-bootloader (web/m-bootloader/, MIT), which the installer can write after the
                              firmware on an FM-1 (its SHA-256 in the installer's metadata)
  src/                        not touched

  web/make_site.py build/felucca-X.Y.fwsc X.Y OUT_DIR

The package must be one made by tools/fm1pkg_make.py (Felucca's own loader, no vendor files).
Its identity (FM-1_9xx) is read from the package; the device must report it after
the install.
"""
import hashlib
import json
import re
import shutil
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
BLOCKS, BLK, KEEP = 20, 0x30, 0x2F


def strip_module(src):
    src = re.sub(r"^export\s+", "", src, flags=re.M)
    return re.sub(r"^import .*?;\n", "", src, flags=re.M)


def product_of(raw):
    """the package identity: one marker byte after each of the first 20 blocks (fm1pkg.js productOf)"""
    return "".join(chr((m - i - 1) & 0xFF) for i in range(BLOCKS) if (m := raw[i * BLK + KEEP]) != 0x7D)


def packs_json():
    """the expansion packs for the installer's shop (tools/packs/*.json): id, name (as the FM-1 reports it), title, blurb, how many friends, and the
    title and blurb in Japanese when the pack has them (ja_title, ja_blurb)"""
    packs = []
    for f in sorted((HERE.parent / "tools" / "packs").glob("*.json")):
        p = json.loads(f.read_text(encoding="utf-8"))
        one = {"id": p["id"], "name": p["name"], "title": p["title"], "blurb": p["blurb"], "friends": len(p["friends"])}
        if p.get("video"):                                         # (its film, in landing/)
            one["video"] = p["video"]
        if p.get("ja_title"):
            one["ja"] = {"title": p["ja_title"], "blurb": p.get("ja_blurb", p["blurb"])}
        packs.append(one)
    return json.dumps(packs, ensure_ascii=False)


def main(pkg, version, out):
    pkg, out = Path(pkg), Path(out)
    raw = pkg.read_bytes()
    product = product_of(raw)
    if not re.fullmatch(r"(FM-1|SMK-37 Pro)_9\d\d", product):
        raise SystemExit(f"{pkg}: identity {product!r} is not a Felucca package (FM-1_9xx, SMK-37 Pro_9xx)")
    if b"FELUCCA-LOADER-1" not in raw:              # Felucca loader marker: never publish a package with vendor files
        raise SystemExit(f"{pkg}: no Felucca loader in it; the site ships only fm1pkg_make.py packages "
                         "(a package patched from an official one carries vendor files)")
    html = (HERE / "index_pkg.html").read_text(encoding="utf-8")
    lib = strip_module((HERE / "fm1pkg.js").read_text(encoding="utf-8")) + "\n" + \
        strip_module((HERE / "fm1ota.js").read_text(encoding="utf-8")) + "\n" + \
        strip_module((HERE / "fm1backup.js").read_text(encoding="utf-8"))
    name = f"felucca-{re.sub(r'[^A-Za-z0-9.-]', '-', version)}.fwsc"
    meta = {"version": version, "product": product, "pkg": "../../firmware/" + name}
    sys.path.insert(0, str(HERE.parent / "tools"))
    import releases                                # (1.1.5-rb4: Rainbow mode 4 · Disco Moth, from RELEASES.md)
    said = releases.label(releases.parse(), version)
    if said.startswith("Rainbow mode"):
        meta["rainbow"] = said
    mboot = sorted((HERE / "m-bootloader").glob("fm1-uboot-*.fwsc"))
    if mboot:                                      # m-bootloader: the newest, if it is the bootloader's own package
        braw = mboot[-1].read_bytes()
        if product_of(braw) != "FM-1_099":
            raise SystemExit(f"{mboot[-1]}: identity {product_of(braw)!r}, not m-bootloader's installer (FM-1_099)")
        bname = "m-bootloader-" + mboot[-1].stem.split("-")[-1] + ".fwsc"
        meta["boot"] = {"pkg": "../../firmware/" + bname, "sha256": hashlib.sha256(braw).hexdigest()}
    meta = json.dumps(meta)
    for mark in ("/*LIB*/", "/*META*/", "/*PACKS*/"):
        if html.count(mark) != 1:
            raise SystemExit(f"index_pkg.html must contain {mark} once; update make_site.py")
    html = html.replace("/*LIB*/", lib).replace("/*META*/", meta).replace("/*PACKS*/", packs_json())
    inst, ed, fw = out / "webapp" / "installer", out / "webapp" / "editor", out / "firmware"
    for d in (inst, ed, fw):
        d.mkdir(parents=True, exist_ok=True)
    for old in fw.glob("felucca-*.fwsc"):          # one package: the current one
        old.unlink()
    (inst / "index.html").write_text(html, encoding="utf-8")
    shutil.copy(pkg, fw / name)
    for old in fw.glob("m-bootloader-*"):
        old.unlink()
    if mboot:
        shutil.copy(mboot[-1], fw / json.loads(meta)["boot"]["pkg"].split("/")[-1])
        shutil.copy(HERE / "m-bootloader" / "LICENSE", fw / "m-bootloader-LICENSE.txt")
    lic = HERE.parent / "LICENSES"                  # the package holds JieLi SDK files (Apache-2.0): their
    (fw / "LICENSES").mkdir(exist_ok=True)          # licence travels next to it, with Felucca's own
    names = sorted(f.name for f in lic.glob("*.txt"))
    for n in names:
        shutil.copy(lic / n, fw / "LICENSES" / n)
    (fw / "LICENSES" / "index.html").write_text(    # the installer links this folder: Pages lists no folders
        '<!doctype html><meta charset="utf-8"><title>Rainbow mode licences</title><h1>Licence texts</h1><ul>'
        + "".join(f'<li><a href="{n}">{n}</a></li>' for n in names)
        + '</ul><p><a href="../LICENSING.md">LICENSING.md</a> · <a href="../LICENSE">LICENSE (GPL-3.0)</a></p>\n',
        encoding="utf-8")
    for doc in ("LICENSE", "LICENSING.md"):
        shutil.copy(HERE.parent / doc, fw / doc)
    shutil.copy(HERE / "editor.html", ed / "index.html")
    for f in ("fukiai.ttf", "FUKIAI-LICENSE.txt", "fm1backup.js"):
        if (HERE / f).exists():
            shutil.copy(HERE / f, ed / f)
    (out / "index.html").write_text(
        '<!doctype html><meta charset="utf-8"><title>Install Rainbow mode</title>'
        '<meta http-equiv="refresh" content="0; url=webapp/installer/">'
        '<a href="webapp/installer/">Rainbow mode installer</a>\n', encoding="utf-8")
    print(f"site: {out}: webapp/installer ({len(html)} B), webapp/editor, firmware/{name} ({len(raw)} B, {product})")


if __name__ == "__main__":
    if len(sys.argv) != 4:
        sys.exit(__doc__)
    main(*sys.argv[1:4])
