// SPDX-License-Identifier: MPL-2.0
// SCAN's sums: a made-up face told from its round head, the same turned and leaned; light; lines made into waves
import { createRequire } from 'node:module'; import assert from 'node:assert/strict';
const S = createRequire(import.meta.url)('../web/scan.js');
/* a head: an ellipsoid with a nose and two eye dips; 468 points over it, the four that set its axes in their places */
function head({ nose = .35, mouth = 0, turn = 0, lean = 0, size = 200 }) {
  const P = []; const z = (x, y) => .55 * Math.sqrt(Math.max(0, 1 - .8 * x * x - .4 * y * y)) + nose * Math.exp(-(x * x) / .02 - (y - .05) ** 2 / .06) - .1 * (Math.exp(-((Math.abs(x) - .38) ** 2) / .015 - (y + .25) ** 2 / .01)) - mouth * Math.exp(-(x * x) / .03 - (y - .5) ** 2 / .02);
  for (let i = 0; i < 468; i++) { const a = Math.sqrt((i + .5) / 468), b = i * 2.39996; P.push([a * Math.cos(b), a * Math.sin(b)]); }
  P[234] = [-1, 0]; P[454] = [1, 0]; P[10] = [0, -1]; P[152] = [0, 1]; P[1] = [0, .05];
  return P.map(([x, y]) => { let q = [x * .75, y, -z(x, y)]; const c = Math.cos(turn), s = Math.sin(turn), d = Math.cos(lean), e = Math.sin(lean); q = [q[0] * c + q[2] * s, q[1], -q[0] * s + q[2] * c]; q = [q[0] * d - q[1] * e, q[0] * e + q[1] * d, q[2]]; return { x: 300 + size * q[0], y: 240 + size * q[1], z: size * q[2] }; });
}
const set = o => S.relief(head(o)).map(r => S.ready(r, 1)), a = set({}), same = set({ turn: .25, lean: .15, size: 120 }), o = set({ mouth: .4 }), b = set({ nose: .15 });
for (const r of a) { assert.equal(r.length, 64); assert(r.every(Number.isFinite) && Math.max(...r.map(Math.abs)) <= 1.0001 && Math.abs(r[0] - r[63]) < 1e-6 && Math.abs(r.reduce((x, y) => x + y)) < 1e-6); }
const nose = a[8]; assert(nose.indexOf(Math.max(...nose)) > 26 && nose.indexOf(Math.max(...nose)) < 38, 'the nose is a hill in the middle');
const d = [same, o, b].map(x => S.unlike(a, x)); assert(d[0] < d[1] * .8, `turning the head (${d[0]}) counts as much as opening the mouth (${d[1]})`);
const px = new Uint8ClampedArray(192 * 192 * 4); for (let y = 0; y < 192; y++) for (let x = 0; x < 192; x++) px.fill(x < 96 ? 220 : 30, 4 * (y * 192 + x), 4 * (y * 192 + x) + 4); const l = S.ready(S.light(px, 192, 192)[3], 0); assert(l[10] > 0 && l[50] < 0 && Math.max(...l) > .5, 'light');
const raw = S.relief(head({})), four = S.four(raw, 'shape', 1); assert(four.length === 4 && four.every(w => w.length === 64 && w.every(v => Number.isInteger(v) && v >= 0 && v <= 127) && Math.max(...w) - Math.min(...w) > 60), 'the four tones'); assert.notDeepEqual(four[0], four[2]); const P = createRequire(import.meta.url)('../web/paint.js').scanned(four); assert(P.length === 69 && P.every(m => m.length <= 4) && P.flat().filter(m => m[0] === 0xA0).length === 256 && P.at(-1)[0][2] === 0, 'its messages');
const t = S.tones(a[8]); assert(t.re.every(Number.isFinite) && t.re[0] === 0);
console.log(`ok scan.js: a turned head differs by ${d[0].toFixed(1)} dB, an open mouth ${d[1].toFixed(1)}, another nose ${d[2].toFixed(1)}`);
