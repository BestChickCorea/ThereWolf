// SPDX-License-Identifier: MPL-2.0
// The assistant against the firmware in the simulator, and the sums against signals whose answer is known.
//   node test_mcp.mjs [HOST]     (default ../../app/build/host/therewolf_host)
import assert from 'node:assert/strict';
import { spawn } from 'node:child_process';
import { createInterface } from 'node:readline';
import { mkdtempSync, existsSync, rmSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { fileURLToPath } from 'node:url';
import { Link } from './link.mjs';
import { frame, set, NONE, SOURCES } from './protocol.mjs';
import { analyze, swing, captures, judge, verdict } from './analyze.mjs';
const here = fileURLToPath(new URL('.', import.meta.url)), host = process.argv[2] ?? here + '../../app/build/host/therewolf_host';

/* the swing of a known wave */
const wave = Array.from({ length: 60 }, (_, i) => 500 + 12 * Math.sin(2 * Math.PI * 60 * i / (10000 / 33) + 1));
assert(Math.abs(swing(wave, 60) - 12) < 0.3, `a swing of 12 reads ${swing(wave, 60)}`);

/* the simulator's hand put at the distance its label says, or left where it is (the control: labels with nothing behind them) */
async function walk(src, distances, follow, noise = 5) {
  const l = await Link.sim(host), got = []; l.onframe = f => got.push(f);
  l.send(frame(0x7E, 1, noise, 0)); l.send(frame(0x7E, 2, 1, 0)); l.send(set(0, src)); await l.wait(300);
  for (const d of distances) {
    const mm = follow ? (d === NONE ? 4000 : d * 10) : 400;
    l.send(frame(0x7E, 0, mm & 127, mm >> 7)); l.send(set(1, d)); l.send(set(2, 4)); await l.wait(7400);
  }
  assert.equal(l.bad, 0); assert.equal(l.dropped, 0, 'frames missed'); l.close();
  return got;
}
const D = [NONE, 0, 5, 10, 20, 40, NONE, 5, 20];
for (const [src, signal] of [[1, 'hum 60 Hz'], [0, 'sent'], [5, 'strength, channels evened']]) {
  const got = await walk(src, D, true), a = analyze(got).sources[SOURCES[src]], c = captures(got);
  assert.equal(c.length, D.length);
  assert(c.every(x => x.lost === 0), 'readings lost');
  if (src < 2) assert(c.every(x => Math.abs(x.keys.length / x.seconds - 303) < 12), `${c[0].keys.length / c[0].seconds} antenna readings a second`);
  else assert(c.every(x => Math.abs(x.ble.length / x.seconds - 100) < 4), `${c[0].ble.length / c[0].seconds} packets a second`);
  assert(a.signals[signal].air_steps > 3, `${SOURCES[src]} ${signal}: ${JSON.stringify(a.signals[signal])}`);
  const null_ = analyze(await walk(src, D, false)).sources[SOURCES[src]];
  for (const [k, j] of Object.entries(null_.signals)) assert(j.air_steps < 3, `the control finds a signal that isn't there: ${k} ${JSON.stringify(j)}`);
  console.log(`ok ${SOURCES[src]}: ${signal} ${a.signals[signal].air_steps} steps; the control ${Math.max(...Object.values(null_.signals).map(j => j.air_steps))}`);
}
{ const a = analyze(await walk(4, [NONE, NONE, NONE], true)).sources.TILT; assert(Math.abs(a.wand.poses_a_second - 50) < 2 && a.wand.missed_percent === 0 && a.wand.gap_ms.half === 20 && a.wand.round_trip_ms.half === 2, JSON.stringify(a.wand)); console.log('ok TILT: rate, gaps, round trip'); }

/* the first real session (0.0.1, 27 Dec 2026): its big step is all touch, and must not read as a melody */
{ const j = judge([[NONE, .43, .13], [0, 4.25, .09], [2, 1.12, .06], [5, .74, .09], [10, .51, .06], [15, .44, .07], [20, .43, .08], [30, .40, .07], [NONE, .43, .13]].map(([distance, m, s]) => ({ distance, m, s })));
  assert(!/melody/.test(verdict(j)) && j.touch_steps > 15 && j.reach === 5, JSON.stringify(j)); console.log(`ok the first real session: ${verdict(j)}`); }

/* every tool, as a client calls them */
const data = mkdtempSync(join(tmpdir(), 'therewolf-')), p = spawn(process.execPath, [here + 'server.mjs', '--sim', host], { env: { ...process.env, THEREWOLF_DATA: data }, stdio: ['pipe', 'pipe', 'inherit'] }), waiting = new Map(); let id = 0;
createInterface({ input: p.stdout }).on('line', s => { const m = JSON.parse(s); waiting.get(m.id)?.(m); });
const ask = (method, params) => new Promise(r => { waiting.set(++id, r); p.stdin.write(JSON.stringify({ jsonrpc: '2.0', id, method, params }) + '\n'); });
const tool = async (name, args = {}, bad = false) => { const m = await ask('tools/call', { name, arguments: args }), t = m.result.content[0].text; assert.equal(!!m.result.isError, bad, `${name}: ${t}`); return t; };
assert.match((await ask('initialize', {})).result.instructions, /SIMULATED/);
const names = (await ask('tools/list')).result.tools.map(t => t.name), used = new Set(), T = (n, ...a) => { used.add(n); return tool(n, ...a); };
assert.match(await T('fm1_status'), /SIMULATOR/);
await T('start_session', { name: 'test one', note: 'made up' }); await T('start_session', { name: 'test one' }, true); await T('start_session', { name: '../x' }, true);
await T('start_session', { name: 'test two' });
for (const d of ['none', 0, 5, 20, 'moving', 'none', 5]) assert.match(await T('record', { source: 'HUM', distance: d, seconds: 3 }), /antenna readings/);
assert.match(await T('record', { source: 'DISTANCE', distance: 10, seconds: 2 }), /NOTHING came/); await T('record', { source: 'SEND', distance: 7 }, true);
await T('add_note', { text: 'a door opened' });
assert.match(await T('analyze', { json: false }), /SIMULATOR[\s\S]*HUM[\s\S]*a door opened/); JSON.parse((await T('analyze', { json: true })).split('\n').at(-1));
assert.equal((await T('list_captures')).split('\n').length, 8);
const pts = JSON.parse(await T('read_capture', { capture: 1, signal: 'keys', points: 50 })); assert(pts.length > 20 && pts.length <= 50);
await T('choose_source', { source: 'TILT' }); assert.match(await T('tone', { on: true }), /on/); await T('teach_ends', { end: 'far' }); await T('networks');
assert.match(await T('end_session'), /report\.md/); assert(existsSync(join(data, 'test two', 'report.md')));
assert.match(await T('list_sessions'), /test one[\s\S]*test two/); await T('record', { source: 'SEND', distance: 'none', seconds: 2 });
await T('collect_battery', { name: 'on battery' }, true);
await T('compare_sessions', { sessions: ['test two', 'test two'] });
assert.deepEqual(names.filter(n => !used.has(n)), [], 'tools never tried');
p.stdin.end(); await new Promise(r => p.on('close', r)); rmSync(data, { recursive: true, force: true });
console.log(`ok ${names.length} tools`);

/* the folder as the Claude app really hands it over: not filled in (0.0.1 failed on it) */
for (const given of ['${HOME}/tw/m', '~/tw/m', '${user_config.data}']) {
  const home = mkdtempSync(join(tmpdir(), 'home-')), q = spawn(process.execPath, [here + 'server.mjs', '--sim', host], { env: { ...process.env, HOME: home, USERPROFILE: home, THEREWOLF_DATA: given }, stdio: ['pipe', 'pipe', 'inherit'] });
  q.stdin.end(JSON.stringify({ jsonrpc: '2.0', id: 1, method: 'tools/call', params: { name: 'start_session', arguments: { name: 'a' } } }) + '\n');
  q.stdout.resume(); await new Promise(r => q.on('close', r));
  assert(existsSync(join(home, given.includes('user_config') ? 'ThereWolf/measurements/a' : 'tw/m/a', 'session.json')), given); rmSync(home, { recursive: true, force: true });
}
console.log('ok the folder, filled in or not');

/* captures made with PLAY and no computer: kept, read back, and true to what was there */
{ const l = await Link.sim(host), quiet = async ms => { for (let t = 0; t < ms; t += 20) await l.run(20); };        // (run, not wait: the computer says nothing)
  l.send(frame(0x7E, 1, 5, 0)); l.send(set(0, 0)); await quiet(5600);
  for (const mm of [4000, 5, 20, 50, 100, 150]) { l.send(frame(0x7E, 0, mm & 127, mm >> 7)); await quiet(5200); l.line('buttons 0x400'); await quiet(60); l.line('buttons 0'); await quiet(8600); }
  const k = await l.readKept(); l.close();
  assert.deepEqual(k.map(x => x.distance), [NONE, 0, 2, 5, 10, 15]); assert(k.every(x => x.source === 'SEND' && x.windows > 15 && x.windows < 30), JSON.stringify(k[0]));
  assert(k.every(x => Math.abs(x.level.mean - 378) < 8 && x.sent.sd < 1), JSON.stringify(k[0])); assert(k[2].sent.mean - k[0].sent.mean > 3, 'the hand is in the kept sums');
  console.log(`ok battery: ${k.length} captures kept and read back; ${k.map(x => x.sent.mean.toFixed(1)).join(' ')}`); }
