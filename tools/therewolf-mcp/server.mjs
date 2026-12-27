#!/usr/bin/env node
// SPDX-License-Identifier: MPL-2.0
// ThereWolf's measuring assistant: a Model Context Protocol server (stdio, JSON-RPC, one message a line). It records what an
// FM-1 senses of a hand or a phone, and works out whether that is enough to play. It never writes to the FM-1's flash.
//   node server.mjs                    the FM-1 on USB
//   node server.mjs --sim HOST         the firmware in the simulator (invented signals: for testing this, not for deciding)
//   node server.mjs --tools            the tools, as JSON
// Sessions go to $THEREWOLF_DATA, else ~/ThereWolf/measurements: a folder each, frames.jsonl (everything), session.json, report.md.
import { createInterface } from 'node:readline';
import { createWriteStream, mkdirSync, readFileSync, writeFileSync, readdirSync, existsSync } from 'node:fs';
import { join } from 'node:path';
import { homedir } from 'node:os';
import { once } from 'node:events';
import { Link } from './link.mjs';
import { SOURCES, NONE, MOVE, DISTANCES, set, frame } from './protocol.mjs';
import { checkEverything, Tester } from './check.mjs';
import { analyze, report, captures, series, keptReport } from './analyze.mjs';

const VERSION = JSON.parse(readFileSync(new URL('./package.json', import.meta.url), 'utf8')).version;
const simAt = process.argv.indexOf('--sim'), DATA = folder(process.env.THEREWOLF_DATA);
/* the app may hand its settings over unfilled ("${HOME}/..", or "${user_config.data}" when none was chosen) */
function folder(s) {
  const p = (s ?? '').trim().replace(/^(\$\{HOME\}|\$HOME|~)(?=$|[\\/])/, () => homedir());
  return p && !p.includes('${') ? p : join(homedir(), 'ThereWolf', 'measurements');
}
let link = null, ses = null, checking = null;

async function fm1() {
  if (link?.alive) return link;
  link?.close(); link = null;
  link = simAt > 0 ? await Link.sim(process.argv[simAt + 1]) : await Link.usb();
  link.onframe = f => { if (ses && (f.capturing || f.countdown)) { ses.out.write(JSON.stringify(f) + '\n'); ses.frames.push(f); } };
  await link.wait(200);
  return link;
}
const far = d => (d === NONE ? 'nothing near' : d === MOVE ? 'moving in and out' : `${d} cm`);
const distanceOf = d => { const s = String(d).trim().toLowerCase(); if (/^(none|nothing.*|baseline|away)$/.test(s)) return NONE; if (/^(mov.*|sweep)$/.test(s)) return MOVE; const n = parseFloat(s); if (!DISTANCES.includes(n)) throw new Error(`"${d}" is no distance: ${DISTANCES.join(', ')} (cm), "none" or "moving".`); return n; };
const sourceOf = s => { const i = SOURCES.indexOf(String(s).trim().toUpperCase().replace(/[_-]/g, ' ')); if (i < 0) throw new Error(`"${s}" is no source: ${SOURCES.join(', ')}.`); return i; };
const nameOf = n => { if (!/^[A-Za-z0-9][A-Za-z0-9 _.-]{0,60}$/.test(n) || n.includes('..')) throw new Error('A session\'s name is letters, digits, spaces, - _ and dots.'); return n; };
const saveMeta = () => writeFileSync(join(ses.dir, 'session.json'), JSON.stringify(ses.meta, null, 2) + '\n');
function start(name, note) {
  const dir = join(DATA, nameOf(name));
  if (existsSync(dir)) throw new Error(`There is a session "${name}" already. Choose another name.`);
  mkdirSync(dir, { recursive: true });
  ses = { name, dir, frames: [], out: createWriteStream(join(dir, 'frames.jsonl')), meta: { name, started: new Date().toISOString(), firmware: link.version, simulated: !!link.simulated, note: note ?? '', notes: [] } };
  saveMeta();
}
const auto = () => { if (!ses) start(new Date().toISOString().slice(0, 19).replace('T', ' ').replace(/:/g, '.')); return ses; };
function load(name) {
  if (ses && (!name || name === ses.name)) return { frames: ses.frames, meta: ses.meta, dir: ses.dir };
  if (!name) { const all = sessions(); if (!all.length) throw new Error('Nothing is recorded yet.'); name = all[all.length - 1]; }
  const dir = join(DATA, nameOf(name)), at = join(dir, 'frames.jsonl');
  if (!existsSync(at)) throw new Error(`No session "${name}". list_sessions has them.`);
  const frames = readFileSync(at, 'utf8').split('\n').flatMap(l => { try { return l ? [JSON.parse(l)] : []; } catch (_) { return []; } });     // (a line cut short by a crash is left out)
  return { frames, meta: JSON.parse(readFileSync(join(dir, 'session.json'), 'utf8')), dir };
}
const started = n => { try { return JSON.parse(readFileSync(join(DATA, n, 'session.json'), 'utf8')).started; } catch (_) { return ''; } };
const sessions = () => (existsSync(DATA) ? readdirSync(DATA, { withFileTypes: true }).filter(d => d.isDirectory() && existsSync(join(DATA, d.name, 'session.json'))).map(d => d.name).sort((a, b) => started(a).localeCompare(started(b))) : []);
const simSay = m => (m.simulated ? 'From the SIMULATOR: these signals are invented and say nothing about a real FM-1.\n' : '');

const S = { type: 'string', description: 'a session\'s name; without one, the session being recorded, else the newest' };
const newer = async t => { try { await t.state(); } catch (_) { throw new Error(`This FM-1 runs ThereWolf ${link.version} from before it could be tested over USB. Install 0.3.0 build 9 or later (GLO shows it).`); } };
const TOOLS = [
  { name: 'check_everything', title: 'Test the whole FM-1', description: 'Works every button and knob in WAND, HAND and MINI, plays it with a made-up phone and hand, sends each movement to each job, and measures the engine under the hardest work. It makes sounds: say so first. It keeps a copy of the settings, puts them back, and saves nothing. About 5 minutes: it answers within 45 s with how far it is; call it again until it says it is done.', props: {},
    async run() {
      if (!checking) { const t = new Tester(link); try { await newer(t); } finally { t.done(); } checking = { lines: [], result: null }; const c = checking; checkEverything(link, l => c.lines.push(l)).then(r => { c.result = r; }, e => { c.result = `The test stopped: ${e.message}`; }); }
      const c = checking;
      for (let k = 0; k < 440 && !c.result; k++) await new Promise(r => setTimeout(r, 100));
      if (!c.result) return `Still testing. So far:\n${c.lines.join('\n') || '(the first part)'}\nCall check_everything again.`;
      checking = null; return simSay({ simulated: !!link.simulated }) + c.result;
    } },
  { name: 'read_screen', title: 'Read the screen', read: true, description: 'The page shown, its four boxes with their values, why a dim one is dim, what the mod matrix says, the engine and the phone link. Changes nothing.', props: {},
    async run() {
      if (checking) throw new Error('A test is running: check_everything has its progress.');
      const t = new Tester(link);
      try {
        await newer(t);
        const s = await t.state(), b = await t.boxes(), v = await t.dump(), m = [];
        for (let i = 0; i < 9; i++) { const d = await t.ask(0x1C, i), [name, dead, always] = Tester.strs(d, 2), a = v[28 + 2 * i]; if (!d[1]) continue; const job = (await t.param(27 + 2 * i)).value; if (always || (job !== 'NOTHING' && a)) m.push(`  ${name}: ${[always, job !== 'NOTHING' && a ? `${job} ${a}%` : ''].filter(Boolean).join(', ')}${dead ? ` (not heard: ${dead})` : ''}`); }
        return `ThereWolf ${link.version} build ${s.build}, ${['WAND', 'HAND', 'MINI'][s.mode]}, sound ${s.sound + 1}. Page ${b.name}.\n${b.boxes.filter(x => x.name).map((x, i) => `  KNOB ${i + 1} ${x.name}: ${x.value}${x.why ? ` (dim: ${x.why})` : ''}`).join('\n')}\nMovements:\n${m.join('\n') || '  none'}\nNotes by ${s.keys ? 'the keys' : 'the hand'}. ${s.playing ? 'Sound on' : 'SOUND OFF'}. ${s.here ? 'A hand or phone is there' : 'No hand or phone'}. Engine ${s.cpu}%. Phone ${s.phone ? `linked, every ${s.link} ms` : 'not linked'}. ${s.field ? 'The key antenna is on: eleven keys rest.' : 'All keys play.'}${s.dirty ? ' Something is not saved.' : ''}`;
      } finally { t.done(); }
    } },
  { name: 'fm1_status', title: 'What the FM-1 reads now', read: true, description: 'What ThereWolf is set to and its latest readings: source, link to the phone, battery, readings a second.', props: {},
    async run() {
      const a = link.frames, k = { ble: 0, wand: 0, keys: 0, wifi: 0 }, was = link.onframe; let n = 0;
      link.onframe = f => { was?.(f); n++; for (const x in k) k[x] += f[x].length; };
      await link.wait(1000); link.onframe = was;
      const f = link.last;
      if (!f || link.frames === a) throw new Error('The FM-1 answers, but no readings come.');
      return `${link.simulated ? 'SIMULATOR (invented signals). ' : ''}ThereWolf ${link.version}. ${f.mode}: ${f.source}, ${far(f.distance)}. ${f.capturing ? 'Recording a capture.' : f.countdown ? 'Counting down to a capture.' : 'Idle.'}\n`
        + `Phone: ${f.listening ? 'linked, its page listening' : f.linked ? 'linked, its page not listening' : 'not linked'}${f.face_down ? ', face down' : ''}. Power: ${f.usb_power ? 'USB' : 'battery'}, ${f.battery_mv ? `${(f.battery_mv / 1000).toFixed(2)} V` : 'volts not read yet'}.\n`
        + `In the last second: ${k.keys} antenna readings, ${k.ble} Bluetooth packets, ${k.wifi} beacons, ${k.wand} wand poses, in ${n} frames. Position ${(f.pos * 100).toFixed(0)}%. Frames missed since connecting: ${link.dropped}; not understood: ${link.bad}.\n`
        + (ses ? `Session "${ses.name}": ${captures(ses.frames).length} captures.` : 'No session is open: record opens one.');
    } },
  { name: 'start_session', title: 'Start a session', description: 'Opens a session that keeps every capture from now on, those started with PLAY on the FM-1 too. Say in the note what stands how: which phone, where it lies, USB or battery.', props: { name: { type: 'string' }, note: { type: 'string' } }, need: ['name'],
    async run({ name, note }) { if (ses) await finish(); start(name, note); return `Session "${name}" is open, in ${ses.dir}.`; } },
  { name: 'record', title: 'Record a capture', description: `Sets the source and the distance, counts down 3 seconds with beeps, records, and says what came in. The person must hold the hand (or phone) there: tell them first, and wait until they are ready. Sources: SEND (a bare hand over the keys, the FM-1 sending its own signal) and HUM (the same, listening for mains hum), PHONE (a bare hand by a still, linked phone), ROOM (a bare hand, Wi-Fi beacons), TILT and DISTANCE (the phone held as a wand).`,
    props: { source: { type: 'string', enum: SOURCES }, distance: { type: ['string', 'number'], description: 'cm: 0 2 5 10 15 20 30 40 60 80 100 120; "none" for nothing near; "moving" for slowly in and out' }, seconds: { type: 'integer', minimum: 2, maximum: 60, description: '5 without' } }, need: ['source', 'distance'],
    async run({ source, distance, seconds = 5 }) {
      const s = sourceOf(source), d = distanceOf(distance), n = Math.min(60, Math.max(2, Math.round(seconds)));
      auto();
      if (link.last?.source !== SOURCES[s]) { link.send(set(0, s)); await link.wait(s === 3 ? 6000 : 800); }     // (ROOM scans first)
      if (link.last?.source !== SOURCES[s]) throw new Error('The FM-1 did not take the source.');
      link.send(set(1, d)); await link.wait(100);
      const before = link.last.mark;
      link.send(set(2, n)); await link.wait(3000 + n * 1000 + 400);
      const c = captures(ses.frames).find(x => x.mark === before + 1 && x.source === SOURCES[s]);
      if (!c) throw new Error('No capture came back: was PLAY pressed, or the source changed, meanwhile?');
      const got = s < 2 ? c.keys.length : s === 3 ? c.wifi.length : s === 4 ? c.wand.length : c.ble.length;
      return `Capture ${c.mark}: ${c.source}, ${far(c.distance)}, ${c.seconds.toFixed(1)} s, on ${c.usb_power ? 'USB' : 'battery'}. ${c.keys.length} antenna readings, ${c.ble.length} Bluetooth packets, ${c.wifi.length} beacons, ${c.wand.length} poses.${got ? '' : ` NOTHING came for ${c.source}: ${s === 3 ? 'no network was heard' : s < 2 ? 'the antenna did not read' : 'is the phone\'s page linked?'}`}${c.lost ? ` ${c.lost} readings were lost.` : ''}`;
    } },
  { name: 'collect_battery', title: 'Collect battery captures', description: 'Reads the captures the FM-1 kept in its own memory while no computer listened (on battery; SEND and HUM only, sums and not every reading), saves them as a session of their own and analyses them. They are lost if the FM-1 is switched off before this. "forget" clears them from the FM-1 once they are saved.', props: { name: { type: 'string', description: 'the session to save them as' }, note: { type: 'string' }, forget: { type: 'boolean' } }, need: ['name'],
    async run({ name, note, forget }) {
      const kept = await link.readKept(); if (!kept.length) throw new Error('The FM-1 has kept no captures. They are made with PLAY while the cable is out, and lost when it is switched off.');
      const dir = join(DATA, nameOf(name)); if (existsSync(dir)) throw new Error(`There is a session "${name}" already. Choose another name.`);
      mkdirSync(dir, { recursive: true });
      const meta = { name, started: new Date().toISOString(), firmware: link.version, simulated: !!link.simulated, note: note ?? '', notes: [], kept: kept.length }, text = simSay(meta) + keptReport(kept);
      writeFileSync(join(dir, 'kept.json'), JSON.stringify(kept, null, 1) + '\n'); writeFileSync(join(dir, 'session.json'), JSON.stringify(meta, null, 2) + '\n'); writeFileSync(join(dir, 'frames.jsonl'), ''); writeFileSync(join(dir, 'report.md'), `# ${name}\n\n${note ?? ''}\n\n${text}\n`);
      if (forget) link.send(frame(5));
      return `${kept.length} captures saved as "${name}".${forget ? ' The FM-1 has forgotten them.' : ''}\n\n${text}`;
    } },
  { name: 'add_note', title: 'Add a note', off: true, description: 'Keeps a sentence with the open session: something moved, someone walked by.', props: { text: { type: 'string' } }, need: ['text'], async run({ text }) { if (!ses) throw new Error('No session is open.'); ses.meta.notes.push({ at: new Date().toISOString(), after_capture: captures(ses.frames).at(-1)?.mark ?? 0, text }); saveMeta(); return 'Kept.'; } },
  { name: 'end_session', title: 'End the session', off: true, description: 'Closes the open session and writes its report beside it.', props: {}, async run() { if (!ses) throw new Error('No session is open.'); return finish(); } },
  { name: 'list_sessions', title: 'The sessions', read: true, off: true, description: 'Every session recorded, oldest first.', props: {}, async run() { const a = sessions(); return a.length ? `In ${DATA}:\n` + a.map(n => { const m = load(n).meta; return `${n}${ses?.name === n ? ' (open)' : ''}: ${m.started.slice(0, 16).replace('T', ' ')}${m.simulated ? ', SIMULATED' : ''}${m.note ? `, ${m.note}` : ''}`; }).join('\n') : `Nothing recorded yet (${DATA}).`; } },
  { name: 'analyze', title: 'Analyse a session', read: true, off: true, description: 'For each source: how well its signals tell distances apart, how noisy one 0.2 s reading is, how far a hand is felt, and for the phone its rate, gaps and round trip. Steps in the air are how many readings fit between 2 cm and the farthest a hand is felt, two noises apart: 24 or more could play notes, 8 a sweep, under 3 nothing. Touching is counted apart. json gives all the numbers.', props: { session: S, json: { type: 'boolean' } },
    async run({ session, json }) { const s = load(session); if (s.meta.kept) { const k = JSON.parse(readFileSync(join(s.dir, 'kept.json'), 'utf8')); return simSay(s.meta) + (json ? JSON.stringify(k) : keptReport(k)); } const a = analyze(s.frames); if (!a.captures) throw new Error('That session has no captures.'); const notes = s.meta.notes.map(n => `Note after capture ${n.after_capture}: ${n.text}`).join('\n'); return simSay(s.meta) + (json ? JSON.stringify(a) : report(a) + (notes ? `\n\n${notes}` : '')); } },
  { name: 'list_captures', title: 'The captures', read: true, off: true, description: 'Each capture of a session: its number, source, distance, and how many readings it has.', props: { session: S }, async run({ session }) { return captures(load(session).frames).map(c => `${c.mark}: ${c.source}, ${far(c.distance)}, ${c.seconds.toFixed(1)} s, ${c.usb_power ? 'USB' : 'battery'}; ${c.keys.length} antenna, ${c.ble.length} Bluetooth, ${c.wifi.length} beacons, ${c.wand.length} poses`).join('\n') || 'No captures.'; } },
  { name: 'read_capture', title: 'Read a capture', read: true, off: true, description: 'One capture\'s own readings, thinned to at most "points": keys [ms, 0..1023], sent [ms, what sending adds], strength [ms, strength, channel], wifi [ms, network, dBm], wand [ms, tilt, roll, shake, number, round trip ms]. To look at a shape; analyze has the sums.', props: { session: S, capture: { type: 'integer' }, signal: { type: 'string', enum: ['keys', 'sent', 'strength', 'wifi', 'wand'] }, points: { type: 'integer', minimum: 10, maximum: 1500 } }, need: ['capture', 'signal'],
    async run({ session, capture, signal, points = 200 }) { const c = captures(load(session).frames).find(x => x.mark === capture); if (!c) throw new Error(`No capture ${capture}.`); return JSON.stringify(series(c, signal, points)); } },
  { name: 'compare_sessions', title: 'Compare sessions', read: true, off: true, description: 'The best signal of each source in each session, side by side: USB against battery, one phone\'s place against another.', props: { sessions: { type: 'array', items: { type: 'string' }, minItems: 2 } }, need: ['sessions'],
    async run({ sessions: names }) { return names.map(n => { const s = load(n), a = analyze(s.frames); return `${n}${s.meta.simulated ? ' (SIMULATED)' : ''}${s.meta.note ? `: ${s.meta.note}` : ''}\n` + Object.entries(a.sources).map(([k, o]) => { const j = o.signals[o.best]; return `  ${k} on ${o.power}: ${o.best ? `${o.best}, ${j.air_steps} steps in the air, noise ${j.noise}, felt to ${j.reach === null ? 'nowhere' : `${j.reach} cm`}` : 'timing only'}${o.wand ? `; ${o.wand.poses_a_second} poses a second, round trip ${o.wand.round_trip_ms?.half ?? '?'} ms` : ''}`; }).join('\n'); }).join('\n'); } },
  { name: 'choose_source', title: 'Choose the source', description: 'Switches what the FM-1 reads, as SEL and K1 do.', props: { source: { type: 'string', enum: SOURCES } }, need: ['source'], async run({ source }) { link.send(set(0, sourceOf(source))); await link.wait(400); return `${link.last.mode}: ${link.last.source}.`; } },
  { name: 'teach_ends', title: 'Teach far or near', description: 'Takes what is read now as the far or the near end of the tone, as OCT- and OCT+ do. The hand or phone must be there.', props: { end: { type: 'string', enum: ['far', 'near'] } }, need: ['end'], async run({ end }) { link.send(set(4, end === 'near' ? 1 : 0)); await link.wait(200); return `This is ${end}.`; } },
  { name: 'tone', title: 'The tone', description: 'A tone that follows the reading, on or off, as HOME does. It needs far and near taught (TILT doesn\'t).', props: { on: { type: 'boolean' } }, need: ['on'], async run({ on }) { link.send(set(3, on ? 1 : 0)); await link.wait(200); return `The tone is ${link.last.tone ? 'on' : 'off'}.`; } },
  { name: 'networks', title: 'The networks heard', read: true, description: 'With ROOM chosen: the Wi-Fi networks whose beacons are read, by the number analyze calls them.', props: {}, async run() { link.rooms = []; link.roomsDone = false; link.send(frame(3)); await link.wait(400); return link.rooms.filter(Boolean).map(n => `network ${n.index}: ${n.name || 'no name'}, channel ${n.channel}, ${n.dbm} dBm, ${n.beacons} beacons`).join('\n') || 'None: choose ROOM and wait a few seconds.'; } },
];
async function finish() {
  const s = ses; ses = null;
  s.out.end(); await once(s.out, 'finish');
  const a = analyze(s.frames); s.meta.ended = new Date().toISOString(); s.meta.captures = a.captures;
  writeFileSync(join(s.dir, 'session.json'), JSON.stringify(s.meta, null, 2) + '\n');
  if (!a.captures) return `Session "${s.name}" is closed, with no captures.`;
  writeFileSync(join(s.dir, 'report.md'), `# ${s.name}\n\n${s.meta.note}\n\n${simSay(s.meta)}${report(a)}\n`);
  return `Session "${s.name}" is closed: ${a.captures} captures, and report.md beside them in ${s.dir}.`;
}
const toolList = () => TOOLS.map(t => ({ name: t.name, title: t.title, description: t.description, inputSchema: { type: 'object', properties: t.props, ...(t.need && { required: t.need }), additionalProperties: false }, annotations: { title: t.title, readOnlyHint: !!t.read, destructiveHint: false, openWorldHint: false } }));

const INSTRUCTIONS = 'ThereWolf 0.3 and later: read_screen says how it is set, check_everything tests all of it. The rest is for the measuring build. '
  + 'ThereWolf\'s measuring build finds out what an M-VAVE FM-1 can sense: HAND (a bare hand) or WAND (an Android phone, web/wand.html). Start with fm1_status, then start_session with a note on how things stand. '
  + 'Before each record, tell the person exactly where to hold the hand or phone and wait for their go. For each source record "none", at least five distances, then "none" and two of the distances again: without repeats, drift passes for a signal. Keep USB and battery in sessions of their own: on battery the person presses PLAY for each, and collect_battery fetches them after the cable is back in. '
  + 'Then analyze. Say plainly when a source is no use. Results marked SIMULATED are invented and decide nothing.';
const out = m => process.stdout.write(JSON.stringify({ jsonrpc: '2.0', ...m }) + '\n');
let chain = Promise.resolve();
async function call(id, { name, arguments: args }) {
  const t = TOOLS.find(x => x.name === name), a = args ?? {};
  if (!t) return out({ id, error: { code: -32602, message: `No tool "${name}"` } });
  try {
    for (const k of t.need ?? []) if (a[k] === undefined) throw new Error(`"${k}" is missing.`);
    for (const k of Object.keys(a)) if (!Object.hasOwn(t.props, k)) throw new Error(`${name} takes no "${k}". It takes: ${Object.keys(t.props).join(', ') || 'nothing'}.`);
    if (!t.off) await fm1();
    out({ id, result: { content: [{ type: 'text', text: await t.run(a) }] } });
  } catch (e) { out({ id, result: { content: [{ type: 'text', text: e.message }], isError: true } }); }
}
function serve() {
  createInterface({ input: process.stdin }).on('line', s => {
    if (!s.trim()) return;
    let m; try { m = JSON.parse(s); } catch (_) { return out({ id: null, error: { code: -32700, message: 'Not JSON' } }); }
    if (m.id === undefined) return;
    if (m.method === 'initialize') return out({ id: m.id, result: { protocolVersion: m.params?.protocolVersion ?? '2025-06-18', capabilities: { tools: {} }, serverInfo: { name: 'therewolf', title: 'ThereWolf measuring', version: VERSION }, instructions: INSTRUCTIONS } });
    if (m.method === 'ping') return out({ id: m.id, result: {} });
    if (m.method === 'tools/list') return out({ id: m.id, result: { tools: toolList() } });
    if (m.method === 'tools/call') { chain = chain.then(() => call(m.id, m.params ?? {})); return; }
    out({ id: m.id, error: { code: -32601, message: `No method ${m.method}` } });
  }).on('close', () => chain.then(async () => { if (ses) await finish(); link?.close(); process.exit(0); }));
}
if (process.argv.includes('--tools')) console.log(JSON.stringify(toolList())); else serve();
