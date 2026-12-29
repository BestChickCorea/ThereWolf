/* SPDX-License-Identifier: MPL-2.0
 * SCAN: 16 waves of 64 points out of a face or a picture, a line of it each, from top to bottom. Points -1..1 */
'use strict';
const SCAN = (() => {
  const ROWS = 16, N = 64;
  /* a line made ready to be a wave: its lean and its bow (the head's own roundness) taken away as far as detail (0..1) says, its middle at 0, as tall as it can be */
  function ready(r, detail) {
    const n = r.length, t = r.map((_, i) => 2 * i / (n - 1) - 1), s = k => t.reduce((a, x) => a + x ** k, 0) / n, m = k => r.reduce((a, y, i) => a + y * t[i] ** k, 0) / n;
    const s2 = s(2), s4 = s(4), a1 = m(1) / s2, a2 = (m(2) - s2 * m(0)) / (s4 - s2 * s2), a0 = m(0) - a2 * s2;
    let w = r.map((y, i) => y - a0 - detail * (a1 * t[i] + a2 * (t[i] * t[i] - s2)));
    /* its two ends brought together, so that it doesn't click round */
    const gap = w[n - 1] - w[0]; w = w.map((y, i) => y - gap * (i / (n - 1) - 0.5));
    const mean = w.reduce((a, y) => a + y, 0) / n; w = w.map(y => y - mean);
    const top = Math.max(1e-9, ...w.map(Math.abs)); return w.map(y => y / top);
  }
  /* SHAPE: the tracker's 468 points (x, y, z on one scale) -> how far each place on the face stands out from it. The face's own axes, so turning or
   * leaning the head changes little */
  function relief(p) {
    const sub = (a, b) => [a.x - b.x, a.y - b.y, a.z - b.z], dot = (a, b) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2], len = a => Math.hypot(...a) || 1e-9;
    const across = sub(p[454], p[234]), down = sub(p[152], p[10]), wide = len(across), u = across.map(x => x / wide), k = dot(down, u), v0 = down.map((x, i) => x - k * u[i]), tall = len(v0), v = v0.map(x => x / tall);
    const n = [u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]], o = { x: (p[454].x + p[234].x) / 2, y: (p[10].y + p[152].y) / 2, z: (p[454].z + p[234].z) / 2 };
    const pts = p.slice(0, 468).map(q => { const d = sub(q, o); return [dot(d, u) / wide * 2, dot(d, v) / tall * 2, dot(d, n) / wide]; });
    const sign = pts[1][2] < 0 ? -1 : 1;                /* (the tip of the nose is out) */
    return Array.from({ length: ROWS }, (_, r) => Array.from({ length: N }, (_, c) => {
      const y = -0.72 + 1.5 * r / (ROWS - 1), x = (-1 + 2 * c / (N - 1)) * 0.82 * Math.sqrt(1 - 0.45 * y * y); let a = 0, b = 0;
      for (const q of pts) { const d = (q[0] - x) ** 2 + (q[1] - y) ** 2; if (d < 0.09) { const w = 1 / (d + 0.0006) ** 1.5; a += w * q[2]; b += w; } }
      return b ? sign * a / b : 0;
    }));
  }
  /* LIGHT: how bright the picture is; px: RGBA, w x h */
  function light(px, w, h) {
    return Array.from({ length: ROWS }, (_, r) => Array.from({ length: N }, (_, c) => {
      const x0 = Math.floor(c * w / N), x1 = Math.max(x0 + 1, Math.floor((c + 1) * w / N)), y0 = Math.floor(r * h / ROWS), y1 = Math.max(y0 + 1, Math.floor((r + 1) * h / ROWS)); let s = 0;
      for (let y = y0; y < y1; y++) for (let x = x0; x < x1; x++) { const i = 4 * (y * w + x); s += 0.3 * px[i] + 0.59 * px[i + 1] + 0.11 * px[i + 2]; }
      return s / ((x1 - x0) * (y1 - y0) * 255);
    }));
  }
  /* a wave's overtones, for an oscillator, evened in loudness */
  function tones(w) {
    const re = new Float32Array(32), im = new Float32Array(32); let e = 1e-9;
    for (let h = 1; h < 32; h++) { for (let i = 0; i < N; i++) { re[h] += w[i] * Math.cos(2 * Math.PI * h * i / N) / 32; im[h] += w[i] * Math.sin(2 * Math.PI * h * i / N) / 32; } e += (re[h] ** 2 + im[h] ** 2) * Math.sqrt(Math.min(h, 8)); }
    const k = 1 / Math.sqrt(e); return { re: re.map(x => x * k), im: im.map(x => x * k) };
  }
  /* how unlike two sets sound: the mean difference of their overtones' levels, dB, of those either has at all */
  function unlike(a, b) {
    let s = 0, n = 0; const L = w => { const t = tones(w); return Array.from(t.re, (x, i) => Math.hypot(x, t.im[i])); };
    a.forEach((w, r) => { const x = L(w), y = L(b[r]); for (let h = 1; h < 16; h++) if (Math.max(x[h], y[h]) > 0.02) { s += Math.abs(20 * Math.log10((x[h] + 0.005) / (y[h] + 0.005))); n++; } });
    return n ? s / n : 0;
  }
  /* the four lines that become PAINT's tones: a face's forehead, eyes, nose and mouth; a picture's quarters. As PAINT's points, 0..127 */
  const LINES = { shape: [1, 4, 8, 11], light: [2, 6, 10, 14] };
  const four = (raw, kind, detail) => LINES[kind].map(r => ready(raw[r], detail).map(y => Math.max(0, Math.min(127, Math.round(64 + 63 * y)))));
  return { ROWS, N, LINES, four, ready, relief, light, tones, unlike };
})();
if (typeof module !== 'undefined') module.exports = SCAN;
