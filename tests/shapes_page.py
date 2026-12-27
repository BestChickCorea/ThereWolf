# SPDX-License-Identifier: MPL-2.0
"""The finger test page (build/pages/shapes) in Chrome, start to finish, with a made-up hand that does what the page asks: every try
counted, the wrong ones named, the results kept and copied. It shows that the page works; not how well a phone sees a real hand.
    python3 tests/shapes_page.py [SHOT.png]"""
import functools, http.server, json, pathlib, sys, threading
from playwright.sync_api import sync_playwright
ROOT = pathlib.Path(__file__).resolve().parent.parent
class Quiet(http.server.SimpleHTTPRequestHandler):
    def log_message(self, *a): pass
srv = http.server.ThreadingHTTPServer(("127.0.0.1", 0), functools.partial(Quiet, directory=str(ROOT / "build/pages"))); threading.Thread(target=srv.serve_forever, daemon=True).start()
FAKE = """
window.liar = false; window.spoken = [];
speechSynthesis.speak = u => window.spoken.push(u.text);
navigator.mediaDevices.getUserMedia = async () => { const c = document.createElement('canvas'); c.width = 640; c.height = 480; const g = c.getContext('2d'); setInterval(() => g.fillRect(0, 0, 640, 480), 33); return c.captureStream(30); };
/* a hand in palms: wrist at 0,0, fingers up the page */
const hand = (up, thumb, pinch) => { const p = [[0, 0]], K = [[-.35, -.95], [-.08, -1], [.18, -.93], [.4, -.8]];
  p.push([-.3, -.2], [-.5, -.45], ...(pinch ? [[-.5, -.8], [-.45, -1.1]] : thumb ? [[-.75, -.65], [-.95, -.85]] : [[-.3, -.6], [.05, -.7]]));
  K.forEach((k, i) => { const l = [.4, .65, .85]; p.push(k); if (pinch && !i) p.push([-.45, -1.35], [-.5, -1.25], [-.46, -1.12]); else p.push(...(up[i] ? l.map(q => [k[0] * (1 + q / 2), k[1] - q]) : [[k[0], k[1] - .25], [k[0], k[1] + .05], [k[0], k[1] + .3]])); }); return p; };
window.pose = 'open'; window.height = 25;
window.Hands = class { setOptions() {} onResults(f) { this.f = f; } async initialize() {} async send() {
  const a = document.getElementById('ask').textContent, m = a.match(/^(\\d+) cm/);
  if (m) { window.height = +m[1]; window.pose = 'open'; } else { const k = Object.entries(FINGERS.NAMES).find(([, n]) => a.startsWith(n)); if (k) window.pose = k[0]; }
  let s = window.pose; if (window.liar && s === '4') s = 'open';
  const n = +s || 0, u = [0, 1, 2, 3].map(i => s === 'open' || s === 'pinch' || i < n), px = .8 * 640 * 9 / window.height;
  this.f({ multiHandLandmarks: s === 'none' ? [] : [hand(u, s === 'open', s === 'pinch').map(([x, y]) => ({ x: .5 + (x + Math.random() * .02) * px / 640, y: .85 + y * px / 480 * (px > 170 ? .9 : 1), z: 0 }))] }); } };
"""
bad = []
with sync_playwright() as p:
    b = p.chromium.launch(executable_path="/usr/bin/google-chrome", args=["--no-sandbox"])
    c = b.new_context(viewport={"width": 400, "height": 820}, permissions=["clipboard-read", "clipboard-write"]); pg = c.new_page(); pg.on("pageerror", lambda e: bad.append(str(e)))
    pg.add_init_script(FAKE); url = f"http://127.0.0.1:{srv.server_port}/shapes/?quick"; pg.goto(url); pg.click("#go"); pg.wait_for_selector("#test", state="visible"); pg.wait_for_timeout(500)
    see = {}
    for s in ("fist", "1", "2", "3", "4", "open", "pinch", "none"):
        pg.evaluate("s => { window.pose = s; window.height = 45; }", s); pg.wait_for_timeout(500); see[s] = pg.evaluate("shape")
    drew = pg.evaluate("trail.length"); pg.evaluate("window.liar = true"); pg.click("#test"); pg.wait_for_timeout(4000)
    if len(sys.argv) > 1: pg.screenshot(path=sys.argv[1])
    pg.wait_for_selector("#verdict", state="visible", timeout=200000); r = pg.evaluate("result"); verdict = pg.inner_text("#verdict"); table = pg.inner_text("#tab")
    pg.wait_for_timeout(800)
    if len(sys.argv) > 1: pg.screenshot(path=sys.argv[1].replace(".png", "-end.png"), full_page=True)
    pg.click("#copy"); pg.wait_for_timeout(300); copied = pg.evaluate("navigator.clipboard.readText()"); tries = json.loads(copied.split("The numbers:\n")[1])
    said = pg.evaluate("window.spoken.length"); pg.reload(); kept = pg.is_visible("#verdict") and pg.inner_text("#verdict") == verdict
    b.close()
print(see, "| drew", drew, "|", verdict, "| copied", len(copied), "| said", said, "| kept", kept, "|", bad); print(table)
assert all(see[s] == s for s in see if s != "none") and see["none"] is None and drew == 1 and not bad, see
assert len(tries) == 35 and r["whole"] and verdict == "30 of 35 right" and all((t["got"] == t["want"]) == (t["want"] != "4") for t in tries), verdict
assert all(len(t["p"]) == 63 for t in tries) and {t["h"] for t in tries} == {"low", "middle", "high"} and kept and said >= 39
print("ok the finger test page")
