// SPDX-License-Identifier: MPL-2.0
// Can the keys tell WHERE a hand is? Rows PA7 (the middle eleven keys) and PA8 (the left nine) both listen for mains hum, while the computer
// says where to hold a finger. About 65 s. ThereWolf 0.8.3 build 22 or later, by USB. Makes a folder like the other measurements'.
//   node tools/two_rows.mjs [--press] OUT_DIR ["a note"]     --press: what a pressed key and button do to rows that listen, about 45 s
//   --sim SIMULATOR first: a dry run. --again DIR: only the report, from what was kept
import { spawn } from 'node:child_process';
import { mkdirSync, writeFileSync, readFileSync, existsSync } from 'node:fs';
import { basename, join } from 'node:path';
import { Link } from './therewolf-mcp/link.mjs';
import { set } from './therewolf-mcp/protocol.mjs';
const FS = 10000 / 33, WIN = 30;                      // a window: 99 ms, whole turns of 50 and of 60 Hz
const LAG = 4500, STAY = 3000;                        // measured: a hand arrives 3.5 to 4.3 s after the words begin, and stays until 3.2 s into the next step
const TOUCH = [['left', 'far left key'], ['middle', 'middle of the keys'], ['right', 'far right key']];
const PRESS = [['away', 'Hands away from the keys.', 5000], ['press left key', 'Press the lowest key down, and hold it.', 6500], ['off 1', 'Let go. Hands away.', 5500],
  ['press middle key', 'Press a key in the middle, and hold it.', 6500], ['off 2', 'Let go. Hands away.', 5500], ['press SEL', 'Press the S E L button, and hold it.', 6500], ['off 3', 'Let go. Hands away. Almost done.', 6500], ['away', 'Thank you.', 1500]];
const PLACES = [['away', 'Hands away from the keys.', 5000],
  ...TOUCH.map(([k, t]) => [`touch ${k}`, `Rest a finger lightly on the ${t}.`, 4800]),
  ...TOUCH.map(([k, t]) => [`hover ${k}`, `Now hover just above the ${t}.`, 4800]),
  ['slide right', 'Rest a finger on the far left. Now slide slowly to the right end.', 8500], ['slide left', 'And slowly back to the left end.', 7000],
  ...TOUCH.map(([k, t]) => [`touch ${k}`, `Again, rest lightly on the ${t}.`, 4800]),
  ['away', 'Hands away. Almost done.', 4500]];
const mean = a => a.reduce((s, x) => s + x, 0) / a.length, sd = a => { const m = mean(a); return Math.sqrt(mean(a.map(x => (x - m) ** 2))); };
const hum = (x, hz) => { const m = mean(x); let c = 0, s = 0; x.forEach((v, i) => { const w = 2 * Math.PI * hz * i / FS; c += (v - m) * Math.cos(w); s += (v - m) * Math.sin(w); }); return 2 * Math.hypot(c, s) / x.length; };
const args = process.argv.slice(2), sim = args[0] === '--sim' ? args.splice(0, 2)[1] : null, again = args[0] === '--again';
if (again) args.shift();
const press = args[0] === '--press'; if (press) args.shift();
const PLAN = press ? PRESS : PLACES;
const dir = args[0]; if (!dir) { console.log('usage: node tools/two_rows.mjs OUT_DIR ["a note"]'); process.exit(2); }
let steps, meta;
if (again) { steps = readFileSync(join(dir, 'steps.jsonl'), 'utf8').trim().split('\n').map(JSON.parse); meta = JSON.parse(readFileSync(join(dir, 'session.json'), 'utf8')); }
else {
  if (existsSync(dir)) { console.log(`${dir} is there already: choose another name`); process.exit(2); }
  const l = sim ? await Link.sim(sim) : await Link.usb();
  meta = { name: basename(dir), started: new Date().toISOString(), firmware: l.version, simulated: !!sim, note: args[1] ?? '', kind: press ? 'two rows, pressed' : 'two rows', rate: FS };
  l.send(set(0, 6)); await l.wait(400);
  if (l.last?.source !== 'TWO ROWS') { console.log('This FM-1 cannot measure both rows: it needs ThereWolf 0.8.3 (22) or later.'); l.close(); process.exit(1); }
  steps = []; let now = null;
  l.onframe = f => { if (now && f.capturing) { now.usb = f.usb_power; now.mid.push(...f.keys.map(k => k[0])); now.left.push(...f.keys.map(k => k[1] + 8192)); } };
  l.send(set(2, 90)); await l.wait(900);              // (90 s at most; ended below)
  for (const [step, say, ms] of PLAN) {
    if (sim) { l.line('key 0 0'); l.line('key 13 0'); if (/touch left|slide left/.test(step)) l.line('key 0 100'); if (/touch middle/.test(step)) l.line('key 13 100'); } else spawn('say', ['-r', '200', say]);
    now = { step, ms, mid: [], left: [] }; steps.push(now); await l.wait(ms);
  }
  now = null; l.send(set(2, 0)); await l.wait(200); l.send(set(0, 1)); await l.wait(200);
  meta.ended = new Date().toISOString(); meta.usb_power = steps[0].usb; meta.dropped_frames = l.dropped; l.close();
  mkdirSync(dir, { recursive: true });
  writeFileSync(join(dir, 'steps.jsonl'), steps.map(s => JSON.stringify(s)).join('\n') + '\n'); writeFileSync(join(dir, 'session.json'), JSON.stringify(meta, null, 2) + '\n');
}
if (steps.some(s => s.mid.length < 0.8 * s.ms / 1000 * FS)) console.log('Careful: readings are missing in some steps.');
const all = steps.flatMap(s => s.mid), hz = hum(all.slice(0, 3030), 60) >= hum(all.slice(0, 3030), 50) ? 60 : 50;
const windows = (mid, left) => { const w = []; for (let i = 0; i + WIN <= mid.length; i += WIN) { const m = mid.slice(i, i + WIN).map(x => x / 11), l = left.slice(i, i + WIN).map(x => x / 10); w.push({ m: hum(m, hz), l: hum(l, hz), dm: mean(m), dl: mean(l) }); } return w; };
const at = ms => Math.round(ms / 1000 * FS), f = (x, n = 2) => x.toFixed(n), pm = (a, n = 2) => a.length ? `${f(mean(a), n)} ±${f(sd(a), n)}` : '-', out = [], say = t => { out.push(t); };
/* where the hand really was: from LAG into its step until STAY into the next */
steps.forEach((s, i) => { const n = steps[i + 1], first = i === 0 || !n; s.w = windows([...s.mid.slice(first ? 0 : at(LAG)), ...(n ? n.mid.slice(0, at(STAY)) : [])], [...s.left.slice(first ? 0 : at(LAG)), ...(n ? n.left.slice(0, at(STAY)) : [])]); });
const rest = { l: mean(steps[0].w.map(w => w.l)), m: mean(steps[0].w.map(w => w.m)) }, more = w => [Math.max(w.l - rest.l, 0), Math.max(w.m - rest.m, 0)];
const share = w => { const [l, m] = more(w); return l + m < 0.25 ? null : l / (l + m); }, shares = ws => ws.map(share).filter(x => x !== null);
say(`# ${meta.name}\n`); if (meta.simulated) say('SIMULATED: invented, says nothing about a real FM-1.\n'); if (meta.note) say(meta.note + '\n');
say(`ThereWolf ${meta.firmware}, ${meta.usb_power ? 'USB' : 'battery'}. Hum at ${hz} Hz, in counts of one reading (10 bits), in windows of 99 ms. Readings are taken from ${LAG / 1000} s into a step until ${STAY / 1000} s into the next, when the hand was really there. Share: left / (left + middle), each less its hum at rest (${f(rest.l)} and ${f(rest.m)}); none where hardly anything is felt.\n`);
if (meta.kind === 'two rows, pressed') {
  say('| Step | Second | Level left | Level middle | Hum left | Hum middle |\n|---|---|---|---|---|---|');
  for (const s of steps) { const w = windows(s.mid, s.left); for (let i = 0; i < w.length; i += 5) { const k = w.slice(i, i + 5); say(`| ${s.step} | ${f(i * WIN / FS, 1)} | ${f(mean(k.map(x => x.dl)), 0)} | ${f(mean(k.map(x => x.dm)), 0)} | ${f(mean(k.map(x => x.l)))} | ${f(mean(k.map(x => x.m)))} |`); } }
} else {
  say('| Step | Left row (PA8) | Middle row (PA7) | Share | Level left | Level middle |\n|---|---|---|---|---|---|');
  for (const s of steps.filter(s => !s.step.startsWith('slide'))) say(`| ${s.step} | ${pm(s.w.map(w => w.l))} | ${pm(s.w.map(w => w.m))} | ${shares(s.w).length > s.w.length / 2 ? pm(shares(s.w)) : 'nothing felt'} | ${f(mean(s.w.map(w => w.dl)), 0)} | ${f(mean(s.w.map(w => w.dm)), 0)} |`);
  say('\n## Along the slides (0.3 s each: left/middle = share)\n');
  const i0 = steps.findIndex(s => s.step.startsWith('slide')), run = steps.slice(i0, i0 + 3), w = windows(run.flatMap(s => s.mid), run.flatMap(s => s.left)), g = [];
  for (let i = 0; i + 3 <= w.length; i += 3) { const k = w.slice(i, i + 3), c = { l: mean(k.map(x => x.l)), m: mean(k.map(x => x.m)) }, q = share(c); g.push(`${f(c.l, 1)}/${f(c.m, 1)} = ${q === null ? '-' : f(q)}`); }
  say(g.join(', '));
  say('\n## Told apart\n');
  for (const kind of ['touch', 'hover']) {
    const [x, y] = ['left', 'middle'].map(k => shares(steps.filter(s => s.step === `${kind} ${k}`).flatMap(s => s.w)));
    if (x.length > 1 && y.length > 1) say(`- ${kind}, left from middle: ${f(Math.abs(mean(x) - mean(y)) / (Math.hypot(sd(x), sd(y)) || 1e-9), 1)} times the noise (3 or more is dependable)`);
  }
}
writeFileSync(join(dir, 'report.md'), out.join('\n') + '\n'); console.log(out.join('\n')); process.exit(0);
