# SPDX-License-Identifier: MPL-2.0
"""web/wand.html's HAND in Chrome: the real tracker (npm @mediapipe/hands, served in jsdelivr's place) on a camera that shows a DRAWN hand,
moved nearer and farther. It shows the page works and height follows size; not how well a phone sees a real hand.
    python3 tests/hand_page.py MEDIAPIPE_DIR [SHOT.png]"""
import sys, pathlib, mimetypes, http.server, threading, functools
from playwright.sync_api import sync_playwright
MP = pathlib.Path(sys.argv[1]); WEB = pathlib.Path(__file__).resolve().parent.parent / "web"
class Quiet(http.server.SimpleHTTPRequestHandler):
    def log_message(self, *a): pass
srv = http.server.ThreadingHTTPServer(("127.0.0.1", 0), functools.partial(Quiet, directory=str(WEB))); threading.Thread(target=srv.serve_forever, daemon=True).start()
CAM = """
window.size = 0; window.slide = 0;
navigator.mediaDevices.getUserMedia = async () => {
  const c = document.createElement('canvas'); c.width = 640; c.height = 480; const g = c.getContext('2d');
  setInterval(() => { g.fillStyle = '#5b6b78'; g.fillRect(0, 0, 640, 480); if (!window.size) return;
    g.save(); g.translate(320 + window.slide, 300); g.scale(window.size, window.size); const sk = '#d9a27e', ed = '#8f5f45'; g.lineCap = g.lineJoin = 'round';
    const limb = (pts, w) => { for (const [col, e] of [[ed, 3], [sk, 0]]) { g.strokeStyle = col; g.lineWidth = w + e; g.beginPath(); pts.forEach((p, i) => g[i ? 'lineTo' : 'moveTo'](...p)); g.stroke(); } };
    limb([[0, 60], [0, 150]], 58);
    for (const [col, e] of [[ed, 2], [sk, 0]]) { g.fillStyle = col; g.beginPath(); g.roundRect(-44 - e, -42 - e, 88 + 2 * e, 112 + 2 * e, 26); g.fill(); }
    limb([[-34, -30], [-46, -80], [-52, -112]], 19); limb([[-11, -36], [-15, -95], [-17, -132]], 20); limb([[13, -35], [17, -90], [20, -122]], 19); limb([[34, -26], [46, -66], [54, -92]], 16);
    limb([[-30, 36], [-66, 4], [-86, -26]], 22);
    g.fillStyle = sk; g.fillRect(-36, -34, 72, 40);
    g.strokeStyle = '#a8755a'; g.lineWidth = 2.5; for (const l of [[-36, -4, 0, 12, 34, -8], [-34, 14, 2, 26, 30, 34], [-30, 0, -14, 30, -18, 60]]) { g.beginPath(); g.moveTo(l[0], l[1]); g.quadraticCurveTo(l[2], l[3], l[4], l[5]); g.stroke(); }
    g.restore(); }, 33);
  return c.captureStream(30); };
"""
bad = []
with sync_playwright() as p:
    b = p.chromium.launch(executable_path="/usr/bin/google-chrome", args=["--no-sandbox", "--use-gl=angle", "--use-angle=swiftshader", "--enable-unsafe-swiftshader"])
    pg = b.new_page(viewport={"width": 400, "height": 820}); pg.on("pageerror", lambda e: bad.append(str(e)))
    def mp(route):
        f = MP / route.request.url.split("/")[-1]
        route.fulfill(body=f.read_bytes(), content_type=mimetypes.guess_type(f.name)[0] or "application/octet-stream", headers={"Access-Control-Allow-Origin": "*"}) if f.exists() else route.abort()
    pg.route("https://cdn.jsdelivr.net/**", mp); pg.add_init_script(CAM)
    pg.goto(f"http://127.0.0.1:{srv.server_port}/wand.html"); pg.click("#m-hand")
    pg.wait_for_function("document.getElementById('say').textContent.startsWith('Lay the phone')", timeout=120000)
    pg.wait_for_timeout(1500); none = pg.inner_text("#big"); got = []
    for s in (1.2, 1.0, 0.7):
        pg.evaluate(f"window.size = {s}"); pg.wait_for_timeout(4000); got.append((pg.inner_text("#big"), pg.inner_text("#roll"), pg.inner_text("#tilt"), round(pg.evaluate("tilt"))))
        if s == 1.0 and len(sys.argv) > 2: pg.screenshot(path=sys.argv[2])
    flat = pg.evaluate("turn"); slid = []
    for x in (-170, 170):
        pg.evaluate(f"window.slide = {x}"); pg.wait_for_timeout(3000); slid.append(round(pg.evaluate("side"), 2))
    pg.evaluate("window.size = 0"); pg.wait_for_timeout(2500); gone = pg.inner_text("#big")
    pg.click("#m-wand"); pg.wait_for_timeout(300); back = pg.is_visible("#pad") and not pg.is_visible("#cam")
    b.close()
print("flat:", round(flat), "| slid:", slid, "|", end=" ")
print("no hand:", none, "| hand:", got, "| gone:", gone, "| back to WAND:", back, "| errors:", bad)
cms = [float(g[0].split()[0]) for g in got if g[0] != "no hand"]
sys.exit(0 if none == gone == "no hand" and len(cms) == 3 and cms[0] < cms[1] < cms[2] and got[0][3] < got[1][3] < got[2][3] and back and abs(flat) < 20 and slid[0] > 0.65 and slid[1] < 0.35 and not bad else 1)
