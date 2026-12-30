#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""ThereWolf's installer as one HTML file, with the firmware inside: open it in Chrome or Edge, Connect, Install.

    tools/make_installer.py [PACKAGE] [OUT_DIR]       (defaults: app/build/therewolf.fwsc, dist/)

fm1-base's web installer (base/web/installer.html) filled in as tools/make_site.py fills it, the package and m-bootloader
inside it, as Pleroma's and AE FM1's. It checks the package before anything is written, resumes a cut-off install, and can put
M-VAVE's stock firmware back. There is no backup of its own yet: the page asks for a full copy of the
FM-1 with M-Flasher instead. It opens from disk with a double-click."""
import base64
import datetime
import hashlib
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
APP = ROOT / "app"
BASE = ROOT / "base"
sys.path.insert(0, str(BASE / "tools"))
import make_site as ms  # noqa: E402

NAME = "ThereWolf"
FLASHER = "https://github.com/jvitkauskas/m-flasher"


def fonts_inline():
    """fm1-base's page fonts (Barlow, SIL OFL 1.1) as one <style>, the files inside it"""
    css = (BASE / "web" / "fonts" / "fonts.css").read_text(encoding="utf-8")
    def data(m):
        b = (BASE / "web" / "fonts" / m.group(1)).read_bytes()
        return f"url(data:font/woff2;base64,{base64.b64encode(b).decode()})"
    return "<style>\n" + re.sub(r"url\(([^)]+\.woff2)\)", data, css) + "\n</style>"


def embed_fetch(files):
    """a script that answers fetch() for the given names from inside the page"""
    table = json.dumps({k: base64.b64encode(v).decode() for k, v in files.items()})
    return ("<script>\n/* the packages, inside the page (tools/make_installer.py): fetch() of these names is answered "
            "from here, so the page works opened from disk */\n(() => {\n  const FILES = " + table + ";\n"
            "  const real = window.fetch ? window.fetch.bind(window) : null;\n"
            "  window.fetch = (u, o) => {\n"
            "    const k = typeof u === 'string' ? u : (u && u.url) || '';\n"
            "    if (Object.prototype.hasOwnProperty.call(FILES, k)) {\n"
            "      const bin = atob(FILES[k]), b = new Uint8Array(bin.length);\n"
            "      for (let i = 0; i < bin.length; i++) b[i] = bin.charCodeAt(i);\n"
            "      return Promise.resolve(new Response(b, { status: 200, headers: { 'Content-Type': 'application/octet-stream' } }));\n"
            "    }\n"
            "    return real ? real(u, o) : Promise.reject(new Error('no fetch'));\n"
            "  };\n})();\n</script>\n")


def one(html, what, old, new):
    if html.count(old) != 1:
        raise SystemExit(f"{what}: expected {old!r} once (fm1-base's page changed?)")
    return html.replace(old, new)


def main():
    pkg = Path(sys.argv[1]) if len(sys.argv) > 1 else APP / "build" / "therewolf.fwsc"
    out = Path(sys.argv[2]) if len(sys.argv) > 2 else ROOT / "dist"
    conf = ms.read_conf(APP / "fm1.toml")
    raw = pkg.read_bytes()
    product = ms.product_of(raw)
    if not product.startswith(conf["id_prefix"]) or b"FELUCCA-LOADER-1" not in raw:
        raise SystemExit(f"{pkg}: {product!r} is not ThereWolf's package, or it has no update loader")
    version = re.search(r'#define APP_VERSION "([^"]+)"', (APP / "app.h").read_text()).group(1)
    pkg_name = f"embedded/therewolf-{version}.fwsc"
    boot = BASE / "web" / "m-bootloader" / f"fm1-uboot-{ms.MBOOT_VERSION}.fwsc"
    boot_name = f"embedded/m-bootloader-{ms.MBOOT_VERSION}.fwsc"
    html = (BASE / "web" / "installer.html").read_text(encoding="utf-8")
    lib = "\n".join(ms.strip_module((BASE / "web" / f).read_text(encoding="utf-8")) for f in ("fm1ports.js", "fm1pkg.js", "fm1ota.js"))
    meta = json.dumps({"version": version, "product": product, "pkg": pkg_name, "backup": True, "res": None,
                       "boot": {"pkg": boot_name, "version": ms.MBOOT_VERSION, "sha256": hashlib.sha256(boot.read_bytes()).hexdigest()}})
    # the backup this page can offer is the whole FM-1's, by M-Flasher
    page = "web/installer.html"
    html = one(html, page, "Installing can lose what {{NAME}} has saved.", "Installing can lose the sounds and settings on your FM-1 now, whichever firmware it runs. Make a full copy of it first.")
    html = one(html, page, 'backuplink: "Back up {{NAME}}"', 'backuplink: "Get M-Flasher"')
    if html.count('href="../backup/"') != 2:
        raise SystemExit(f"{page}: its backup links changed")
    html = html.replace('href="../backup/"', f'href="{FLASHER}"')
    repo = conf.get("repo", "")
    for key, val in (("RES", f"{NAME}'s data"), ("RES_JA", f"{NAME} のデータ"), ("NAME", NAME), ("REPO", repo),
                     ("REPO_SHORT", re.sub(r"^https?://", "", repo)), ("LICENSE", conf.get("licence", "MPL-2.0")), ("CREDITS", "")):
        html = html.replace("{{" + key + "}}", val)
    for mark, val in (("/*LIB*/", lib), ("/*META*/", meta), ("/*APP*/", "null")):
        html = one(html, page, mark, val)
    built = datetime.datetime.now(datetime.timezone.utc).strftime("%-d %b %Y, %H:%M UTC")
    box = (f'<div class="fwbox" role="note" aria-label="The firmware in this page"><p class="fwname">{NAME} {version}</p>'
           f'<p>An air theremin. Play it with an Android phone as a wand, a bare hand over the phone’s camera, or a hand close over the keys.</p>'
           f'<p><b>New in 0.12:</b> MIDI both ways. Turn thirty controls by CC, send your tempo to your computer, and Start and Stop work in both directions.</p>'
           f'<p><b>New in 0.11.2:</b> the kick makes room in the mix, HAND LEVEL sets how loud you are beside the music, and STOP stops the music while your hand plays on.</p>'
           f'<p><b>New in 0.11:</b> twelve genres, from ambient to funk, that write their own songs while you play the lead; shake for another one. And a clearer page layout, where each button asks one thing.</p>'
           f'<p><b>Also in it:</b> tracks that write themselves, strumming and songs, a choir, arpeggios, drums, two sounds at once, sounds you draw or scan from a face, large print, and MIDI out over USB.</p>'
           f'<p><b>Before you update:</b> press SAVE on the FM-1. Your drawn waves, your own songs and what makes it easier to read and play are kept. The other settings start fresh.</p>'
           f'<p>It has been tested on one FM-1.</p>'
           f'<p class="small">Built {built}. Identity {product}, {len(raw):,} bytes, SHA-256 <code>{hashlib.sha256(raw).hexdigest()[:16]}</code>…</p></div>')
    html = one(html, page, f"<h1>Install {NAME}</h1>", f"<h1>Install {NAME}</h1>\n  {box}")
    html = one(html, page, "</style>", """  .fwbox { border: 2px solid var(--accent); border-radius: 10px; padding: 10px 14px; margin: 0 0 20px; }
  .fwbox p { margin: 0 0 4px; }
  .fwbox .fwname { font-weight: 600; font-size: 18px; }
  .fwbox code { font-size: 12px; }
</style>""")
    # (no guide page yet: the way back becomes what comes next)
    html, n = re.subn(r'<p><a href="\.\./" data-t="manual">[^<]*</a></p>', '<h2>Once it is on</h2>\n  <p>On your Android phone, open <a href="https://bestchickcorea.github.io/ThereWolf/phone/">bestchickcorea.github.io/ThereWolf/phone/</a> in Chrome, press Connect and choose FM-1. '
                      'Turn MASTER low first. SEL switches between WAND, HAND and MINI; REC teaches it your lowest and highest note. <a href="https://bestchickcorea.github.io/ThereWolf/manual/">Read the guide</a>.</p>', html)
    if n != 1:
        raise SystemExit(f"{page}: its link back changed")
    html = one(html, page, "<head>", "<head>\n" + embed_fetch({pkg_name: raw, boot_name: boot.read_bytes()}))
    if "../fonts/fonts.css" in html:
        html = re.sub(r'<link[^>]*\.\./fonts/fonts\.css[^>]*>', lambda m: fonts_inline(), html)
    left = re.findall(r"\{\{[A-Z_]+\}\}", html)
    if left:
        raise SystemExit(f"installer: not filled in: {sorted(set(left))}")
    # claret, cream and gold, as ThereWolf's other pages: contrast 4.5:1 or more, light and dark
    for old, new in (("--bg: #faf4e8; --fg: #48392f; --dim: #6e5c4b; --accent: #b84a1e;", "--bg: #fbf2df; --fg: #2e0b18; --dim: #6b4450; --accent: #8a1f44;"),
                     ("--bg: #1c1814; --fg: #f2e8d8; --dim: #b3a28e; --accent: #f28a5a; --on-accent: #2a140a;", "--bg: #1f0911; --fg: #f8ead0; --dim: #d8b9a4; --accent: #f0ba5c; --on-accent: #2e0b18;")):
        if old not in html:                      # (the dark ones are there twice: chosen by hand, and by the computer)
            raise SystemExit(f"{page}: its colors changed")
        html = html.replace(old, new)
    out.mkdir(parents=True, exist_ok=True)
    (out / f"{NAME} Installer.html").write_text(html, encoding="utf-8")
    print(f"installer {NAME} Installer.html ({len(html) // 1024} KB): {version}, {product}")


if __name__ == "__main__":
    main()
