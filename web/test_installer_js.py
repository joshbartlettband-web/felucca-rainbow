#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The installer's script, put together as make_site.py does it, must parse: one error (two things of one name, say)
stops the whole page, and it shows empty buttons. Needs node.

  python3 web/test_installer_js.py
"""
import json
import subprocess
import sys
import tempfile
from pathlib import Path

WEB = Path(__file__).resolve().parent
sys.path.insert(0, str(WEB))
import make_site as ms  # noqa: E402

html = (WEB / "index_pkg.html").read_text(encoding="utf-8")
for mark in ("/*LIB*/", "/*META*/", "/*PACKS*/"):
    assert html.count(mark) == 1, f"index_pkg.html: {mark} not there once"
lib = "\n".join(ms.strip_module((WEB / f).read_text(encoding="utf-8")) for f in ("fm1pkg.js", "fm1ota.js", "fm1backup.js"))
meta = json.dumps({"version": "9.8-rb", "product": "FM-1_900", "pkg": "fixture.fwsc"})
html = html.replace("/*LIB*/", lib).replace("/*META*/", meta).replace("/*PACKS*/", ms.packs_json())
script = html.split('<script type="module">', 1)[1].split("</script>", 1)[0]
with tempfile.TemporaryDirectory() as d:
    f = Path(d) / "installer.mjs"
    f.write_text(script, encoding="utf-8")
    r = subprocess.run(["node", "--check", str(f)], capture_output=True, text=True)
if r.returncode:
    sys.exit("the installer's script does not parse:\n" + r.stderr)
print(f"installer script parses ({len(script)} B, {len(json.loads(ms.packs_json()))} packs)")
