// SPDX-License-Identifier: MPL-2.0
// web/wand.html's own script with a stand-in phone and FM-1: what it writes, and that the round trip closes. No real Bluetooth.
import assert from 'node:assert/strict'; import { readFileSync } from 'node:fs'; import vm from 'node:vm';
const js = readFileSync(new URL('../web/wand.html', import.meta.url), 'utf8').match(/<script>([\s\S]*)<\/script>/)[1].replace('/*FINGERS*/', () => readFileSync(new URL('../web/fingers.js', import.meta.url), 'utf8')), vib = [];
const el = {}, on = {}, writes = []; let heard, now = 1000; const ticks = [];
const mk = () => ({ setAttribute() {}, classList: { add() {}, remove() {}, toggle() {} }, setPointerCapture() {}, getBoundingClientRect: () => ({ left: 0, top: 0, width: 100, height: 100 }), textContent: '' });
const chr = { addEventListener: (_, f) => { heard = f; }, startNotifications: async () => {}, writeValueWithoutResponse: async d => { writes.push([...d]); if (d.length === 17 && (d[14] === 0xE3)) { now += 12; const v = Uint8Array.of(0x80, 0x80, 0xEF, d[15], d[16]); heard({ target: { value: new DataView(v.buffer) } }); } } };
const dev = { name: 'FM-1 0001', addEventListener() {}, gatt: { connected: true, connect: async () => ({ getPrimaryService: async () => ({ getCharacteristic: async () => chr }) }), disconnect() {} } };
const ctx = { document: { getElementById: i => (el[i] ??= mk()), addEventListener() {}, hidden: false }, navigator: { vibrate: v => vib.push(v), bluetooth: { requestDevice: async () => dev } }, addEventListener: (t, f) => { on[t] = f; }, performance: { now: () => now }, setInterval: f => { ticks.push(f); return ticks.length; }, clearInterval() {}, Math, localStorage: { getItem: () => null, setItem() {} }, JSON, Uint8Array, Map, Promise, console };
vm.createContext(ctx); vm.runInContext(js, ctx);
const val = (d, st) => { for (let i = 1; i + 3 < d.length + 0 || i + 3 === d.length - 0; i += 4) if (d[i + 1] === st) return d[i + 2] | d[i + 3] << 7; };
on.deviceorientation({ beta: 45, gamma: 0 }); await el.go.onclick();
const beat = ticks.at(-1), idle = () => new Promise(r => setImmediate(r)), pose = async () => { await idle(); now += 200; beat(); await idle(); }; await pose(); await pose();
let last = writes.at(-1);
assert.equal(last.length, 17); assert(writes.every(w => w.length <= 20), 'a packet over 20 bytes needs a bigger MTU');
assert(Math.abs(val(last, 0xE0) / 16383 * 180 - 90 - 45) < 0.02, 'tilt'); assert(Math.abs(val(last, 0xE1) / 16383 * 360 - 180) < 0.05, 'roll');
assert(writes.some(w => val(w, 0xE4) === 120), 'the round trip, 12 ms, sent as 120');
on.deviceorientation({ beta: 89.9, gamma: 0 }); await pose(); const a = val(writes.at(-1), 0xE0);
on.deviceorientation({ beta: 90.1, gamma: 0 }); await pose(); assert(Math.abs(val(writes.at(-1), 0xE0) - a) < 40, 'no jump past straight up');
on.deviceorientation({ beta: 179, gamma: 0 }); await pose(); assert(writes.some(w => w.includes(0xB0) && w.at(-1) === 127), 'face down');
el.pad.onpointerdown({ pointerId: 1, clientX: 50, clientY: 25 }); await pose(); assert(writes.some(w => w.includes(0x90) && w.length <= 20), 'the thumb');
/* ThereWolf 0.1 says so: the page answers with its mode, and SEL on the FM-1 switches it */
const from = (...m) => { const v = Uint8Array.of(0x80, 0x80, ...m); heard({ target: { value: new DataView(v.buffer) } }); }, cc = n => writes.filter(w => { for (let i = 1; i < w.length; i++) if (w[i] === 0xB0 && w[i + 1] === n) return true; return false; }).length;
from(0xBF, 103, 1); await pose(); assert.equal(cc(102), 1, 'the page says its mode'); from(0xBF, 103, 1); await pose(); assert.equal(cc(102), 1, 'once');
assert(writes.every(w => w.length <= 20), 'packets');
/* a reading of the motion goes at once, no timer */
await idle(); const n0 = writes.length; on.deviceorientation({ beta: 10, gamma: 0 }); await idle(); assert(Math.abs(val(writes.at(-1), 0xE0) / 16383 * 180 - 90 - 10) < 0.02 && writes.length > n0, 'at once');
/* in HAND: a real tracker's points in, the shape out (CC 105) in packets that fit; a buzz for a shape only once the FM-1 uses them, and for a note */
vm.runInContext("mode = 'hand'; $('vid').videoWidth = 480; $('vid').videoHeight = 640; $('ink').getContext = () => ({ clearRect() {}, beginPath() {}, moveTo() {}, lineTo() {}, stroke() {} });", ctx);
const hand = (up, thumb) => { const p = [[0, 0]], K = [[-.35, -.95], [-.08, -1], [.18, -.93], [.4, -.8]]; p.push([-.3, -.2], [-.5, -.45], ...(thumb ? [[-.75, -.65], [-.95, -.85]] : [[-.3, -.6], [.05, -.7]])); K.forEach((k, i) => p.push(k, ...(i < up ? [.4, .65, .85].map(q => [k[0] * (1 + q / 2), k[1] - q]) : [[k[0], k[1] - .25], [k[0], k[1] + .05], [k[0], k[1] + .3]]))); return p.map(([x, y]) => ({ x: .5 + x * 100 / 480, y: .8 + y * 100 / 640, z: 0 })); };
ctx.HANDS = { 2: hand(2, false), 0: hand(0, false), 5: hand(4, true), 7: hand(4, true) }; { const p = ctx.HANDS[7]; p[4] = { ...p[8] }; p[8] = p[4] = { x: p[6].x - .02, y: p[6].y + .06, z: 0 }; p[7] = { ...p[6] }; } const show = async (k, n = 4) => { for (let i = 0; i < n; i++) { now += 40; vm.runInContext(`found({ multiHandLandmarks: [HANDS[${k}]] })`, ctx); await idle(); await idle(); } }, sent = () => { const w = writes.findLast(q => q.some((v, i) => v === 0xB0 && q[i + 1] === 105)); return w && w[w.indexOf(105) + 1]; };
await show(2); assert.equal(sent(), 3, 'two fingers'); await show(0); assert.equal(sent(), 1, 'a fist'); assert.equal(vib.length, 0, 'it buzzes for nothing'); from(0xBF, 105, 1); await show(5); assert.equal(sent(), 6, 'open'); assert.equal(vib.length, 1, 'no buzz for a shape'); from(0xBF, 106, 2); assert.equal(vib.length, 2, 'no buzz for a note'); await show(7, 8); assert.equal(sent(), 7, 'a pinch'); await show(5, 4); assert.equal(sent(), 6, 'it opens'); await show(7, 8); assert.equal(sent(), 6, 'a flicker as it opens counts as a second pinch'); await show(5, 20); await show(7, 8); assert.equal(sent(), 7, 'a second pinch');
from(0xBF, 107, 1); assert(!el.kept.hidden && /HOLDING/.test(el.kept.innerHTML), 'it does not say it holds'); from(0xBF, 107, 0); assert(el.kept.hidden, 'nor that it let go');
assert(writes.every(w => w.length <= 20), 'a packet over 20 bytes');
console.log('ok wand.html: tilt, roll, round trip, straight up, face down, thumb, finger shapes, buzz');
