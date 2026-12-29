#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""The web site (GitHub Pages) from what ./build.sh made: the front page, emu/, install/, manual/, phone/, firmware/.

    tools/make_pages.py [OUT_DIR]        (default: build/pages)

It goes on the gh-pages branch: tools/publish_pages.sh. Needs segno (pip) for the phone page's QR code."""
import base64
import hashlib
import io
import json
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

import segno
from PIL import Image

root = Path(__file__).resolve().parent.parent
out = Path(sys.argv[1]) if len(sys.argv) > 1 else root / "build/pages"
SITE = "https://bestchickcorea.github.io/ThereWolf/"
version = re.search(r'#define APP_VERSION "([^"]+)"', (root / "app/app.h").read_text()).group(1)
pkg = f"therewolf-{version}.fwsc"
read = lambda p: (root / p).read_text(encoding="utf-8")
b64 = lambda b: base64.b64encode(b).decode()
FONTS = "".join(f'@font-face{{font-family:"{n}";font-weight:{w};font-display:swap;src:url(data:font/woff2;base64,{b64((root / "web/fonts" / f).read_bytes())}) format("woff2")}}\n'
                for n, w, f in (("Federo", 400, "federo-latin-400-normal.woff2"), ("Alegreya Sans", 400, "alegreya-sans-latin-400-normal.woff2"), ("Alegreya Sans", 700, "alegreya-sans-latin-700-normal.woff2")))


def screen(name):
    """a simulator picture, its few colors kept, small"""
    b = io.BytesIO()
    Image.open(root / f"docs/img/screen-{name}.png").convert("RGB").quantize(colors=256, method=Image.Quantize.FASTOCTREE, dither=Image.Dither.NONE).save(b, "PNG", optimize=True)
    return b.getvalue()


def put(path, html):
    left = re.findall(r"\{\{[A-Z_0-9]+\}\}|/\*WOLF\*/|<!--QR-->|/\*FINGERS\*/|/\*PAINT\*/|/\*STRUM\*/|/\*SCAN\*/|/\*CONTROLS\*/|/\*PARAMS\*/", html)
    if left:
        raise SystemExit(f"{path}: not filled in: {sorted(set(left))}")
    (out / path).parent.mkdir(parents=True, exist_ok=True)
    (out / path).write_text(html, encoding="utf-8")


if out.exists():
    shutil.rmtree(out)
css = FONTS + read("web/wolf.css")
fill = lambda s: s.replace("/*WOLF*/", css).replace("{{VERSION}}", version).replace("{{PKG}}", pkg)
q = io.BytesIO()
segno.make(SITE + "phone/", error="m").save(q, kind="svg", xmldecl=False, svgns=True, omitsize=True, border=0, dark="#3a0d1e", title="QR code: " + SITE + "phone/")
put("index.html", fill(read("web/landing.html")).replace("<!--QR-->", q.getvalue().decode()))
sounds = re.findall(r'^\s*\{"([A-Z ]+)",', read("app/params.inc")[read("app/params.inc").index("SOUND["):], re.M)
put("manual/index.html", re.sub(r'src="img/screen-([a-z]+)\.png"', lambda m: f'src="data:image/png;base64,{b64(screen(m.group(1)))}"', fill(read("docs/guide.html")).replace("{{SOUNDS}}", ", ".join(s.capitalize() for s in sounds))))


def controls():
    """web/controls.js with the parameters' places (params.inc's enum), and what a new ThereWolf starts with, asked of the simulator as the page asks an FM-1"""
    src, n, at = re.sub(r"/\*.*?\*/", "", read("app/params.inc"), flags=re.S), {}, 0
    for item in re.search(r"enum \{\s*(P_VOICE.*?)\}", src, re.S).group(1).split(","):
        name, _, val = (x.strip() for x in item.partition("="))
        at = eval(val, {"__builtins__": {}}, n) if val else at
        n[name] = at
        at += 1
    want = [[0x11], [0x12], [0x1F, 7]] + [[0x14, p] for p in range(n["P_N"])] + [[0x1F, 6, p] for p in range(n["P_N"])]
    sx = "".join("sx F07D5457" + bytes(w).hex() + "F7\nrun 20\n" for w in want)
    with tempfile.TemporaryDirectory() as d:
        said = subprocess.run([root / "build/serve/build/host/therewolf_host", "--serve", d], input="run 900\n" + sx + "quit\n", capture_output=True, text=True, timeout=60).stdout
    got = [bytes.fromhex(line[3:])[4:-1] for line in said.splitlines() if line.startswith("sx ")]
    strings = lambda b: [x.decode() for x in b.split(b"\0")[:-1]]
    s14 = lambda b: [(b[i] | b[i + 1] << 7) - 8192 for i in range(0, len(b) - 1, 2)]
    one = lambda c: next(g[1:] for g in got if g[0] == c)
    st = one(0x51)
    snap = {"state": list(st), "vals": s14(one(0x52)), "sounds": strings(next(g[3:] for g in got if g[:2] == b"\x5F\x07")),
            "texts": {g[1]: list(g[1:]) for g in got if g[0] == 0x54}, "lists": {g[3]: strings(g[4:]) for g in got if g[:2] == b"\x5F\x06" and len(g) > 4}}
    if len(snap["vals"]) != n["P_N"] or len(snap["texts"]) != n["P_N"] or len(snap["sounds"]) != len(sounds):
        raise SystemExit("the simulator did not say all its controls")
    js = read("web/controls.js")
    assert js.count("/*PARAMS*/{}") == 1
    return js.replace("/*PARAMS*/{}", json.dumps({k[2:]: v for k, v in n.items()})), json.dumps(snap, separators=(",", ":"))


CONTROLS, SNAP = controls()
withc = lambda s: s.replace("/*CONTROLS*/", CONTROLS).replace("{{SNAP}}", SNAP)
put("controls/index.html", withc(fill(read("web/controls.html"))))
wasm = (root / "app/build/emu/app.wasm").read_bytes()
put("emu/index.html", withc(fill(read("web/emulator.html"))).replace("/*PAINT*/", read("web/paint.js")).replace("/*STRUM*/", read("web/strum.js")).replace("{{WASM_B64}}", b64(wasm)).replace("{{BUILD}}", f"Firmware {version}.").replace('<span id="hash"></span>', f'<span id="hash">app.wasm SHA-256 {hashlib.sha256(wasm).hexdigest()[:16]}…</span>').replace("<h1>", '<p class="crumb"><a href="../">ThereWolf home</a></p>\n      <h1>', 1))
page = read("dist/ThereWolf Installer.html")
if page.count("<h1>Install ThereWolf</h1>") != 1 or f">ThereWolf {version}<" not in page:
    raise SystemExit("dist/ThereWolf Installer.html: not this version's (./build.sh first)")
HEADS = "<style>\n" + FONTS.split("}\n")[0] + "}\nh1,h2,.fwname{font-family:Federo,serif;font-weight:400!important;line-height:1.1}\n%s</style>\n</head>"
put("install/index.html", page.replace("</head>", HEADS % "h1{font-size:46px!important}h2{font-size:30px!important}.fwbox .fwname{font-size:28px!important}.fwbox{border-radius:26px 4px 26px 4px!important}body{border-top:14px solid #6d1a36}", 1).replace("<h1>Install ThereWolf</h1>", '<p><a href="../">ThereWolf home</a></p>\n  <h1>Install ThereWolf</h1>'))
put("phone/index.html", read("web/wand.html").replace("/*FINGERS*/", read("web/fingers.js")).replace("/*PAINT*/", read("web/paint.js")).replace("/*STRUM*/", read("web/strum.js")).replace("</head>", HEADS % "h1{font-size:34px!important}", 1))
# the finger test: nothing links to it until fingers play something
put("shapes/index.html", read("web/shapes.html").replace("/*FINGERS*/", read("web/fingers.js")).replace("</head>", HEADS % "h1{font-size:34px!important}", 1))
# SCAN's test: whether a face can be heard, before any firmware for it
put("scan/index.html", read("web/scan.html").replace("/*SCAN*/", read("web/scan.js")).replace("</head>", HEADS % "h1{font-size:34px!important}", 1))
put("scan/keep.html", read("web/scankeep.html").replace("/*SCAN*/", read("web/scan.js")).replace("</head>", HEADS % "h1{font-size:30px!important}", 1))
(out / "firmware").mkdir()
shutil.copy(root / "dist/therewolf.fwsc", out / "firmware" / pkg)
(out / "img").mkdir()
for f in ("poster.svg", "vine.svg"):
    shutil.copy(root / "web/art" / f, out / "img" / f)
if (root / "web/art/card.png").exists():
    shutil.copy(root / "web/art/card.png", out / "img/card.png")
for n in ("wand", "hand", "mini"):
    (out / f"img/{n}.png").write_bytes(screen(n))
(out / ".nojekyll").touch()
print(f"pages {out}: ThereWolf {version}, sounds: {', '.join(sounds)}")
