// SPDX-License-Identifier: MPL-2.0
// The whole instrument tested over USB (the firmware's side: app/remote.inc): its buttons and knobs worked, a made-up phone and hand, and what
// comes of each read back. The FM-1 keeps a copy of everything set and puts it back.
import { frame } from './protocol.mjs';
const B = { FX: 0, SEL: 1, ENV: 2, LFO: 3, EDIT: 4, GLO: 5, HOME: 6, SAVE: 7, ARP: 8, SEQ: 9, PLAY: 10, REC: 11, DOWN: 12, UP: 13 }, E = { SELECT: 0, ALGORITHM: 1, PRESETS: 2, K1: 3 };
const PAGES = ['PLAY', 'SOUND', 'TWO SOUNDS', 'CHOIR', 'PAINT', 'GLIDE', 'REACH', 'FADE', 'FINGERS', 'VIBRATO', 'MOD MATRIX', 'WOBBLE', 'ECHO + SPACE', 'DRIVE + PUNCH', 'ARPEGGIO', 'ARP FEEL', 'ARP MIX', 'TURING', 'DRUMS', 'DRUM PATTERN', 'SHAKE', 'TIME', 'PHONE + SCREEN', 'MIDI OUT', 'STRUM', 'SONG', 'SONG CHORDS', 'TRACK'];
const OF31 = { HOME: [0, 1, 2, 3, 4, 27], EDIT: [5, 6, 24, 25, 26], ENV: [7, 8], LFO: [9, 10, 11], FX: [12, 13], ARP: [14, 15, 16, 17, 21], SEQ: [18, 19, 20, 21], GLO: [22, 23] };   // (the pages of each button, in turn; TIME is of two)
// from build 32 on: each button asks one thing, and a page is there when it can do something (last of its button's)
const OF32 = { HOME: [0, 6, 24, 8, 3], EDIT: [1, 2, 4], ENV: [7, 5], LFO: [9, 10, 11], FX: [12, 13], ARP: [14, 15, 16, 17], SEQ: [21, 18, 19, 20, 25, 26], GLO: [22, 23] }, there = (pg, m, v) => pg === 24 ? m !== 2 : pg === 8 ? m === 1 : pg === 3 ? v[P.BY] === 2 : pg === 17 ? v[P.APAT] === 7 : pg === 26 ? v[P.SONG] > 0 : true;
const [CTL, MODE] = [10, ['WAND', 'HAND', 'MINI']];
const CC_IN = [[1, 15], [5, 9], [7, 127], [12, 23], [14, 3], [15, 25], [20, 0], [21, 7], [22, 5], [23, 8], [24, 49], [25, 50], [26, 57], [27, 73], [28, 74], [29, 75], [30, 76], [31, 64], [70, 2], [72, 21], [73, 20], [74, 1], [75, 68], [76, 16], [78, 17], [85, 93], [86, 26], [87, 53], [88, 1], [89, 2], [91, 24], [94, 22]];      // (app/midi_in.inc: a controller, and what it turns)
const P = { VOICE: 0, BRIGHT: 1, VOWEL: 2, RANGE: 4, KEY: 5, OCT: 6, SCALE: 7, PULL: 8, BY: 13, VMODE: 14, VOLW: 18, VOLH: 19, FALL: 21, ECHO: 22, SPACE: 24, SHIM: 25, M0: 27, APAT: 49, ASPD: 50, AOCT: 52, ATMP: 53, ALEV: 57, PRINT: 62, COLOR: 63, PUNCH: 64, CCHD: 65, CSPR: 66, CHOLD: 67, SIZE: 68, WHISP: 69, BLEND: 70, FING: 71, PINCH: 72, DRON: 73, BUSY: 74, DLEV: 75, D0: 79, TCHG: 91, TLOOP: 92, WILD: 93, THROW: 94, SHWHAT: 95, KEPT: 96, MOUT: 97, MCH: 98, MOWN: 99, MSOLO: 100, PLACE: 101, SH0: 102, WTO: 107, WDEP: 108, WTIME: 109, V2: 110, V2TO: 111, V2LV: 112, V2BR: 113, STEADY: 114, MOTION: 115, HOLD: 116, STRUM: 118, SONG: 119, SNXT: 120, SORD: 121, CPL: 122, CRT: 123, CKD: 124, CLN: 125, TRACK: 126 };
const SRC = ['MAIN', 'ROLL', 'PHONE NEAR', 'THUMB ACROSS', 'THUMB UP', 'SHAKE', 'HAND OPEN', 'HAND SLIDE', 'KEYS HAND'], JOB = ['NOTHING', 'VOLUME', 'BRIGHT', 'VOWEL', 'VIBRATO', 'BEND', 'ECHO', 'SPACE', 'SHIMMER', 'ARP SPEED', 'ARP LENGTH', 'SIZE', 'WHISPER', 'BUSY', 'CHANGE', 'WILD', 'ENERGY'];
const VOICES = ['SINE', 'VALVE', 'STRINGS', 'SINGER', 'GLASS', 'REED', 'PAINTED', 'BELLS', 'PLUCK', 'ANALOG', 'WAVES', 'FM', 'ORGAN', 'SCANNED', 'SWARM', 'WIND'], SOUNDS_ = 31;
const lo14 = v => { v = Math.max(0, Math.min(16383, Math.round(v))); return [v & 127, v >> 7]; };

export class Tester {
  constructor(link) { this.l = link; this.ans = new Map(); this.n = 0; const was = link.heard.bind(link); this.was = was; link.heard = d => { if (d[0] >= 0xF8) { this.rt?.push([d[0], performance.now()]); return; } if (d[0] < 0xF0) { this.midi?.push(d); return; } if (d[4] >= 0x50 && d[4] <= 0x5F && d[1] === 0x7D && d[2] === 0x54) this.ans.set(d[4], d.slice(5, -1)); else was(d); }; }
  done() { delete this.l.heard; }
  async ask(cmd, ...b) {
    for (let k = 0; k < 4; k++) {
      this.ans.delete(cmd | 0x40); this.l.send(frame(cmd, ...b));
      for (let i = 0; i < 20; i++) { await this.l.wait(this.l.simulated ? 20 : 8); if (this.ans.has(cmd | 0x40)) return this.ans.get(cmd | 0x40); }
      if (cmd === 0x16) break;                         // (a turn is never sent twice)
    }
    throw new Error('no answer to ' + cmd.toString(16));
  }
  static strs(d, i) { const o = []; let s = ''; for (; i < d.length; i++) if (d[i]) s += String.fromCharCode(d[i]); else { o.push(s); s = ''; } return o; }
  async state() { const d = await this.ask(0x11), f = d[3]; return { page: d[0], mode: d[1], sound: d[2], playing: !!(f & 1), dirty: !!(f & 2), here: !!(f & 4), field: !!(f & 8), test: !!(f & 16), phone: !!(f & 32), keys: !!(f & 64), cpu: d[4], link: (d[5] | d[6] << 7) * 1.25, level: d[7] / 127, note: (d[8] | d[9] << 7) / 100, n: d[10], build: d[11], src: d[12], same: d[13] }; }
  async dump() { const d = await this.ask(0x12); return Array.from({ length: d.length / 2 }, (_, i) => (d[2 * i] | d[2 * i + 1] << 7) - 8192); }
  async set(i, v) { const d = await this.ask(0x13, i, ...lo14(v + 8192)); return (d[1] | d[2] << 7) - 8192; }
  async param(i) { const d = await this.ask(0x14, i), [name, value, why] = Tester.strs(d, 5); return { lo: (d[1] | d[2] << 7) - 8192, hi: (d[3] | d[4] << 7) - 8192, name, value, why }; }
  async press(...b) { await this.ask(0x15, ...lo14(b.reduce((a, k) => a | 1 << k, 0))); await this.l.wait(60); }
  async tap(b) { await this.press(b); await this.press(); }
  async turn(k, n) { await this.ask(0x16, k, 64 + n); await this.l.wait(60); }
  async keys(...k) { const m = k.reduce((a, x) => a | 1 << x, 0); await this.ask(0x17, ...lo14(m & 16383), ...lo14(m >> 14)); await this.l.wait(40); }
  pose(p) { this.at = { ...this.at, ...p }; const q = this.at, d = q.mode === 1 ? [q.cm * 100, q.open * 16383, (q.slide + 1) * 8191.5, 8192 + q.turn / 90 * 8191] : [(q.tilt + 90) / 180 * 16383, (q.roll + 180) / 360 * 16383, q.shake * 100, 8192]; this.l.send(frame(0x18, ...d.flatMap(lo14), ...lo14(q.tx * 16383), ...lo14(q.ty * 16383), (q.away ? 1 : 0) | (q.thumb ? 2 : 0) | (q.shape ?? 0) << 2)); }
  async hold(p, ms = 500) { this.at = { ...this.at, ...p }; for (let k = 0; k < ms; k += 40) { this.pose({}); await this.l.wait(40); } }
  async live() { const d = await this.ask(0x1B), f = i => (d[i] - 64) / 63; return { bright: f(0), vowel: f(1), echo: f(2), space: f(3), shimmer: f(4), vib: f(5), bend: f(6) * 12, keys: f(7), len: f(8) * 2, step: d[9] | d[10] << 7, arp: d[11], size: (d[12] - 64) / 63, whisper: (d[13] - 64) / 63, chord: d[14], fingers: d[15] & 7, held: !!(d[15] & 8), frozen: !!(d[15] & 16), drums: d[16] ? d[16] & 15 : -1, drumStep: d[17], busy: (d[18] - 64) / 63, change: (d[19] - 64) / 63, wild: (d[20] - 64) / 63, thrown: d[21], place: d[22], plucked: d[23], strings: d[24], lowest: d[25], part: d[26], energy: d[27], layers: d[28], round: d[29] }; }
  async moves() { const d = await this.ask(0x1A); return d.map(v => (v - 64) / 63); }
  async boxes() { const d = await this.ask(0x19); const page = d[0]; let i = 1, s = ''; for (; d[i]; i++) s += String.fromCharCode(d[i]); i++; const out = []; for (let k = 0; k < 4; k++) { const p = d[i++], t = []; for (let j = 0; j < 3; j++) { let u = ''; for (; d[i]; i++) u += String.fromCharCode(d[i]); i++; t.push(u); } out.push({ p, name: t[0], value: t[1], why: t[2] }); } return { page, name: s, boxes: out }; }
  async mode(m) { for (let k = 0; k < 3 && (await this.state()).mode !== m; k++) await this.tap(B.SEL); if ((await this.state()).mode !== m) throw new Error('SEL did not reach ' + MODE[m]); this.at = { mode: m, tilt: 0, roll: 0, shake: 0, tx: 0.5, ty: 0.5, thumb: 0, away: 0, cm: 46, open: 1, slide: 0, turn: 0, shape: 0 }; }
}

export async function checkEverything(link, say = () => {}) {
  const t = new Tester(link), bad = [], info = []; let n = 0;
  const ok = (c, what) => { n++; if (!c) bad.push(what); return c; }, part = async (name, f) => { const b = bad.length, k = n; try { await f(); } catch (e) { bad.push(`${name}: stopped: ${e.message}`); } info.push(`${bad.length === b ? 'ok  ' : 'BAD '} ${name}: ${n - k} checks${bad.length > b ? `, ${bad.length - b} wrong` : ''}`); say(info.at(-1)); };
  let before = null, st0 = null; const to4 = async () => { for (let k = 0; k < 8 && (await t.state()).page !== 4; k++) await t.tap(st0.build >= 32 ? B.EDIT : B.HOME); };
  try {
    st0 = await t.state(); before = await t.dump();
    const on = await t.ask(0x10, 1); if (!on[0]) throw new Error('it would not start a test');
    const SOUNDS = st0.build >= 30 ? SOUNDS_ : st0.build >= 26 ? 22 : 21, NEW = st0.build >= 32, PAGES_ = NEW ? 27 : st0.build >= 30 ? PAGES.length : 24, OF = NEW ? OF32 : OF31, NAME = i => NEW && i === 21 ? 'TRACK + TIME' : PAGES[i], JOBS = st0.build >= 30 ? JOB.length : 16;      /* (FACE CHOIR came with 0.9.0's 26, STRUM, HARP RUN and the eight tracks with 0.10.0's 30) */
    info.push(`ThereWolf ${link.version}, build ${st0.build}. ${MODE[st0.mode]}, ${st0.phone ? `phone linked, every ${st0.link} ms` : 'no phone linked'}, engine ${st0.cpu}% as it was.`);
    if (!st0.playing) await t.tap(B.PLAY);
    await t.set(P.APAT, 0);
    await part('Buttons and pages', async () => {
      await t.set(P.HOLD, 1); await t.set(P.APAT, 0); await t.set(P.DRON, 0);
      if (NEW) { for (const [i, v] of [[P.BY, 0], [P.SONG, 0], [P.TRACK, 0]]) await t.set(i, v); await link.wait(200); await t.set(P.APAT, 0); await t.set(P.DRON, 0); await t.set(P.OCT, 2); }      /* (a track or a genre left gives back the drums and the arpeggio there were before it) */
      const v0 = await t.dump(), mm = (await t.state()).mode;
      for (const [name, all] of Object.entries(OF)) { const ps = all.filter(x => x < PAGES_ && (!NEW || there(x, mm, v0))), b = B[name]; await t.tap(b); for (let k = 0; k < 7 && (await t.state()).page !== ps[0]; k++) await t.tap(b); for (let k = 0; k < ps.length + 1; k++) { const s = await t.state(), w = ps[k % ps.length]; ok(s.page === w, `${name} press ${k + 1}: page ${NAME(s.page)}, not ${NAME(w)}`); await t.tap(b); } }
      { const p0 = (await t.dump())[P.PRINT], g = (await t.state()).page; await t.press(B.GLO); await link.wait(700); await t.press(); ok((await t.dump())[P.PRINT] === p0 && (await t.state()).page === g, 'holding GLO for a look in large print changes the page or the setting'); }
      const o = (await t.dump())[P.OCT]; await t.tap(B.UP); await t.tap(B.DOWN); ok((await t.dump())[P.OCT] === o, 'OCT+ then OCT- does not come back');
      await t.tap(B.PLAY); ok(!(await t.state()).playing, 'PLAY does not stop'); await t.tap(B.PLAY); ok((await t.state()).playing, 'PLAY does not start');
      ok((await t.dump())[P.APAT] === 0 && (await t.dump())[P.DRON] === 0, 'a tap on ARP or SEQ starts something');
      for (const [b, p, name] of [[B.ARP, P.APAT, 'ARP'], [B.SEQ, P.DRON, 'SEQ']]) for (const want of [true, false]) {
        const g = (await t.state()).page; await t.press(b); await link.wait(700); ok((await t.dump())[p] > 0 === want, `holding ${name} does not ${want ? 'start' : 'stop'} it`); await t.press();
        ok((await t.dump())[p] > 0 === want && (await t.state()).page === g, `letting go of ${name} does something too`); await t.tap(b); ok((await t.dump())[p] > 0 === want, `a tap on ${name} ${want ? 'stops' : 'starts'} it`);
      }
      await t.set(P.HOLD, 2); await t.press(B.ARP); await link.wait(700); await t.press(); ok((await t.dump())[P.APAT] === 0, 'HOLDING, LONG: 0.7 s counts already'); await t.press(B.ARP); await link.wait(1300); await t.press(); ok((await t.dump())[P.APAT] > 0, 'HOLDING, LONG: 1.3 s does not count'); await t.set(P.APAT, 0); await t.set(P.HOLD, 1);
      const m0 = (await t.state()).mode; for (let k = 1; k <= 3; k++) { await t.tap(B.SEL); ok((await t.state()).mode === (m0 + k) % 3, 'SEL does not reach ' + MODE[(m0 + k) % 3]); }
      await t.tap(B.SAVE); ok((await t.state()).test, 'SAVE ended the test');
    });
    for (const m of [0, 1, 2]) await part(`Every knob on every page, ${MODE[m]}`, async () => {
      await t.mode(m); await t.set(P.BY, 0);
      for (let pg = 0; pg < PAGES_; pg++) {
        if (pg === 14) await t.set(P.APAT, 1); if (pg === 18) await t.set(P.DRON, 1); if (pg === 20) await t.set(P.WILD, 60); if (pg === 25) await t.set(P.SONG, 5);
        if (NEW) { await t.set(P.BY, pg === 3 ? 2 : 0); if (pg === 17) await t.set(P.APAT, 7); if (pg === 18) await t.set(P.APAT, 1); if (!there(pg, m, await t.dump())) { const b = B[Object.keys(OF).find(k => OF[k].includes(pg))]; let seen = 0; for (let k = 0; k < 7; k++) { await t.tap(b); seen += (await t.state()).page === pg; } ok(!seen, `${MODE[m]} ${NAME(pg)}: there, with nothing to do`); continue; } }
        const btn = B[Object.keys(OF).find(k => OF[k].includes(pg))];
        for (let k = 0; k < 8 && (await t.state()).page !== pg; k++) await t.tap(btn);
        const s = await t.boxes(); if (!ok(s.page === pg, `${NAME(pg)} can't be reached`)) continue;
        for (let k = 0; k < 4; k++) {
          const b = s.boxes[k]; if (b.p === 127 && !b.name.startsWith("HAND")) continue;
          const q = await t.param(b.p), a = await t.dump(); await t.turn(E.K1 + k, a[b.p] >= q.hi ? -1 : 1);
          const z = await t.dump(), ch = z.flatMap((v, i) => (v !== a[i] ? [i] : [])).filter(i => i !== b.p && !(b.p === P.KEPT && i === P.WILD) && !(b.p === P.PLACE && i === P.VOWEL) /* (with PAINTED on, MORPH goes to the tone you choose) */ && !(b.p === P.BY && (i === P.M0 || i === P.M0 + 1)) && !(b.p >= P.M0 && b.p < P.M0 + 18 && i === b.p + 1) && !([P.SONG, P.CPL, P.TRACK].includes(b.p) && i >= P.CRT && i <= P.CLN) /* (they show the chord chosen) */ && !([P.CRT, P.CKD, P.CLN].includes(b.p) && i === P.SONG) /* (a ready song becomes yours) */ && !(b.p === P.KEY && i === P.CRT));
          ok(z[b.p] !== a[b.p], `${MODE[m]} ${NAME(pg)}: KNOB ${k + 1} doesn't turn ${b.name}`); ok(!ch.length, `${MODE[m]} ${NAME(pg)}: KNOB ${k + 1} (${b.name}) also changes ${ch.join(', ')}`);
          await t.set(b.p, a[b.p]); if (b.p === P.BY) { await t.set(P.M0, a[P.M0]); await t.set(P.M0 + 1, a[P.M0 + 1]); } if (b.p >= P.M0 && b.p < P.M0 + 18) await t.set(b.p + 1, a[b.p + 1]);
        }
      }
      await t.set(P.APAT, 0); await t.set(P.DRON, 0); await t.set(P.WILD, 0); if (st0.build >= 30) { await t.set(P.SONG, 0); await t.set(P.STRUM, 0); await t.set(P.TRACK, 0); }
    });
    for (const m of [0, 1]) await part(`${MODE[m]} moves the notes`, async () => {
      await t.mode(m); for (const [i, v] of [[P.BY, 0], [P.APAT, 0], [P.SCALE, 0], [P.VOLW, 0], [P.VOLH, 0]]) await t.set(i, v); for (let s = 0; s < 9; s++) await t.set(P.M0 + 2 * s + 1, 0);
      const at = m ? [20, 45, 74] : [-40, 0, 55], got = []; for (const v of at) { await t.hold(m ? { cm: v } : { tilt: v }, 700); const s = await t.state(); got.push(s.note); ok(s.here && s.level > 0.9, `${MODE[m]} at ${v}: no sound`); }
      const up = got[1] - got[0], up2 = got[2] - got[1]; ok(Math.abs(up) > 1 && Math.sign(up) === Math.sign(up2), `${MODE[m]}: the notes don't follow: ${got.join(', ')}`); info.push(`      ${at.join(', ')} ${m ? 'cm' : 'degrees'} gave notes ${got.map(x => x.toFixed(1)).join(', ')}`);
      await t.hold({ away: 1 }, 1000); ok((await t.state()).level < 0.05, `${MODE[m]}: it sounds on with the hand gone`); await t.hold({ away: 0 }, 300);
    });
    for (const m of [0, 1]) await part(`${MODE[m]} movements to every job`, async () => {
      await t.mode(m); await t.set(P.BY, 0); await t.set(P.VOICE, 3); await t.set(P.APAT, 7); await t.set(P.DRON, 1); await t.set(P.DLEV, 30); for (const [i, v] of [[P.BUSY, 40], [P.TCHG, 40], [P.WILD, 40], [P.BRIGHT, 40], [P.VOWEL, 40], [P.ECHO, 40], [P.SPACE, 40], [P.SHIM, 40], [P.SIZE, 40], [P.WHISP, 40], [P.VMODE, 0], [P.VOLW, 0], [P.VOLH, 0]]) await t.set(i, v);
      for (let s = 0; s < 9; s++) await t.set(P.M0 + 2 * s + 1, 0);
      const W = m ? { 0: [{ cm: 18 }, { cm: 75 }], 1: [{ turn: -80 }, { turn: 80 }], 6: [{ open: 0 }, { open: 1 }], 7: [{ slide: -0.8 }, { slide: 0.8 }] } : { 0: [{ tilt: -45 }, { tilt: 60 }], 1: [{ roll: -90 }, { roll: 90 }], 3: [{ thumb: 1, tx: 0 }, { thumb: 1, tx: 1 }], 4: [{ thumb: 1, ty: 0 }, { thumb: 1, ty: 1 }], 5: [{ shake: 0 }, { shake: 20 }] };
      const KEY = [0, 'level', 'bright', 'vowel', 'vib', 'bend', 'echo', 'space', 'shimmer', 'step', 'len', 'size', 'whisper', 'busy', 'change', 'wild'];
      for (const [s, [lo, hi]] of Object.entries(W)) for (let j = 1; j < 16; j++) {
        await t.set(P.M0 + 2 * s, j); await t.set(P.M0 + 2 * s + 1, 60);
        const r = []; for (const q of [lo, hi]) { await t.hold(q, s === '5' ? 1300 : 420); r.push(j === 1 ? (await t.state()).level : (await t.live())[KEY[j]]); }
        const d = r[1] - r[0], want = j === 9 ? d < -5 : j === 4 && (s === '1' || s === '7') ? Math.abs(r[0] - r[1]) < 0.05 && r[0] > 0.2 : d > 0.1; ok(want, `${MODE[m]}: ${SRC[s]} to ${JOB[j]} went from ${r[0].toFixed(2)} to ${r[1].toFixed(2)}`);
        await t.set(P.M0 + 2 * s, 0); await t.set(P.M0 + 2 * s + 1, 0); if (j === 10) await t.hold({ tilt: 0, roll: 0, shake: 0, thumb: 0, cm: 46, open: 1, slide: 0, turn: 0 }, 300);
      }
    });
    await t.set(P.DRON, 0);
    await part('Left and right alike', async () => {
      for (const m of [0, 1]) { await t.mode(m); await t.set(P.APAT, 0); await t.set(P.SPACE, 35); for (let s = 0; s < 9; s++) await t.set(P.M0 + 2 * s + 1, 0); await t.set(P.M0 + 2, 7); await t.set(P.M0 + 3, 40); const k = m ? 'turn' : 'roll', g = []; for (const v of m ? [-60, 0, 60] : [-90, 0, 90]) { await t.hold({ [k]: v }, 500); g.push((await t.live()).space); } ok(g[0] < 0.04 && Math.abs(g[1] - 0.35) < 0.04 && Math.abs(g[2] - 0.75) < 0.04, `${MODE[m]} roll to SPACE: ${g.map(x => x.toFixed(2)).join(', ')}`); }
    });
    await part('A steady hand', async () => {
      await t.mode(0); for (const [i, v] of [[P.APAT, 0], [P.BY, 0], [P.SCALE, 0]]) await t.set(i, v); const spread = async () => { await t.hold({ tilt: 8 }, 900); let lo = 999, hi = 0; for (let k = 0; k < 16; k++) { await t.hold({ tilt: 8 + (k & 1 ? 2 : -2) }, 80); const n = (await t.state()).note; lo = Math.min(lo, n); hi = Math.max(hi, n); } return hi - lo; };
      await t.set(P.STEADY, 0); const a = await spread(); await t.set(P.STEADY, 60); const b = await spread(); ok(a > 0.4 && b < 0.1, `a trembling hand strays ${a.toFixed(2)} keys, and ${b.toFixed(2)} with STEADY HAND`);
      const ends = async () => { const g = []; for (const v of [-60, 80]) { await t.hold({ tilt: v }, 1200); g.push((await t.state()).note); } return g; }, w = await ends(); await t.set(P.STEADY, 0); const g = await ends(); ok(g[1] - g[0] > 11 && Math.abs(w[0] - g[0]) < 0.2 && Math.abs(w[1] - g[1]) < 0.2, `STEADY HAND keeps it from its ends: ${w.map(x => x.toFixed(1))}, not ${g.map(x => x.toFixed(1))}`);
    });
    await part('The keys play the notes', async () => {
      await t.mode(0); await t.set(P.BY, 1); await t.set(P.M0 + 16, 1); await t.set(P.M0 + 17, 60); await link.wait(200);
      let s = await t.state(); ok(s.keys, 'NOTES BY does not take'); ok(!s.field, 'KEYS HAND silences eleven keys while the keys play the notes');
      await t.set(P.M0 + 17, 0); await t.set(P.APAT, 1); await t.set(P.ATMP, 180); await t.keys(7); await link.wait(500); s = await t.state(); const a = await t.live(); ok(s.level > 0.9 && a.arp > 0, 'the arpeggio does not play from a key'); const n0 = s.note; await t.tap(B.UP); await t.keys(7); await link.wait(200); ok(Math.abs((await t.state()).note - n0 - 12) < 0.1, 'OCT+ does not move the keys'); await t.tap(B.DOWN); await t.keys(); await link.wait(300); ok((await t.state()).level < 0.05, 'the arpeggio goes on with the key let go');
      await t.mode(2); s = await t.state(); ok(!s.keys && s.field, 'SLIDE does not listen'); await t.set(P.APAT, 0); await link.wait(2600); ok((await t.state()).level < 0.05, 'SLIDE sounds with no hand on the keys');
      await t.set(P.BY, 0); await link.wait(200); ok((await t.state()).field, 'MINI is not played by height');
    });
    for (const m of [0, 1]) await part(`${MODE[m]} sings a chord (CHOIR), in every voice`, async () => {
      await t.mode(m); for (const [i, v] of [[P.APAT, 0], [P.SCALE, 2], [P.KEY, 0], [P.VOLW, 0], [P.VOLH, 0], [P.CCHD, 1], [P.CHOLD, 1]]) await t.set(i, v); for (let s = 0; s < 9; s++) await t.set(P.M0 + 2 * s + 1, 0);
      await t.set(P.BY, 2); await t.hold({ away: 1 }, 1200); await t.keys(7); await link.wait(120); await t.keys(); let q = await t.live(); ok(q.chord === 4, `one key makes ${q.chord} notes, not 4`); ok((await t.state()).level < 0.05, 'the chord sounds with no hand');
      for (let v = 0; v < VOICES.length; v++) { await t.set(P.VOICE, v); await t.hold({ away: 0 }, 500); ok((await t.state()).level > 0.9, `${VOICES[v]}: the hand does not bring the chord in`); }
      await t.hold({ away: 1 }, 1200); ok((await t.state()).level < 0.05, 'the chord sounds on with the hand gone'); await t.keys(0, 4, 9); await link.wait(120); await t.keys(); q = await t.live(); ok(q.chord === 3, `three keys make ${q.chord} notes, not 3`);
      await t.set(P.BY, 0); await t.hold({ away: 0 }, 200);
    });
    await part('Fingers, pinch and freeze', async () => {
      await t.mode(1); for (const [i, v] of [[P.APAT, 0], [P.SCALE, 2], [P.KEY, 0], [P.VOICE, 2], [P.VOLH, 0], [P.CCHD, 2], [P.CHOLD, 1], [P.BY, 2], [P.FING, 1], [P.PINCH, 1]]) await t.set(i, v); for (let s = 0; s < 9; s++) await t.set(P.M0 + 2 * s + 1, 0);
      await t.keys(7); await link.wait(120); await t.keys(); for (const [sh, k] of [[1, 0], [2, 1], [3, 2], [4, 3], [5, 4], [6, 4]]) { await t.hold({ shape: sh }, 500); const q = await t.live(), s = await t.state(); ok(q.fingers === k && (k ? s.level > 0.9 : s.level < 0.05), `shape ${sh}: ${q.fingers} fingers, level ${s.level.toFixed(2)}`); }
      await t.hold({ shape: 3 }, 600); await t.hold({ shape: 7 }, 300); ok((await t.live()).held, 'a pinch does not hold'); await t.hold({ away: 1, shape: 0 }, 900); let s = await t.state(), q = await t.live(); ok(q.held && s.level > 0.9 && q.fingers === 2, 'it does not go on with the hand gone');
      await t.hold({ away: 0, shape: 6 }, 300); await t.hold({ shape: 7 }, 300); ok(!(await t.live()).held, 'the second pinch does not let go');
      await t.set(P.PINCH, 2); await t.hold({ shape: 6 }, 300); await t.hold({ shape: 7 }, 300); ok((await t.live()).frozen, 'a pinch does not freeze'); await t.hold({ shape: 6 }, 800); await t.hold({ shape: 7 }, 300); ok(!(await t.live()).frozen, 'the second pinch does not melt it');
      await t.set(P.BY, 0); await t.set(P.FING, 0); await t.set(P.PINCH, 0); await t.hold({ shape: 0 }, 200);
    });
    await part('Drums, and fingers that let them in', async () => {
      await t.mode(1); for (const [i, v] of [[P.APAT, 0], [P.BY, 0], [P.ATMP, 120], [P.BUSY, 50], [P.DLEV, 70], [P.FING, 2], [P.DRON, 1]]) await t.set(i, v); await t.hold({ shape: 6 }, 200);
      const a = await t.live(), t0 = performance.now(); await t.hold({}, 2000); const b = await t.live(), el = (performance.now() - t0) / 1000, went = (b.drumStep - a.drumStep + 128) % 128; if (!link.simulated) ok(Math.abs(went - el * 8) <= 1.5, `${went} steps in ${el.toFixed(2)} s, not ${(el * 8).toFixed(1)}`); ok(went > 0, 'the drums stand still');
      for (const [sh, m] of [[1, 0], [2, 1], [3, 3], [4, 7], [6, 15]]) { await t.hold({ shape: sh }, 400); const q = await t.live(); ok(q.drums === m, `shape ${sh} lets in drums ${q.drums}, not ${m}`); }
      await t.tap(B.PLAY); await link.wait(100); ok((await t.live()).drums === -1, 'PLAY does not stop the drums'); if (st0.build >= 35) { await t.hold({}, 400); const z = await t.state(); ok(z.playing && z.level > 0.5, 'PLAY stops the hand along with the drums'); } await t.tap(B.PLAY); await t.set(P.DRON, 0); await t.set(P.FING, 0); await link.wait(100); ok((await t.live()).drums === -1, 'the drums go on');
    });
    await part('Shake, wave and keep', async () => {
      await t.mode(0); for (const [i, v] of [[P.APAT, 0], [P.BY, 0], [P.DRON, 1], [P.DLEV, 50], [P.WILD, 0], [P.THROW, 7], [P.SHWHAT, 0], [P.KEPT, 0]]) await t.set(i, v); for (let s = 0; s < 9; s++) await t.set(P.M0 + 2 * s + 1, 0);
      await t.hold({ shake: 0 }, 1200); await t.hold({ shake: 14 }, 160); await t.hold({ shake: 0 }, 400); let q = await t.live(); ok(q.thrown === 8 && Math.abs(q.wild - 0.5) < 0.03, `shaking the phone: throw ${q.thrown}, wild ${q.wild.toFixed(2)}`); await t.hold({ shake: 5 }, 700); ok((await t.live()).thrown === 8, 'moving the phone gently counts as a shake');
      if (st0.build >= 31) { await t.set(P.SHWHAT, 3); await t.hold({ shake: 0 }, 1200); await t.hold({ shake: 20 }, 160); await t.hold({ shake: 0 }, 1200); ok((await t.live()).thrown === 8, 'SHAKES is NOTHING, and a shake still throws'); await t.set(P.SHWHAT, 0); await t.set(P.APAT, 0); await t.set(P.STRUM, 3); await t.mode(1); for (const x of [-0.35, 0.35, -0.35, 0.35, 0]) await t.hold({ slide: x }, 160); ok((await t.live()).thrown === 8, 'strumming in the air throws the dice'); await t.set(P.STRUM, 0); await t.hold({ slide: 0 }, 1300); }
      await t.mode(1); await t.hold({ slide: 0 }, 900); for (const x of [-0.35, 0.35, -0.35, 0.35, 0]) await t.hold({ slide: x }, 160); await link.wait(100); q = await t.live(); ok(q.thrown === 9, `waving the hand: throw ${q.thrown}, not 9`); await t.hold({ slide: 0 }, 1300);
      await t.press(B.SEQ); await t.press(B.SEQ, B.REC); await t.press(B.SEQ); await t.press(); await link.wait(100); q = await t.live(); ok(q.thrown === 10 && q.drums >= 0, `SEQ held and REC: throw ${q.thrown}`);
      await t.set(P.DRON, 0); await t.set(P.WILD, 0);
    });
    await part('Paint and wobble', async () => {
      const draw = async (...b) => { const d = await t.ask(0x1E, ...b); return { place: d[0], kind: d[1], start: (d[2] - 64) / 63, middle: (d[3] - 64) / 63, wobble: (d[4] - 64) / 63, on: !!d[5] }; }, to = async (b, page) => { for (let k = 0; k < 8 && (await t.state()).page !== page; k++) await t.tap(b); };
      await t.mode(0); for (const [i, v] of [[P.APAT, 0], [P.BY, 0], [P.DRON, 0], [P.VOICE, 0], [P.PLACE, 0], [P.SH0, 1], [P.VOWEL, 0], [P.WTO, 0], [P.M0 + 2, 0]]) await t.set(i, v); await t.hold({ away: 1 }, 900);
      await to(NEW ? B.EDIT : B.HOME, 4); let q = await draw(); ok(q.place === 1 && q.kind === 1, `PAINT opens on place ${q.place}, shape ${q.kind}`);
      await draw(127, 1); for (let i = 0; i < 64; i += 8) await draw(...Array.from({ length: 8 }, (_, k) => [i + k, Math.round(4 + (i + k) * 1.9)]).flat()); await link.wait(300); q = await draw(); const s = await t.state(); ok(q.kind === 0 && q.start < -0.8 && Math.abs(q.middle) < 0.12, `a drawn ramp: shape ${q.kind}, ${q.start.toFixed(2)} to ${q.middle.toFixed(2)}`); ok((await t.dump())[P.VOICE] === 6, 'drawing does not choose PAINTED'); ok(s.level > 0.9 && q.on, 'a drawing is not heard with no hand'); await draw(127, 0); await link.wait(1900); ok((await t.state()).level < 0.1, 'it sounds on after the drawing');
      const c = []; await t.hold({ away: 0, tilt: 10 }, 300); for (const v of [0, 50, 100]) { await t.set(P.VOWEL, v); await t.hold({}, 400); const z = await t.state(); ok(z.level > 0.9, 'PAINTED is silent'); c.push(z.cpu); } info.push(`      engine with PAINTED: ${c.join(', ')}%`);
      await to(B.LFO, 11); for (const [i, v] of [[P.SH0 + 4, 3], [P.WTO, 2], [P.WDEP, 100], [P.WTIME, 3], [P.ATMP, 60]]) await t.set(i, v); let lo = 9, hi = -9, bl = 9, bh = -9; for (let k = 0; k < 30; k++) { await t.hold({}, 90); const w = (await draw()).wobble, b = (await t.live()).bright; lo = Math.min(lo, w); hi = Math.max(hi, w); bl = Math.min(bl, b); bh = Math.max(bh, b); } ok(lo < -0.9 && hi > 0.9 && bh - bl > 0.8, `the wobble goes ${lo.toFixed(2)} to ${hi.toFixed(2)}, and BRIGHT ${bl.toFixed(2)} to ${bh.toFixed(2)}`);
      await t.set(P.WTO, 0); await t.set(P.VOWEL, 0);
      if (st0.build >= 24) {                                   /* SCAN: four ramps at once, up, down, up, down, each in its own place */
        await to(NEW ? B.EDIT : B.HOME, 4); for (let k = 1; k < 5; k++) { await draw(126, k); for (let i = 0; i < 64; i += 8) await draw(...Array.from({ length: 8 }, (_, j) => [i + j, Math.round(k % 2 ? 1 + (i + j) * 2 : 127 - (i + j) * 2)]).flat()); } await draw(126, 0); await link.wait(300);
        for (let k = 0; k < 4; k++) { await t.set(P.PLACE, k); await link.wait(60); const z = await draw(); ok(z.place === k + 1 && z.kind === 0 && (k % 2 ? z.start > 0.8 : z.start < -0.8), `SCAN's tone ${k + 1}: place ${z.place}, shape ${z.kind}, starts at ${z.start.toFixed(2)}`); }
      }
    });
    if (st0.build >= 28) await part('A live face', async () => {     /* the tones follow, twenty changes a second; off, they are as before; MORPH stays put */
      await t.mode(0); await to4(); await t.set(P.PLACE, 1); await link.wait(60); await t.set(P.VOWEL, 40); const d = async (...b) => { const q = await t.ask(0x1E, ...b); return { kind: q[1], start: (q[2] - 64) / 63, on: !!q[5] }; };
      const was = await d(); await d(125, 1); let m = 0; for (let k = 0; k < 30; k++) { await d(126, 1 + k % 4, ...Array.from({ length: 6 }, (_, i) => [i, k % 8 < 4 ? 127 : 1]).flat()); await t.hold({}, 40); if (k % 6 === 5) m = Math.max(m, (await t.state()).cpu); }
      await d(126, 2, 0, 127); await link.wait(80); const z = await d(); ok(z.kind === 0 && z.start > 0.9 && z.on, `live: shape ${z.kind}, starts at ${z.start.toFixed(2)}`); ok((await t.dump())[P.VOWEL] === 40, 'a live face moves MORPH');
      await d(125, 0); await link.wait(120); const q = await d(); ok(q.kind === was.kind && Math.abs(q.start - was.start) < 0.04 && !q.on, `after it: shape ${q.kind}, not ${was.kind}; ${q.start.toFixed(2)}, not ${was.start.toFixed(2)}`); info.push(`      engine with a live face: ${m}%`); await t.set(P.PLACE, 0); await t.set(P.VOWEL, 0);
    });
    if (st0.build >= 29) await part('The page of controls', async () => {     /* what web/controls.js asks: the choices by name, and no change while it is tested */
      const names = (await t.ask(0x1F, 7)).slice(2).filter(x => !x).length, jobs = (await t.ask(0x1F, 6, P.M0)).slice(3).filter(x => !x).length, was = (await t.dump())[P.ECHO], r = await t.ask(0x1F, 0, P.ECHO, ...lo14(8192 + (was > 50 ? 10 : 90)));
      ok(names === SOUNDS, `${names} sounds by name`); ok(jobs === JOBS, `${jobs} jobs by name`); ok(!r[1] && (await t.dump())[P.ECHO] === was, 'a page changed it during the test');
    });
    if (st0.build >= 30) await part('Strum and songs', async () => {
      const str = async (a, z) => { await t.ask(0x1E, 123, 0, ...Array.from({ length: z - a }, (_, i) => [124, a + i]).flat()); await t.hold({}, 240); return t.live(); }, was = await t.dump();
      await t.mode(0); for (const [i, v] of [[P.APAT, 0], [P.BY, 0], [P.DRON, 0], [P.KEY, 0], [P.OCT, 3], [P.VOICE, 8], [P.STRUM, 4], [P.SONG, 5], [P.SNXT, 1], [P.SORD, 0]]) await t.set(i, v);
      for (let s = 0; s < 9; s++) await t.set(P.M0 + 2 * s + 1, 0);
      await t.hold({ away: 0, tilt: 10 }, 300); let q = await t.live(); ok(q.strings === 10 && q.place === 1 && q.lowest % 12 === 0, `ten strings and FOUR CHORDS: ${q.strings} strings, chord ${q.place}, the lowest ${q.lowest}`);
      const n0 = q.plucked, roots = []; for (let k = 0; k < 5; k++) { q = await str(0, 10); roots.push(q.lowest % 12); } ok(roots.join() === '0,7,9,5,0', `a strum a chord: its roots were ${roots}`); ok((q.plucked - n0 & 127) === 50, `${q.plucked - n0 & 127} of 50 strings were heard`);
      await t.ask(0x1E, 123, 3); await t.hold({}, 100); ok((await t.live()).place === 3, 'the phone does not choose a chord'); await t.keys(2); await t.hold({}, 100); await t.keys(); ok((await t.live()).place === 2, 'the second white key does not choose the second chord');
      let m = 0; const names = []; for (let s = 1; s < 22; s++) { await t.set(P.SONG, s); await t.hold({}, 60); q = await str(0, 5); names.push(q.lowest); m = Math.max(m, (await t.state()).cpu); ok(q.strings === 10 && q.lowest > 20 && q.lowest < 80, `song ${s}: its lowest string is ${q.lowest}`); }
      await t.set(P.SONG, 6); await t.set(P.CPL, 2); await t.set(P.CKD, 9); let d = await t.dump(); ok(d[P.SONG] >= 1 && d[P.SONG] <= 4 && d[P.CKD] === 9 || d[P.SONG] === 6, `changing a ready song: it is song ${d[P.SONG]}`);      /* (6: all four of yours are full, and stay as they are) */
      await t.set(P.SONG, 5); await t.set(P.ATMP, 240); await t.set(P.SNXT, 2); await t.hold({}, 2600); const p = []; for (let k = 0; k < 24; k++) { await t.hold({}, 80); p.push((await t.live()).place); } ok(new Set(p).size >= 3, `by the beat it went through ${[...new Set(p)]}`);
      await t.set(P.STRUM, 0); await t.set(P.SNXT, 0); await t.set(P.BY, 2); await t.hold({}, 300); ok((await t.live()).chord >= 3, `the choir has ${(await t.live()).chord} notes of the song`); await t.set(P.BY, 0); await t.set(P.APAT, 1); await t.hold({}, 700); ok([0, 4, 7].includes((await t.live()).arp % 12), 'the arpeggio is not in the song\'s chord'); await t.set(P.APAT, 0);
      info.push(`      engine with every song strummed: ${m}% at the most`); await t.set(P.SONG, 0); for (const i of [P.KEY, P.OCT, P.ATMP]) await t.set(i, was[i]);
    });
    if (st0.build >= 30) await part('Tracks', async () => {        /* each begins at its opening, goes on with nobody there, follows the hand's energy and a throw */
      const N = ['MOONLIT LAKE', 'PACK HUNT', 'NIGHT TRAIN', 'GLASS RAIN', 'DEEP DEN', 'FACE DANCE', 'SNOWED IN', 'HOWL AT DAWN'], was = await t.dump(), c = []; await t.set(P.STRUM, 0); await t.set(P.SONG, 0);
      for (let s = 0; s < 9; s++) await t.set(P.M0 + 2 * s + 1, 0); for (const [i, v] of [[P.BY, 0], [P.VOICE, 0], [P.APAT, 1], [P.DRON, 1], [P.ATMP, 240], [P.FING, 0], [P.WILD, 0], [P.SNXT, 2], [P.SORD, 0]]) await t.set(i, v);
      await t.mode(0); await t.hold({ away: 1, roll: 0 }, 700);
      for (let k = 1; k < 9; k++) {
        await t.set(P.TRACK, k); await t.set(P.M0 + 2, 0); await t.set(P.M0 + 3, 0); await t.hold({}, 400); let q = await t.live(); ok(q.part === 1 && q.layers & 1, `${N[k - 1]}: part ${q.part}, layers ${q.layers} at its beginning`);
        await t.set(P.M0 + 2, 16); await t.set(P.M0 + 3, 100); await t.hold({ away: 0, roll: 90 }, 1500); q = await t.live(); let m = 0; ok(q.energy > 90 && (q.layers & 11) === 11, `${N[k - 1]}: all energy gives ${q.energy}, layers ${q.layers}`);
        for (let j = 0; j < 5; j++) { await t.hold({}, 200); m = Math.max(m, (await t.state()).cpu); } c.push(m); ok(m < 90, `${N[k - 1]} takes ${m}%`);
        await t.hold({ roll: -90 }, 1500); q = await t.live(); ok(q.energy < 10 && !(q.layers & 8), `${N[k - 1]}: no energy leaves ${q.energy}, layers ${q.layers}`); await t.hold({ away: 1, roll: 0 }, 200);
      }
      const p0 = (await t.live()).place, seen = new Set([p0]); for (let k = 0; k < 20; k++) { await t.hold({}, 100); seen.add((await t.live()).place); } ok(seen.size >= 2, `its chords stand still at ${[...seen]}`);
      await t.mode(1); await t.set(P.FING, 3); const e = []; for (const sh of [1, 3, 6]) { await t.hold({ away: 0, shape: sh }, 1500); e.push((await t.live()).energy); } ok(e[1] > e[0] + 15 && e[2] > e[1] + 15, `a fist, two fingers and an open hand give an energy of ${e}`); await t.set(P.FING, 0);
      await t.mode(0); await t.hold({ away: 0, shake: 0, shape: 0 }, 1300); const th = (await t.dump())[P.THROW]; await t.hold({ shake: 14 }, 160); await t.hold({ shake: 0 }, 1300); { const q = await t.live(), z = await t.dump(); ok(z[P.THROW] === th % 99 + 1 && q.part >= 1 && z[P.WILD] === 0, `a shake: throw ${z[P.THROW]} after ${th}, part ${q.part}, wild ${z[P.WILD]}`); }
      await t.set(P.TRACK, 0); await t.hold({}, 300); ok((await t.live()).part === 0, 'TRACK off does not end it'); info.push(`      engine with every layer in: ${N.map((x, i) => `${x} ${c[i]}%`).join(', ')}`);
      for (const [i, v] of [[P.APAT, 0], [P.DRON, 0], [P.SNXT, 0], [P.M0 + 2, 0], [P.M0 + 3, 0]]) await t.set(i, v); await t.set(P.ATMP, was[P.ATMP]); await t.hold({ away: 0 }, 200);
    });
    if (st0.build >= 33) await part('Genres', async () => {        /* each writes its song into the controls and is ready to play; a throw writes the next; and all that was yours comes back */
      const N = ['AMBIENT', 'HOUSE', 'TECHNO', 'TRANCE', 'DRUM + BASS', 'TRAP', 'LO-FI', 'SYNTHWAVE', 'DUB', 'REGGAETON', 'BOSSA NOVA', 'FUNK'], c = [], song = z => [P.ATMP, P.SCALE, P.APAT, P.ASPD, 77, 78, 79, 82, 85, 88].map(i => z[i]).join(' ');
      await t.set(P.TRACK, 0); await t.set(P.STRUM, 0); await t.set(P.SONG, 0); await t.mode(0); await t.hold({ away: 1, roll: 0, shake: 0 }, 500); const mine = await t.dump();
      for (let k = 0; k < 12; k++) {
        await t.set(P.THROW, 1); await t.set(P.TRACK, 9 + k); await t.hold({}, 400); const seen = new Set(); let z = await t.dump(), q = await t.live(), m = 0;
        ok(q.part === 1, `${N[k]}: part ${q.part} at its beginning`); ok(z[P.M0 + 2] === 16 && z[P.M0 + 6] && z[P.M0 + 8] && z[P.M0 + 12], `${N[k]}: a movement has no job`);
        await t.set(P.M0 + 3, 100);
        for (const th of [1, 2, 3]) {
          await t.set(P.THROW, th); await t.hold({ away: 0, roll: 90 }, th > 1 ? 3900 : 1500); z = await t.dump(); seen.add(song(z)); q = await t.live(); ok(q.energy > 90 && (q.layers & 11) === 11, `${N[k]} ${th}: all energy gives ${q.energy}, layers ${q.layers}`);
          for (let j = 0; j < 4; j++) { await t.hold({}, 180); m = Math.max(m, (await t.state()).cpu); }
        }
        c.push(m); ok(m < 90, `${N[k]} takes ${m}%`); ok(seen.size > 1, `${N[k]}: three throws write ${seen.size} songs`); await t.hold({ away: 1, roll: 0 }, 100);
      }
      await t.set(P.TRACK, 0); await t.set(P.THROW, mine[P.THROW]); await t.hold({}, 400); const z = await t.dump(), off = z.flatMap((v, i) => (v !== mine[i] && !(i >= P.CRT && i <= P.CLN) ? [`${i}: ${mine[i]} is ${v}`] : [])); ok(!off.length, `after the genres, not as it was: ${off.join(', ')}`);
      info.push(`      engine with every layer in, three songs of each: ${N.map((x, i) => `${x} ${c[i]}%`).join(', ')}`); await t.hold({ away: 0 }, 200);
    });
    await part('MIDI OUT', async () => {
      const heard = () => { const on = new Set(); let odd = 0, starts = 0; for (const [s, a, v] of t.midi) { const k = s >> 4, id = (s & 15) << 8 | a; if (k === 9 && v) { odd += on.has(id); on.add(id); starts++; } else if (k === 8 || k === 9) odd += !on.delete(id); } return { on: on.size, odd, starts, ch: [...on].map(x => (x >> 8) + 1).join(' ') }; }, count = async on => { const d = await t.ask(0x1D, on); return d[1] | d[2] << 7; };
      await t.mode(1); for (const [i, v] of [[P.APAT, 0], [P.BY, 0], [P.DRON, 0], [P.MCH, 3], [P.MOWN, 0], [P.MSOLO, 0]]) await t.set(i, v); await t.hold({ away: 1 }, 700); t.midi = []; await count(1);
      for (const [m, name] of [[1, 'ONE CHANNEL'], [2, 'MPE']]) {
        const c0 = await count(1); await t.set(P.MOUT, m); await t.hold({ away: 0, cm: 40 }, 700); await t.hold({ cm: 60 }, 700); const c1 = await count(1); ok((c1 - c0 & 16383) > 10, `${name}: only ${c1 - c0 & 16383} messages from a moving hand`);
        if (!link.simulated) { const h = heard(); ok(h.on === 1 && h.ch === (m === 1 ? '3' : '2') && !h.odd, `${name}: ${h.on} notes on (channel ${h.ch}), ${h.odd} odd`); }
        await t.set(P.APAT, 1); await t.set(P.DRON, 1); await t.hold({}, 2000); await t.set(P.APAT, 0); await t.set(P.DRON, 0); await t.hold({ away: 1 }, 900); if (!link.simulated) { const h = heard(); ok(!h.on && !h.odd && h.starts > 8, `${name}: after an arpeggio and drums ${h.on} notes are left on, ${h.odd} odd, of ${h.starts}`); }
      }
      await t.hold({ away: 0 }, 300); await t.set(P.MOUT, 0); await link.wait(100); const c = await count(1); await t.hold({ cm: 30 }, 400); ok(await count(1) === c, 'it goes on with MIDI OUT off'); if (!link.simulated) { const h = heard(); ok(!h.on && !h.odd, `switched off, ${h.on} notes are left on`); info.push(`      MIDI OUT: ${h.starts} notes and ${t.midi.length} messages came to this computer.`); }
      await count(0); t.midi = null; await t.hold({ away: 0, cm: 46 }, 200);
    });
    if (st0.build >= 39) await part('MIDI in, clock, Start and Stop', async () => {
      const midi = (s, a = 0, v = 0) => link.simulated ? link.line(`expect in:${[s, a, v].map(x => x.toString(16).padStart(2, '0')).join('')} 0`) : link.send(s >= 0xF8 ? [s] : [s, a, v]);
      for (const [i, v] of [[P.APAT, 0], [P.BY, 0], [P.TRACK, 0], [P.SONG, 0], [P.DRON, 0], [P.MCH, 3], [P.MOWN, 0], [P.MSOLO, 0], [P.MOUT, 0]]) await t.set(i, v);
      for (const [cc, i] of CC_IN) { const q = await t.param(i); for (const [v, want] of [[0, q.lo], [127, q.hi]]) { midi(0xB2, cc, v); await link.wait(60); const got = (await t.dump())[i]; ok(got === want, `CC ${cc} at ${v}: ${q.name} is ${got}, not ${want}`); } midi(0xB3, cc, 0); await link.wait(60); const got = (await t.dump())[i]; ok(got === q.hi, `CC ${cc} on another channel turns ${q.name}`); await t.set(i, before[i]); }
      for (const [i, v] of [[P.APAT, 0], [P.DRON, 0], [P.ATMP, 120]]) await t.set(i, v);
      const music = async () => { const d = await t.ask(0x11); return !!d.at(-1); }, clock = async n => { for (let k = 0; k < n; k++) { midi(0xF8); await link.wait(20); } };
      await t.set(P.DRON, 1); await link.wait(150); ok(await music(), 'the drums switched on, and no music'); await clock(12); midi(0xFC); await link.wait(80); ok(!await music(), 'Stop does not stop the music'); ok((await t.state()).playing, 'Stop silences your hand too'); midi(0xFA); await clock(3); await link.wait(60); ok(await music(), 'Start does not start the music'); midi(0xFC); await link.wait(80); midi(0xFB); await clock(3); await link.wait(60); ok(await music(), 'Continue does not go on');
      await t.set(P.DRON, 0); await link.wait(700); await t.ask(0x1D, 1); t.rt = []; await t.set(P.MOUT, 3); await link.wait(300);
      if (!link.simulated) {
        t.rt = []; const t0 = performance.now(); while (performance.now() - t0 < 10000) { await link.wait(500); await t.state(); } const a = t.rt.filter(x => x[0] === 0xF8).map(x => x[1]), n = a.length; const due = (a[n - 1] - a[0]) * 0.048 + 1; ok(n > 400 && Math.abs(n - due) < 0.5, `${n} clock ticks where 120 BPM has ${due.toFixed(1)}`); ok(!t.rt.some(x => x[0] !== 0xF8), 'a Start or a Stop with no music');
        const mx = (n - 1) / 2, my = a.reduce((s, x) => s + x, 0) / n, g = a.reduce((s, x, i) => s + (i - mx) * (x - my), 0) / a.reduce((s, x, i) => s + (i - mx) ** 2, 0), off = a.map((x, i) => Math.abs(x - my - g * (i - mx))).sort((x, y) => x - y); ok(Math.abs(2500 / g - 120) < 0.3, `the clock goes at ${(2500 / g).toFixed(2)} BPM, not 120`); ok(off[Math.floor(n * 0.95)] < 3, `ticks come ${off[Math.floor(n * 0.95)].toFixed(1)} ms off their time`);
        t.rt = []; await t.set(P.DRON, 1); await link.wait(900); let s = t.rt.map(x => x[0]); ok(s.filter(x => x === 0xFA).length === 1 && !s.includes(0xFC), 'the drums begin: no Start, or more than one'); await t.tap(B.PLAY); await link.wait(300); s = t.rt.map(x => x[0]); ok(s.filter(x => x === 0xFC).length === 1, 'PLAY stops them: no Stop'); await t.tap(B.PLAY); await link.wait(900); s = t.rt.map(x => x[0]); ok(s.filter(x => x === 0xFA).length === 2, 'PLAY starts them: no Start');
        info.push(`      CLOCK OUT: ${n} ticks, none missing, ${(2500 / g).toFixed(2)} BPM, half of them within ${off[n >> 1].toFixed(2)} ms of their time and 95% within ${off[Math.floor(n * 0.95)].toFixed(2)}, as this computer hears them.`);
      }
      await t.set(P.DRON, 0); await t.set(P.MOUT, 0); await t.ask(0x1D, 0); t.rt = null;
    });
    await part('Two sounds', async () => {
      await t.mode(1); for (const [i, v] of [[P.APAT, 0], [P.BY, 0], [P.DRON, 0], [P.VOICE, 1], [P.SCALE, 11], [P.PULL, 100], [P.WTO, 0], [P.V2, 0], [P.V2LV, 100]]) await t.set(i, v); const c = [];
      for (let v = 0; v <= VOICES.length; v++) { await t.set(P.V2, v); for (let to = 0; to < 3; to++) { await t.set(P.V2TO, to); await t.set(P.APAT, to === 1 ? 1 : 0); if (to === 2) await t.keys(0, 4); await t.hold({ away: 0, cm: 40 + 6 * to }, 180); const z = await t.state(); ok(z.level > 0.9, `VALVE with ${VOICES[v - 1] ?? 'nothing'}: silent`); if (!to) c.push(z.cpu); if (to === 2) await t.keys(); } }
      await t.set(P.APAT, 0); await t.set(P.V2, 0); await t.set(P.V2TO, 0); info.push(`      engine, VALVE alone ${c[0]}%, and with ${VOICES.map((x, i) => `${x} ${c[i + 1]}`).join(', ')}%`);
    });
    await part('Every sound', async () => {
      await t.mode(0); await t.turn(E.PRESETS, -1); for (let k = 0; k < SOUNDS + 1 && (await t.state()).sound; k++) await t.turn(E.PRESETS, -1);
      const c = []; for (let k = 0; k < SOUNDS; k++) { const s = await t.state(); ok(s.sound === k, `PRESETS: at ${s.sound}, not ${k}`); await t.hold({ tilt: 10 }, 700); const z = await t.state(); ok(z.level > 0.9 || k > 6 && k < 10 || [10, 11, 18, 19, 21].includes(k) && z.level < 0.05 || k === 12 || k === 15, `sound ${k + 1} is silent`); c.push(z.cpu); await t.turn(E.PRESETS, 1); } await t.set(P.BY, 0); info.push(`      engine per sound: ${c.join(', ')}%`);
    });
    await part('The hardest work', async () => {
      if (st0.build >= 30) await t.set(P.TRACK, 0);
      await t.mode(1); const c = [];
      for (let v = 0; v < VOICES.length; v++) { for (const [i, x] of [[P.BY, 0], [P.VOICE, v], [P.BRIGHT, 80], [3, 50], [P.ECHO, 80], [P.SPACE, 90], [P.SHIM, 80], [P.APAT, 6], [P.ASPD, 5], [P.AOCT, 3], [P.ATMP, 240], [P.ALEV, 100], [58, 100], [59, 3000], [P.DRON, 1], [P.BUSY, 100], [P.DLEV, 100], [P.WILD, 100]]) await t.set(i, x); await t.keys(0, 5, 9, 14); await t.hold({ cm: 60, open: 1 }, 1400); let m = 0; for (let k = 0; k < 4; k++) { await t.keys(0, 5, 9, 14); await t.hold({}, 300); m = Math.max(m, (await t.state()).cpu); } c.push(m); ok(m < 90, `${VOICES[v]} with everything on takes ${m}% of the FM-1`); }
      { for (const [i, x] of [[P.VOICE, 2], [P.V2, 14], [P.V2TO, 0], [P.V2LV, 100], [P.CCHD, 2], [P.BY, 2]]) await t.set(i, x); let m = 0; await t.keys(0, 5, 9, 14); for (let k = 0; k < 6; k++) { await t.keys(0, 5, 9, 14); await t.hold({}, 300); m = Math.max(m, (await t.state()).cpu); } ok(m < 90, `a choir of STRINGS and SWARM with everything on takes ${m}%`); info.push(`      a choir of STRINGS and SWARM together, with all of that: ${m}%`); await t.set(P.BY, 0); await t.set(P.V2, 0); }
      if (st0.build >= 26) {                                  /* the face choir: four notes, a drawn tone each, and all four on every note; alone, then with SWARM along with it */
        const c4 = async () => { let m = 0; for (let k = 0; k < 6; k++) { await t.keys(0, 5, 9, 14); await t.hold({}, 300); const z = await t.state(); m = Math.max(m, z.cpu); const n = (await t.live()).chord; ok(z.level > 0.5 && n === 4, `the face choir: ${n} notes at ${z.level.toFixed(2)}`); } return m; }, got = [];
        await t.keys(); await t.hold({}, 200);                /* (CHOIR waits for a new chord) */
        for (const [i, x] of [[P.VOICE, 6], [P.V2, 0], [P.V2TO, 0], [P.V2LV, 100], [P.CCHD, 2], [P.BY, 2], [P.BLEND, 100], [P.WHISP, 0]]) await t.set(i, x);
        for (const [w, v2] of [[0, 0], [100, 0], [100, 15]]) { await t.set(P.WHISP, w); await t.set(P.V2, v2); got.push(await c4()); } ok(Math.max(...got) < 90, `the face choir with everything on takes ${got.join(', ')}%`);
        info.push(`      a face choir with all of that: ${got[0]}%, TOGETHER ${got[1]}%, and SWARM along with it ${got[2]}%`); for (const [i, x] of [[P.BY, 0], [P.V2, 0], [P.WHISP, 0], [P.BLEND, 30]]) await t.set(i, x);
      }
      if (st0.build >= 30) { for (const [i, x] of [[P.VOICE, 14], [P.STRUM, 6], [P.SONG, 9], [P.SNXT, 1], [P.APAT, 0], [57, 100], [59, 5000]]) await t.set(i, x); let m = 0; for (let k = 0; k < 6; k++) { await t.ask(0x1E, 123, 0, ...Array.from({ length: 16 }, (_, i) => [124, i]).flat()); await t.hold({}, 260); m = Math.max(m, (await t.state()).cpu); } ok(m < 90, `strumming SWARM with everything on takes ${m}%`); info.push(`      sixteen strings of SWARM with all of that: ${m}%`); for (const i of [P.STRUM, P.SONG]) await t.set(i, 0); }
      await t.keys(); info.push(`      engine with four keys, a full arpeggio, the drums at their busiest and every effect: ${VOICES.map((x, i) => `${x} ${c[i]}%`).join(', ')}`);
    });
  } finally {
    /* (up to 0.9.0's 26, a drawn tone came back but was not heard again: another shape first, and it is made afresh) */
    try { if (st0 && st0.build < 27) { for (let k = 0; k < 4; k++) await t.set(P.SH0 + k, 1); await t.hold({}, 600); } } catch (_) { /* the end says it */ }
    try { await t.keys(); await t.press(); await t.ask(0x10, 0); await link.wait(300); const z = await t.dump(), s = await t.state(); ok(!s.test && before && z.every((v, i) => v === before[i] || (before[P.TRACK] > 0 && i >= P.CRT && i <= P.CLN) /* (the chord shown moves on with the music) */) && s.mode === st0.mode && s.page === st0.page && s.playing === st0.playing, 'the settings did not come back as they were'); if (st0.phone) info.push(`Phone link after: every ${s.link} ms.`); } catch (e) { bad.push('ending the test: ' + e.message + ' (the FM-1 puts its settings back by itself after 5 s)'); }
    t.done();
  }
  return `${bad.length ? `${bad.length} of ${n} checks WRONG` : `All ${n} checks passed`}.\n${info.join('\n')}${bad.length ? `\n\nWrong:\n- ${bad.join('\n- ')}` : ''}`;
}
