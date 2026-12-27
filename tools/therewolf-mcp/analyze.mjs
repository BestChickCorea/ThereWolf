// SPDX-License-Identifier: MPL-2.0
// The sums: recorded frames -> captures -> how well each signal tells distances apart. No device here: test_mcp.mjs runs it on
// signals whose answer is known, one of them with nothing in it.
import { strength, NONE, MOVE } from './protocol.mjs';

export const FIELD_HZ = 10000 / 33, WIN = 200;                  // the antenna's rate; a reading is what a 200 ms window gives
const SETTLE = 300;                                             // ms at a capture's start left out: the hand still settling
export const mean = a => a.reduce((s, x) => s + x, 0) / a.length;
export const sd = a => { if (a.length < 2) return NaN; const m = mean(a); return Math.sqrt(a.reduce((s, x) => s + (x - m) ** 2, 0) / (a.length - 1)); };
export const quantile = (a, q) => { if (!a.length) return NaN; const s = [...a].sort((x, y) => x - y), k = (s.length - 1) * q, i = Math.floor(k); return s[i] + (s[Math.min(i + 1, s.length - 1)] - s[i]) * (k - i); };
const r = (x, n = 2) => (Number.isFinite(x) ? +x.toFixed(n) : null);

/* the size of one frequency in evenly spaced samples, its mean taken out */
export function swing(x, hz, rate = FIELD_HZ) {
  const m = mean(x); let re = 0, im = 0;
  x.forEach((v, i) => { const a = 2 * Math.PI * hz * i / rate; re += (v - m) * Math.cos(a); im += (v - m) * Math.sin(a); });
  return 2 * Math.hypot(re, im) / x.length;
}

/* frames -> captures: { mark, source, distance, seconds, keys: [..], ble: [[t, w2, w1, ch]..], wifi, wand } */
export function captures(frames) {
  const old = f => f.keys.length && typeof f.keys[0] === 'number';          // (0.0.1: single readings, not rounds)
  const by = new Map();
  for (const f of frames) {
    if (!f.capturing) continue;
    let c = by.get(f.mark);
    if (!c) by.set(f.mark, c = { mark: f.mark, source: f.source, distance: f.distance, t0: f.t, t1: f.t, usb_power: f.usb_power, battery_mv: f.battery_mv, keys: [], sent: [], ble: [], wifi: [], wand: [], lost0: f.lost, lost: 0 });
    c.t1 = f.t; c.lost = (f.lost - c.lost0) & 127;
    if (old(f)) c.keys.push(...f.keys); else for (const [a, b] of f.keys) { c.keys.push(a / 11); c.sent.push(b / 5.5); } for (const k of ['ble', 'wifi', 'wand']) c[k].push(...f[k].filter(s => s[0] >= c.t0));
  }
  return [...by.values()].map(c => ({ ...c, seconds: (c.t1 - c.t0) / 1000 }));
}
/* [t, value] pairs -> the mean of each 200 ms window with anything in it */
function windows(c, pairs) {
  const w = new Map();
  for (const [t, v] of pairs) { if (t < c.t0 + SETTLE) continue; const k = Math.floor((t - c.t0 - SETTLE) / WIN); (w.get(k) ?? w.set(k, []).get(k)).push(v); }
  return [...w].sort((a, b) => a[0] - b[0]).map(([, v]) => mean(v));
}
function keyWindows(c, f, from = c.keys) {
  const x = from.slice(Math.round(SETTLE / 1000 * FIELD_HZ)), n = 60, out = [];
  for (let i = 0; i + n <= x.length; i += n) out.push(f(x.slice(i, i + n)));
  return out;
}
/* some radio channels are always stronger than others: each one's usual offset, so hopping isn't taken for the hand */
function channelOffsets(caps) {
  const per = new Map();
  for (const c of caps) {
    if (c.ble.length < 40) continue;
    const m = mean(c.ble.map(p => strength(p[1]))), by = new Map();
    for (const p of c.ble) (by.get(p[3]) ?? by.set(p[3], []).get(p[3])).push(strength(p[1]) - m);
    for (const [ch, v] of by) (per.get(ch) ?? per.set(ch, []).get(ch)).push(mean(v));
  }
  return new Map([...per].map(([ch, v]) => [ch, quantile(v, 0.5)]));
}
/* every signal there is in these captures: name -> capture -> its windows */
function signals(caps) {
  const s = {}, src = caps[0].source;
  if (['SEND', 'HUM', 'KEYS', 'KEYS LONG'].includes(src)) {
    const amp = h => mean(caps.filter(c => c.keys.length >= 200).map(c => mean(keyWindows(c, x => swing(x, h)))).concat(0)), mains = amp(60) >= amp(50) ? 60 : 50;
    if (src === 'SEND') s.sent = c => keyWindows(c, mean, c.sent);               // (60 rounds: an even number, so the slots' offsets cancel)
    s[`hum ${mains} Hz`] = c => keyWindows(c, x => swing(x, mains));
    s.level = c => keyWindows(c, mean);
  }
  if (src === 'PHONE' || src === 'DISTANCE') {
    const off = channelOffsets(caps);
    s.strength = c => windows(c, c.ble.map(p => [p[0], strength(p[1])]));
    s['radio word 1'] = c => windows(c, c.ble.map(p => [p[0], p[2]]));            // (kept beside it: which word follows the hand is not known yet)
    s['strength, channels evened'] = c => windows(c, c.ble.map(p => [p[0], strength(p[1]) - (off.get(p[3]) ?? 0)]));
    s['strength, best of each window'] = c => { const w = new Map(); for (const p of c.ble) { if (p[0] < c.t0 + SETTLE) continue; const k = Math.floor((p[0] - c.t0) / WIN); w.set(k, Math.max(w.get(k) ?? -99, strength(p[1]))); } return [...w.values()]; };
  }
  if (src === 'ROOM') for (const n of [...new Set(caps.flatMap(c => c.wifi.map(p => p[1])))].sort()) s[`network ${n}`] = c => windows(c, c.wifi.filter(p => p[1] === n).map(p => [p[0], p[2]]));
  return s;
}
const ranks = a => { const o = a.map((v, i) => [v, i]).sort((x, y) => x[0] - y[0]), out = []; o.forEach(([, i], k) => { out[i] = k; }); return out; };
export const spearman = (x, y) => { const a = ranks(x), b = ranks(y), n = x.length; return n < 3 ? NaN : 1 - 6 * a.reduce((s, v, i) => s + (v - b[i]) ** 2, 0) / (n * (n * n - 1)); };

/* one signal against distance, from each capture's { distance, m, s }: its mean and how far one 0.2 s reading strays in it.
 * noise: that, and how far captures of the same distance lie apart. Only what a hand does IN THE AIR counts for playing:
 * air_steps is how many readings two noises apart fit between 2 cm (or the nearest there is) and the farthest it is felt;
 * touch is what resting on it adds, told apart so that it can't pass for reach, as it did in 0.0.1. reach: the farthest distance
 * told from nothing near by three noises, with every nearer one told too */
export function judge(list) {
  const rows = new Map();
  for (const c of list) if (c.distance !== MOVE) (rows.get(c.distance) ?? rows.set(c.distance, []).get(c.distance)).push(c);
  const table = [...rows].map(([d, v]) => ({ distance: d, mean: mean(v.map(x => x.m)), within: Math.sqrt(mean(v.map(x => x.s ** 2))), between: v.length > 1 ? sd(v.map(x => x.m)) : null, captures: v.length })).sort((a, b) => a.distance - b.distance);
  const none = table.find(x => x.distance === NONE), air = table.filter(x => x.distance > 0 && x.distance < MOVE), touch = table.find(x => x.distance === 0), rep = table.filter(x => x.between !== null).map(x => x.between);
  const within = Math.sqrt(mean(table.map(x => x.within ** 2))), between = rep.length ? Math.sqrt(mean(rep.map(x => x * x))) : null, noise = Math.max(Math.hypot(within, between ?? 0), 0.003);
  let reach = null; const felt = [];
  if (none) for (const x of air) { if (Math.abs(x.mean - none.mean) <= 3 * noise) break; felt.push(x); reach = x.distance; }
  /* on past the reach by one distance: the last bit of the slope */
  const run = none && felt.length ? air.slice(0, felt.length + 1) : [], order = spearman(run.map(x => x.distance), run.map(x => x.mean));
  const steady = run.length >= 3 ? Math.abs(order) >= 0.7 : run.length === 2, steps = steady ? Math.abs(run[0].mean - none.mean) / (2 * noise) : 0;
  return { table: table.map(x => ({ distance: x.distance === NONE ? 'nothing near' : x.distance, mean: r(x.mean, 3), within: r(x.within, 3), between: r(x.between ?? NaN, 3), captures: x.captures })),
    noise: r(noise, 4), repeats: rep.length, order: r(order), air_steps: r(steps, 1), touch_steps: touch && air.length ? r(Math.abs(touch.mean - air[0].mean) / (2 * noise), 1) : null, reach, distances: air.length, baseline: !!none };
}
export const verdict = j => (j.distances < 3 || !j.baseline ? 'not enough distances yet (three or more in the air, and one with nothing near)'
  : j.air_steps >= 24 && j.reach >= 15 ? 'could play a melody' : j.air_steps >= 8 ? 'good for a slow sweep, or a few wide notes' : j.air_steps >= 3 ? 'enough for a swell or an on and off' : 'no use in the air')
  + (j.distances >= 3 && !j.repeats ? ' (each distance recorded once: repeat some, or drift can pass for the hand)' : '');
const perCapture = (caps, f) => caps.flatMap(c => { const w = f(c); return w.length >= 3 ? [{ distance: c.distance, m: mean(w), s: sd(w) }] : []; });

export function wand(caps) {
  const p = caps.flatMap(c => c.wand), t = [], numbers = [];
  let missed = 0, sent = 0;
  for (const c of caps) for (let i = 1; i < c.wand.length; i++) { t.push(c.wand[i][0] - c.wand[i - 1][0]); const d = c.wand[i][4] - c.wand[i - 1][4] & 16383; if (d < 1000) { sent += d; missed += Math.max(0, d - 1); } }
  const still = caps.filter(c => c.distance !== MOVE).flatMap(c => { const w = []; for (let i = 0; i + 10 <= c.wand.length; i += 10) w.push(sd(c.wand.slice(i, i + 10).map(x => x[1]))); return w; });
  const rtt = p.map(x => x[5]).filter(x => x > 0), secs = caps.reduce((s, c) => s + c.seconds, 0);
  return p.length < 10 ? null : { poses_a_second: r(p.length / secs, 1), missed_percent: r(100 * missed / Math.max(sent, 1), 1), gap_ms: { half: r(quantile(t, 0.5), 0), p95: r(quantile(t, 0.95), 0), longest: r(Math.max(...t), 0) },
    round_trip_ms: rtt.length ? { half: r(quantile(rtt, 0.5), 0), p95: r(quantile(rtt, 0.95), 0) } : null, tilt_noise_degrees: r(quantile(still, 0.5), 3), tilt_noise_semitones: r(quantile(still, 0.5) / 105 * 24, 3) };
}
export function radio(caps) {
  const gaps = caps.flatMap(c => c.ble.slice(1).map((p, i) => p[0] - c.ble[i][0])), n = caps.reduce((s, c) => s + c.ble.length, 0), secs = caps.reduce((s, c) => s + c.seconds, 0);
  return n < 10 ? null : { packets_a_second: r(n / secs, 1), longest_gap_ms: Math.max(...gaps), channels: new Set(caps.flatMap(c => c.ble.map(p => p[3]))).size };
}

/* everything about a session */
export function analyze(frames) {
  const all = captures(frames), out = { captures: all.length, seconds: r(all.reduce((s, c) => s + c.seconds, 0), 1), sources: {} };
  for (const src of [...new Set(all.map(c => c.source))]) {
    const caps = all.filter(c => c.source === src), sig = signals(caps), o = out.sources[src] = { captures: caps.length, power: [...new Set(caps.map(c => (c.usb_power ? 'USB' : 'battery')))].join(' and '), lost: caps.reduce((s, c) => s + c.lost, 0) };
    o.signals = Object.fromEntries(Object.entries(sig).map(([k, f]) => { const j = judge(perCapture(caps, f)); return [k, { ...j, verdict: verdict(j) }]; }));
    const best = Object.entries(o.signals).sort((a, b) => b[1].air_steps - a[1].air_steps)[0];
    if (best) o.best = best[0];
    if (src === 'TILT' || src === 'DISTANCE') o.wand = wand(caps);
    if (src === 'PHONE' || src === 'TILT' || src === 'DISTANCE') o.radio = radio(caps);
    if (o.power.includes('and')) o.warning = 'USB and battery captures are mixed: the FM-1\'s ground differs between them, so compare them apart.';
  }
  return out;
}
export const lines = (name, j) => [`${name}: ${verdict(j)}. ${j.air_steps} steps in the air${j.touch_steps === null ? '' : `, ${j.touch_steps} more on touching`}; felt to ${j.reach === null ? 'nowhere' : `${j.reach} cm`}; one reading's noise ${j.noise}.`,
  '  ' + j.table.map(x => `${typeof x.distance === 'number' ? `${x.distance} cm` : x.distance} ${x.mean}${x.within !== null ? ` ±${x.within}` : ''}${x.captures > 1 ? ` (x${x.captures}, ${x.between} apart)` : ''}`).join(' | ')];
/* the captures the FM-1 kept on battery: sums only -> a report */
export function keptReport(kept) {
  const L = [];
  for (const src of [...new Set(kept.map(k => k.source))]) {
    const v = kept.filter(k => k.source === src), mv = v.map(k => k.battery_mv).filter(Boolean);
    L.push('', `## ${src}: ${v.length} captures the FM-1 kept, on ${[...new Set(v.map(k => (k.usb_power ? 'USB' : 'battery')))].join(' and ')}${mv.length ? `, ${(mean(mv) / 1000).toFixed(2)} V` : ''}`);
    for (const k of src === 'SEND' ? ['sent', 'hum', 'level'] : ['hum', 'level']) L.push(...lines(k, judge(v.map(x => ({ distance: x.distance, m: x[k].mean, s: x[k].sd })))));
  }
  return L.join('\n').trim();
}
export function report(a) {
  const L = [`${a.captures} captures, ${a.seconds} s.`];
  for (const [src, o] of Object.entries(a.sources)) {
    L.push('', `## ${src}: ${o.captures} captures on ${o.power}${o.lost ? `, ${o.lost} readings lost` : ''}`);
    if (o.warning) L.push(o.warning);
    for (const [k, j] of Object.entries(o.signals)) {
      L.push(...lines(`${k}${k === o.best && j.air_steps ? ' (the best here)' : ''}`, j));
    }
    if (o.wand) L.push(`Wand: ${o.wand.poses_a_second} poses a second, ${o.wand.missed_percent}% missed, gaps ${o.wand.gap_ms.half} ms usual, ${o.wand.gap_ms.p95} ms at the 95th, ${o.wand.gap_ms.longest} ms longest. There and back ${o.wand.round_trip_ms ? `${o.wand.round_trip_ms.half} ms, ${o.wand.round_trip_ms.p95} ms at the 95th` : 'not measured'}. Held still, tilt strays ${o.wand.tilt_noise_degrees}°, ${o.wand.tilt_noise_semitones} semitones over two octaves.`);
    if (o.radio) L.push(`Radio: ${o.radio.packets_a_second} packets a second on ${o.radio.channels} channels, longest gap ${o.radio.longest_gap_ms} ms.`);
  }
  return L.join('\n');
}
/* a capture's readings, thinned to at most max points */
export function series(c, what, max = 200) {
  const s = what === 'sent' ? c.sent.map((v, i) => [Math.round(i / FIELD_HZ * 1000), +v.toFixed(2)]) : what === 'keys' ? c.keys.map((v, i) => [Math.round(i / FIELD_HZ * 1000), +v.toFixed(2)]) : what === 'strength' ? c.ble.map(p => [p[0] - c.t0, strength(p[1]), p[3]]) : what === 'wifi' ? c.wifi.map(p => [p[0] - c.t0, p[1], p[2]]) : c.wand.map(p => [p[0] - c.t0, ...p.slice(1)]);
  const k = Math.ceil(s.length / max);
  return s.filter((_, i) => i % k === 0);
}
