/* SPDX-License-Identifier: MPL-2.0
 * STRUM: strings under a finger or a mouse, low on the left to high on the right, and over them the song's chords to choose from. One set of code
 * for the phone's page and the emulator (tools/make_pages.py puts it in them). What it says to the FM-1: docs/PROTOCOL.md */
'use strict';
const STRUM = (() => {
  const NOTE = ['C', 'C♯', 'D', 'D♯', 'E', 'F', 'F♯', 'G', 'G♯', 'A', 'A♯', 'B'];
  const KIND = ['', '', '', 'm', '7', 'maj7', 'm7', 'add9', 'm add9', '9', 'maj9', 'm9', '6', 'm6', 'sus2', 'sus4', '7sus4', 'dim', 'm7♭5', 'dim7', 'aug', '5', ' *'];
  const name = (root, kind) => (kind ? NOTE[root % 12] + (KIND[kind] ?? '') : '');
  /* where a finger goes from u to v, both 0..1 across: the strings it crosses, in turn */
  const crossed = (u, v, n) => { const o = [], at = i => (i + 0.5) / n; if (v > u) { for (let i = 0; i < n; i++) if (at(i) > u && at(i) <= v) o.push(i); } else for (let i = n - 1; i >= 0; i--) if (at(i) < u && at(i) >= v) o.push(i); return o; };
  /* pluck(string, how hard 1..127), stroke(): a strum begins, chord(1..8, 127 the next), thumb({x, y} 0..1, or null) */
  function pad(box, { pluck = () => {}, stroke = () => {}, chord = () => {}, thumb = () => {} } = {}) {
    const cv = document.createElement('canvas'), row = document.createElement('div'), g = cv.getContext('2d'), hit = new Float64Array(16).fill(-1e9), fingers = new Map(), chords = Array.from({ length: 9 }, () => [0, 0]);
    let n = 0, song = false, now = 0, going = 0;
    cv.setAttribute('role', 'img'); cv.setAttribute('aria-label', 'The strings: draw a finger across them'); row.className = 'chords'; row.setAttribute('role', 'group'); row.setAttribute('aria-label', 'The song’s chords');
    const press = (b, f) => { b.type = 'button'; b.addEventListener('pointerdown', e => { e.preventDefault(); f(); }); b.addEventListener('click', e => { if (!e.detail) f(); }); b.addEventListener('contextmenu', e => e.preventDefault()); return b; };   /* (at once, not when let go; a click with no pointer is a keyboard's) */
    const buttons = Array.from({ length: 8 }, (_, i) => press(document.createElement('button'), () => chord(i + 1)));
    row.append(...buttons); box.replaceChildren(row, cv);
    function draw() {
      const W = cv.width, H = cv.height, t = performance.now(), u = Math.max(1, W / 360); let live = false;
      g.clearRect(0, 0, W, H);
      const label = song ? '' : name(...chords[0]);
      if (label) { g.fillStyle = 'rgba(255,207,107,.28)'; g.font = `700 ${Math.round(Math.min(H * 0.5, W * 0.3))}px system-ui,sans-serif`; g.textAlign = 'center'; g.textBaseline = 'middle'; g.fillText(label, W / 2, H / 2); }
      for (let i = 0; i < n; i++) {
        const x = (i + 0.5) / n * W, age = (t - hit[i]) / 1000, a = age < 0.7 ? Math.exp(-age * 5) : 0, sway = a * W / n * 0.3 * Math.sin(age * 90);
        live ||= a > 0; g.beginPath(); g.moveTo(x, 0); g.quadraticCurveTo(x + sway * 2, H / 2, x, H);
        g.strokeStyle = a > 0.05 ? '#fff' : i % 3 ? '#d9a441' : '#ffcf6b'; g.lineWidth = (3.4 - 2 * i / n + 3 * a) * u; g.stroke();
      }
      going = live ? requestAnimationFrame(draw) : 0;
    }
    const again = () => { if (!going) going = requestAnimationFrame(draw); };
    function fit() { const r = cv.getBoundingClientRect(), k = Math.min(2, globalThis.devicePixelRatio || 1); if (!r.width) return; cv.width = Math.round(r.width * k); cv.height = Math.round(r.height * k); draw(); }
    const play = (i, v) => { hit[i] = performance.now(); pluck(i, Math.max(1, Math.min(127, Math.round(v)))); again(); };
    const where = e => { const r = cv.getBoundingClientRect(); return [(e.clientX - r.left) / r.width, (e.clientY - r.top) / r.height]; };
    const tell = f => thumb(f ? { x: Math.max(0, Math.min(1, f.u)), y: Math.max(0, Math.min(1, 1 - f.y)) } : null);
    cv.addEventListener('pointerdown', e => {
      if (!n) return;
      e.preventDefault(); try { cv.setPointerCapture(e.pointerId); } catch (_) { /* a made-up pointer */ }
      const [u, y] = where(e), i = Math.max(0, Math.min(n - 1, Math.floor(u * n))), f = { u, y, t: e.timeStamp, v: 0, dir: 0, run: 1, last: i };
      fingers.set(e.pointerId, f); stroke(); play(i, 80); tell(f);
    });
    cv.addEventListener('pointermove', e => {
      const f = fingers.get(e.pointerId); if (!f) return;
      for (const q of e.getCoalescedEvents?.().length ? e.getCoalescedEvents() : [e]) {
        const [u, y] = where(q), dt = Math.max(1, q.timeStamp - f.t) / 1000; f.v += ((Math.abs(u - f.u) / dt) - f.v) * Math.min(1, dt / 0.02);
        for (const i of crossed(f.u, u, n)) {
          if (i === f.last) continue;                   /* (the one touched first, or a tremble on one string) */
          const d = Math.sign(i - f.last);
          if (f.dir && d !== f.dir) { if (f.run >= 3) stroke(); f.run = 0; }      /* back again, after a real strum: a new one */
          f.dir = d; f.run++; f.last = i; play(i, 45 + 82 * Math.min(1, f.v / 3));
        }
        f.u = u; f.y = y; f.t = q.timeStamp;
      }
      tell(f);
    });
    for (const t of ['pointerup', 'pointercancel']) cv.addEventListener(t, e => { fingers.delete(e.pointerId); if (!fingers.size) tell(null); });
    cv.addEventListener('contextmenu', e => e.preventDefault());
    function names() { buttons.forEach((b, i) => { const t = name(...chords[i + 1]); b.textContent = t || '·'; b.disabled = !t; b.setAttribute('aria-pressed', String(now === i + 1)); b.setAttribute('aria-label', t ? `Chord ${i + 1}: ${t}` : `Chord ${i + 1}: left out`); }); }
    names();
    return {
      name, fit, draw,
      get n() { return n; },
      strings(k) { const s = !!(k & 64); k &= 63; if (k === n && s === song) return; if (!k) { fingers.clear(); tell(null); } n = Math.min(16, k); song = s; row.hidden = !s; names(); again(); },
      chord(i, root, kind) { const c = chords[i]; if (!c || (c[0] === root && c[1] === kind)) return; chords[i] = [root, kind]; if (i) names(); else again(); },
      at(i) { if (i !== now) { now = i; names(); } },
      all(down = true) { stroke(); for (let k = 0; k < n; k++) setTimeout(() => play(down ? k : n - 1 - k, 90), k * 28); },
    };
  }
  return { pad, crossed, name };
})();
if (typeof module !== 'undefined') module.exports = STRUM;
