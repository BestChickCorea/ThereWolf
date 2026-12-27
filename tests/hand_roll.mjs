// SPDX-License-Identifier: MPL-2.0
// web/wand.html's roll of a hand, on made hands in 3D: either hand, pointing any way, turned left and right, with a tracker's weak and noisy depth
import fs from 'fs';
const src = fs.readFileSync(new URL('../web/wand.html', import.meta.url), 'utf8'), a = src.indexOf('let turn = 0'), b = src.indexOf('const calmTurn');
const make = () => new Function(src.slice(a, b) + '; return rolled;')();
let seed = 7; const rnd = () => (seed = seed * 16807 % 2147483647) / 2147483647;    // (the same noise each run)
const W = 640, H = 480, rad = Math.PI / 180;
/* points in the picture seen from the phone: the player's right is the picture's left */
function hand(deg, { left = false, aim = 0, depth = 0.6, noise = 0, bias = 0 }) {
  const pt = { 0: [0, 0], 9: [0, 95], 5: [left ? 24 : -24, 92], 17: [left ? -40 : 40, 78] }, p = [];
  for (const i in pt) {
    let [x, y] = pt[i];                                                // x to the player's right, y along the hand
    const lx = x * Math.cos(deg * rad), z = -x * Math.sin(deg * rad);  // right edge down: nearer the phone, so a smaller z
    const c = Math.cos(aim * rad), s = Math.sin(aim * rad), X = lx * c + y * s, Y = -lx * s + y * c, n = () => (rnd() - 0.5) * noise;
    p[i] = { x: 0.5 - (X + n()) / W, y: 0.6 - (Y + n()) / H, z: (z * depth + x * Math.cos(deg * rad) * Math.tan(bias * rad) + n()) / W };
  }
  return p;
}
let bad = 0;
for (const left of [false, true]) for (const aim of [0, 40, -70, 90]) for (const depth of [0.4, 0.7, 1]) for (const bias of [-28, 0, 28]) {
  const r = make(), at = {}; let t = 0;
  const go = to => { let s = 0; for (let i = 0; i < 20; i++) s += r(hand(to, { left, aim, depth, noise: 3, bias }), W, H, t += 50); return s / 20; };
  go(0); for (const d of [0, 30, 60, 85, 60, 30, 0, -30, -60, -85, 0]) at[d] = go(d);
  const ok = Math.abs(at[0]) < 12 && at[30] > 8 && at[60] > 42 && at[85] > 65 && at[-30] < -8 && at[-60] < -42 && at[-85] < -65;
  if (!ok) { bad++; console.log('FAIL', { left, aim, depth, bias }, at); }
}
console.log(bad ? 'FAIL hand roll' : 'ok hand roll: both hands, four directions, three depths, three leans');
process.exit(bad ? 1 : 0);
