/* SPDX-License-Identifier: MPL-2.0
 * PAINT: a wave of 64 points drawn with a finger, a mouse, or a fingertip in front of the camera. One set of code for the phone's page and the
 * emulator (tools/make_pages.py puts it in them). Points: 0 (bottom) .. 127 (top), 64 the middle */
'use strict';
const PAINT = (() => {
  const N = 64, NAMES = ['', 'SOUND: TONE 1', 'SOUND: TONE 2', 'SOUND: TONE 3', 'SOUND: TONE 4', 'MOVEMENT: WOBBLE'];
  /* cv: the canvas. begin(), end(): a stroke; points(): some changed (take() has them) */
  function pad(cv, { begin = () => {}, end = () => {}, points = () => {} } = {}) {
    const w = new Float32Array(N).fill(64), todo = new Set(), g = cv.getContext('2d');
    let place = 0, pen = false, last = null, first = 0, lo = N, hi = -1, trail = [], tip = null;
    const box = () => { const W = cv.width, H = cv.height, m = 0.06; return { x: W * m, y: H * 0.16, w: W * (1 - 2 * m), h: H * 0.70 }; };
    function draw() {
      const b = box(), W = cv.width, H = cv.height, u = Math.max(2, Math.min(W, 2 * H) / 200);
      const ink = place === 5 ? '#8fd8ff' : '#ffcf6b';       /* (the wobble is no sound: it has a color of its own) */
      g.clearRect(0, 0, W, H);
      g.fillStyle = 'rgba(58,13,30,.55)'; g.fillRect(b.x, b.y, b.w, b.h);
      g.strokeStyle = place === 5 ? ink : '#d9a441'; g.lineWidth = u / 1.5; g.strokeRect(b.x, b.y, b.w, b.h);
      g.beginPath(); g.moveTo(b.x, b.y + b.h / 2); g.lineTo(b.x + b.w, b.y + b.h / 2); g.strokeStyle = 'rgba(248,234,208,.35)'; g.stroke();
      g.beginPath(); for (let i = 0; i < N; i++) g[i ? 'lineTo' : 'moveTo'](b.x + b.w * i / (N - 1), b.y + b.h * (1 - w[i] / 127));
      g.strokeStyle = ink; g.lineWidth = 2 * u; g.lineJoin = g.lineCap = 'round'; g.shadowColor = ink; g.shadowBlur = pen ? 5 * u : 0; g.stroke(); g.shadowBlur = 0;
      if (tip) { g.beginPath(); g.arc(tip[0], tip[1], (pen ? 4 : 3) * u, 0, 7); g.fillStyle = pen ? '#fff' : 'rgba(255,255,255,.55)'; g.fill(); }
      g.fillStyle = '#f8ead0'; g.font = `700 ${Math.round(Math.min(H * 0.085, W * 0.058))}px system-ui,sans-serif`; g.textBaseline = 'middle'; g.fillText(NAMES[place] ?? '', b.x, b.y / 2);
      const s = place === 5 ? '' : sharp(); g.textAlign = 'right'; g.fillText(s, b.x + b.w, b.y / 2); g.textAlign = 'left';
    }
    /* soft to bright: how much of the wave is in its higher overtones */
    function sharp() {
      let low = 0, all = 1e-9;
      for (let h = 1; h < 32; h++) { let a = 0, c = 0; for (let i = 0; i < N; i++) { a += w[i] * Math.sin(2 * Math.PI * h * i / N); c += w[i] * Math.cos(2 * Math.PI * h * i / N); } const p = a * a + c * c; all += p * h; if (h < 3) low += p * h; }
      const r = 1 - low / all; return all < 1 ? 'SILENT' : r < 0.12 ? 'SOFT' : r < 0.45 ? 'WARM' : r < 0.7 ? 'BRIGHT' : 'BUZZY';
    }
    const put = (i, v) => { v = Math.max(0, Math.min(127, v)); w[i] = v; todo.add(i); lo = Math.min(lo, i); hi = Math.max(hi, i); };
    /* the pen at x, y, in the canvas's own pixels: every point from the last place to this one */
    function at(x, y) {
      const b = box(), i = Math.max(0, Math.min(N - 1, (x - b.x) / b.w * (N - 1))), v = Math.max(0, Math.min(127, (1 - (y - b.y) / b.h) * 127));
      tip = [Math.max(b.x, Math.min(b.x + b.w, x)), Math.max(b.y, Math.min(b.y + b.h, y))];
      if (pen) {
        const [j, q] = last ?? [i, v], a = Math.min(i, j), z = Math.max(i, j);
        if (z - a < 0.5) put(Math.round(i), v); else for (let k = Math.ceil(a); k <= z; k++) put(k, q + (v - q) * (k - j) / (i - j));
        last = [i, v]; points();
      }
      draw();
    }
    function down() { if (pen || !place) return; pen = true; last = null; lo = N; hi = -1; begin(); draw(); }
    /* rough: a stroke from the camera has a dozen points a second, joined by straight lines. Its corners are rounded off */
    function up(rough) {
      if (!pen) return;
      if (rough && hi - lo > 4) for (let r = 0; r < 3; r++) { const o = w.slice(); for (let i = lo + 1; i < hi; i++) put(i, (o[i - 1] + 2 * o[i] + o[i + 1]) / 4); }
      pen = false; last = null; points(); end(); draw();
    }
    const where = e => { const r = cv.getBoundingClientRect(); return [(e.clientX - r.left) * cv.width / r.width, (e.clientY - r.top) * cv.height / r.height]; };
    cv.addEventListener('pointerdown', e => { if (!place) return; e.preventDefault(); try { cv.setPointerCapture(e.pointerId); } catch (_) { /* a made-up pointer */ } down(); at(...where(e)); });
    cv.addEventListener('pointermove', e => { if (pen && last) for (const q of e.getCoalescedEvents?.().length ? e.getCoalescedEvents() : [e]) at(...where(q)); });
    for (const t of ['pointerup', 'pointercancel']) cv.addEventListener(t, () => { tip = null; up(false); });
    return {
      N, NAMES, draw, at, down, up, box,
      get pen() { return pen; }, get place() { return place; }, get wave() { return w; }, get left() { return todo.size; },
      show(p) { if (p === place) return; if (pen) up(false); place = p; tip = null; todo.clear(); draw(); },
      set(i, v) { if (!pen && !todo.has(i)) w[i] = v; },
      hover(x, y) { tip = x === null ? null : [x, y]; draw(); },
      take(n) { const o = []; for (const i of todo) { if (o.length >= n) break; todo.delete(i); o.push([i, Math.round(w[i])]); } return o; },
    };
  }
  /* SCAN (web/scankeep.html): a frame over the page, until it hands over its four waves, or none */
  const four = w => Array.isArray(w) && w.length === 4 && w.every(x => x.length === N && x.every(v => Number.isInteger(v) && v >= 0 && v < 128));
  function scan(done, live) {
    const f = document.createElement('iframe'); f.src = '../scan/keep.html' + (live ? '?live' : ''); f.allow = 'camera'; f.title = 'Scan a face'; f.style.cssText = 'position:fixed;inset:0;width:100%;height:100%;border:0;z-index:99;background:#3a0d1e';
    const got = e => { if (e.origin !== location.origin || e.source !== f.contentWindow || e.data?.therewolf !== 'scan') return; if ('live' in e.data) { if (live && (!e.data.live || four(e.data.live))) live(e.data.live || null); return; } removeEventListener('message', got); f.remove(); const w = e.data.waves; done(four(w) ? w : null); };
    addEventListener('message', got); document.body.append(f); f.focus();
  }
  /* its messages: CC 112 says which tone the points are for, 0 the end */
  const scanned = waves => [...waves.flatMap((w, k) => [[[0xB0, 112, k + 1]], ...Array.from({ length: N / 4 }, (_, i) => [0, 1, 2, 3].map(j => [0xA0, 4 * i + j, w[4 * i + j]]))]), [[0xB0, 112, 0]]];
  /* LIVE: the newest four waves in, and out of next() a packet's worth at a time, of where they differ most from what was sent. Nothing queues up: what
   * is old by its turn is never sent. CC 113: 1 it begins, 2 what is there is kept, 0 what was there before comes back */
  function follow() {
    let want = null; const sent = Array.from({ length: 4 }, () => new Int16Array(N).fill(-1000)); let at = 0;
    const gap = (k, i) => Math.abs(want[k][i] - sent[k][i]);
    return {
      to(w) { want = w; },
      get left() { return !!want && want.some((w, k) => w.some((_, i) => gap(k, i) >= 2)); },
      lost() { at = 0; for (const s of sent) s.fill(-1000); },      /* (a packet didn't go: all of it again) */
      next(least = 2) {
        if (!want) return null; let k = -1, most = 0;
        for (let q = 0; q < 4; q++) { let s = 0; for (let i = 0; i < N; i++) { const g = gap(q, i); if (g >= least) s += Math.min(g, 127); } if (s > most * (k + 1 === at ? 1.5 : 1)) { most = s; k = q; } }
        if (k < 0) return null; const o = []; if (at !== k + 1) o.push([0xB0, 112, at = k + 1]);
        const far = Array.from({ length: N }, (_, i) => i).filter(i => gap(k, i) >= least).sort((a, b) => gap(k, b) - gap(k, a));
        for (const i of far.slice(0, 4 - o.length)) { sent[k][i] = want[k][i]; o.push([0xA0, i, want[k][i]]); } return o;
      },
    };
  }
  return { N, NAMES, pad, scan, scanned, follow };
})();
if (typeof module !== 'undefined') module.exports = PAINT;
