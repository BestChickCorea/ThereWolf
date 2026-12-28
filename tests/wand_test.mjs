// SPDX-License-Identifier: MPL-2.0
// web/wand.html's own script with a stand-in phone and FM-1: what it writes, and that the round trip closes. No real Bluetooth.
import assert from 'node:assert/strict'; import { readFileSync } from 'node:fs'; import vm from 'node:vm';
const js = readFileSync(new URL('../web/wand.html', import.meta.url), 'utf8').match(/<script>([\s\S]*)<\/script>/)[1].replace('/*FINGERS*/', () => readFileSync(new URL('../web/fingers.js', import.meta.url), 'utf8')).replace('/*PAINT*/', () => readFileSync(new URL('../web/paint.js', import.meta.url), 'utf8')), vib = [];
const el = {}, on = {}, writes = []; let heard, now = 1000; const ticks = [];
const g2 = new Proxy({}, { get: (t, k) => t[k] ?? (() => {}), set: (t, k, v) => { t[k] = v; return true; } });
const mk = () => ({ width: 300, height: 300, ev: {}, addEventListener(t, f) { this.ev[t] = f; }, append() {}, getContext: () => g2, setAttribute() {}, classList: { add() {}, remove() {}, toggle() {} }, setPointerCapture() {}, getBoundingClientRect: () => ({ left: 0, top: 0, width: 100, height: 100 }), textContent: '' });
const chr = { addEventListener: (_, f) => { heard = f; }, startNotifications: async () => {}, writeValueWithoutResponse: async d => { writes.push([...d]); if (d.length === 17 && (d[14] === 0xE3)) { now += 12; const v = Uint8Array.of(0x80, 0x80, 0xEF, d[15], d[16]); heard({ target: { value: new DataView(v.buffer) } }); } } };
const dev = { name: 'FM-1 0001', addEventListener() {}, gatt: { connected: true, connect: async () => ({ getPrimaryService: async () => ({ getCharacteristic: async () => chr }) }), disconnect() {} } };
const ctx = { document: { getElementById: i => (el[i] ??= mk()), addEventListener() {}, hidden: false }, navigator: { vibrate: v => vib.push(v), bluetooth: { requestDevice: async () => dev } }, addEventListener: (t, f) => { on[t] = f; }, performance: { now: () => now }, setTimeout: () => 0, clearTimeout() {}, setInterval: f => { ticks.push(f); return ticks.length; }, clearInterval() {}, Math, localStorage: { getItem: () => null, setItem() {} }, JSON, Uint8Array, Map, Promise, console };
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
/* PAINT: the FM-1 opens it, sends its wave; a finger on the glass, then a fingertip in the air while REC is held, send points between a begin and an end */
const pts = from_ => { const o = new Map(); let b = 0, e = 0; for (const w of writes.slice(from_)) for (let i = 1; i + 3 < w.length + 1; i += 4) { if (w[i + 1] === 0xA0) o.set(w[i + 2], w[i + 3]); if (w[i + 1] === 0xB0 && w[i + 2] === 108) { if (w[i + 3]) b++; else e++; } } return { o, b, e }; };
const settle = async () => { for (let i = 0; i < 40; i++) await idle(); };
vm.runInContext("mode = 'wand'", ctx); from(0xBF, 109, 2); assert(!el.paintBox.hidden && el.pad.hidden, 'the drawing is not shown'); from(0xAF, 5, 100); assert.equal(vm.runInContext('paint.wave[5]', ctx), 100, "the FM-1's own wave");
let n1 = writes.length; const P = (t, x, y) => el.paint.ev[t]({ pointerId: 1, clientX: x, clientY: y, preventDefault() {} }); P('pointerdown', 6, 86); P('pointermove', 50, 16); P('pointermove', 94, 86); P('pointerup', 94, 86); await settle(); await pose(); await settle();
let q = pts(n1); assert.equal(q.o.size, 64, `all 64 points sent, not ${q.o.size}`); assert(q.b === 1 && q.e === 1 && q.o.get(0) < 4 && q.o.get(63) < 6 && Math.max(...q.o.values()) > 118 && Math.abs(q.o.get(16) - 64) < 8, `a hill: ${[...q.o]}`);
vm.runInContext("mode = 'hand'", ctx); from(0xBF, 110, 1); n1 = writes.length; for (let i = 0; i <= 12; i++) { now += 80; ctx.TIP = hand(1, false); ctx.TIP[8] = { x: 0.85 - 0.7 * i / 12, y: 0.35 + 0.3 * i / 12, z: 0 }; vm.runInContext('found({ multiHandLandmarks: [TIP] })', ctx); await settle(); } from(0xBF, 110, 0); await settle(); now += 200; await pose(); await settle();
q = pts(n1); assert(q.o.size > 50 && q.b === 1 && q.e === 1, `in the air: ${q.o.size} points, ${q.b} begun, ${q.e} ended`); const v = [...q.o].sort((a, b) => a[0] - b[0]).map(x => x[1]); assert(v[5] > v.at(-5) + 20, `drawn from high on the left to low on the right: ${v}`);
from(0xBF, 109, 0); assert(el.paintBox.hidden && el.paint.hidden, 'the drawing stays'); assert(writes.every(w => w.length <= 20), 'a packet over 20 bytes');
/* READ THE FM-1: off, it asks for nothing; on, it asks, and shows and says what comes, two letters at a time */
assert.equal(cc(111), 0, 'it asks for the words though it is off'); const spoken = []; ctx.SpeechSynthesisUtterance = class { constructor(t) { this.t = t; } }; ctx.speechSynthesis = { cancel() {}, speak(u) { spoken.push(u.t); } };
const words = t => { from(0xEE, 1, 1); for (let i = 0; i <= t.length; i += 2) from(0xEE, t.charCodeAt(i) || 0, t.charCodeAt(i + 1) || 0); };
el.read.onclick(); await pose(); await settle(); assert(cc(111) === 1 && !el.told.hidden, 'it does not ask'); words('BRIGHT 40%'); assert.equal(el.told.textContent, 'BRIGHT 40%'); words('SOUND'); assert.equal(el.told.textContent, 'SOUND'); assert.equal(spoken.length, 0, 'it speaks though only words were asked for');
el.read.onclick(); words('WOLF HARP'); assert.equal(spoken.at(-1), 'wolf harp'); el.all.onclick(); await pose(); await settle(); assert(writes.some(w => w.some((v, i) => v === 0xB0 && w[i + 1] === 111 && w[i + 2] === 2)), 'the whole screen is not asked for'); el.read.onclick(); assert(el.told.hidden, 'off');
console.log('ok wand.html: reads the FM-1, drawing on glass and in the air, tilt, roll, round trip, straight up, face down, thumb, finger shapes, buzz');
