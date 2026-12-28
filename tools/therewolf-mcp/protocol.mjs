// SPDX-License-Identifier: MPL-2.0
// ThereWolf's frames over USB (docs/PROTOCOL.md; the firmware's side: app/app.c stream, app_sysex).
export const SOURCES = ['SEND', 'HUM', 'PHONE', 'ROOM', 'TILT', 'DISTANCE', 'TWO ROWS'];
export const DISTANCES = [0, 2, 5, 10, 15, 20, 30, 40, 60, 80, 100, 120], NONE = 127, MOVE = 126;
export const frame = (...b) => [0xF0, 0x7D, 0x54, 0x57, ...b, 0xF7];
export const set = (p, v) => frame(0x02, p, v & 127, v >> 7 & 127);
/* a 0x45 frame: one capture's sums, kept while no computer listened -> { i, of, ... }, or { of } when there is none */
export function decodeKept(d) {
  const g = (a, n) => { let v = 0; for (let k = n - 1; k >= 0; k--) v = v << 7 | d[a + k]; return v; }, f = a => (g(a, 3) - 1048576) / 500;
  if (d.length < 20) return { of: d[6] };
  const o = { i: d[5], of: d[6], source: SOURCES[d[7]], distance: d[8], usb_power: !!d[9], windows: g(10, 2), mark: g(12, 2), battery_mv: g(14, 2) * 4 };
  ['hum', 'sent', 'level'].forEach((k, n) => { o[k] = { mean: f(16 + 6 * n), sd: f(19 + 6 * n) / 10 }; });
  return o;
}
export const isOurs = d => d.length > 5 && d[0] === 0xF0 && d[1] === 0x7D && d[2] === 0x54 && d[3] === 0x57 && d[d.length - 1] === 0xF7;
/* strength from the radio's word: relative, more is nearer (its gain table is not known) */
export const strength = w => 127 - ((w & 63) + (w >> 8 & 63));

/* a 0x40 frame -> { t, ... }, or null when it is cut short */
export function decode(d) {
  let i = 5; const end = d.length - 1;
  const g1 = () => { if (i >= end) throw 0; return d[i++]; }, g2 = () => g1() | g1() << 7, g3 = () => g2() | g1() << 14;
  const list = f => Array.from({ length: g1() }, f);
  try {
    const seq = g1(), t = g3() + g2() * 2 ** 21, fl = g1();
    const f = { t, seq, mode: fl & 1 ? 'WAND' : 'HAND', capturing: !!(fl & 2), countdown: !!(fl & 4), usb_power: !!(fl & 8), linked: !!(fl & 16), listening: !!(fl & 32), tone: !!(fl & 64),
      source: SOURCES[g1()], distance: g1(), mark: g2(), battery_mv: g2() * 4, pos: g2() / 16383, lost: g1() };
    f.keys = list(() => [g2(), g2() - 8192]);                       // (a round of the antenna: 11 readings summed; those while sending less the others)
    f.ble = list(() => { const age = g1(), w2 = g3(), w1 = g3(), ch = g1(); return [t - age, w2, w1, ch]; });
    f.wifi = list(() => { const age = g1(), n = g1(); return [t - age, n, -g1()]; });
    f.wand = list(() => { const age = g1(); return [t - age, +(g2() / 16383 * 180 - 90).toFixed(3), +(g2() / 16383 * 360 - 180).toFixed(3), g2() / 100, g2(), g2() / 10]; });
    const th = g1();
    f.thumb = { on: !!(th & 1), x: g2() / 16383, y: g2() / 16383 }; f.face_down = !!(th & 2);
    return i === end ? f : null;
  } catch (_) { return null; }
}
