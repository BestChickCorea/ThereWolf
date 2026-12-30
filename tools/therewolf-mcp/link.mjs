// SPDX-License-Identifier: MPL-2.0
// The FM-1 on USB MIDI, or the firmware in the simulator (--sim app/build/host/therewolf_host): one interface for both.
import { spawn } from 'node:child_process';
import { createInterface } from 'node:readline';
import { tmpdir } from 'node:os';
import { frame, isOurs, decode, decodeKept } from './protocol.mjs';

export class Link {
  static async usb() {
    let midi;
    try { const m = await import('@julusian/midi'); midi = m.default ?? m; } catch (e) { throw new Error(`USB MIDI isn't installed: run "npm install" in tools/therewolf-mcp (${e.message}).`); }
    const names = K => { const p = new K(), n = Array.from({ length: p.getPortCount() }, (_, i) => p.getPortName(i)); p.destroy?.(); return n; };
    const ins = names(midi.Input), outs = names(midi.Output), bare = s => s.replace(/\s+\d+$/, '').toLowerCase(), like = s => (/therewolf/i.test(s) ? 0 : /fm-?1|usb-?midi/i.test(s) ? 1 : 9);
    const ports = ins.map((name, i) => ({ name, i, o: outs.indexOf(name) >= 0 ? outs.indexOf(name) : outs.findIndex(o => bare(o) === bare(name)) })).filter(p => p.o >= 0 && like(p.name) < 9 && !/bluetooth/i.test(p.name)).sort((a, b) => like(a.name) - like(b.name));
    for (const p of ports) {
      const input = new midi.Input(), output = new midi.Output(), l = new Link();
      l.write = d => output.sendMessage(d);
      l.shut = () => { try { input.closePort(); output.closePort(); input.destroy?.(); output.destroy?.(); } catch (_) { /* unplugged */ } };
      input.ignoreTypes(false, false, true);
      input.on('message', (_, d) => l.heard(d));
      try { input.openPort(p.i); output.openPort(p.o); if (await l.hello()) return l; } catch (_) { /* the next */ }
      l.close();
    }
    throw new Error(ports.length ? 'An FM-1 is there, but it isn\'t running ThereWolf\'s measuring build (nothing answered). On Windows, close other programs that use its MIDI port.' : 'No FM-1 found on USB. Is it plugged in and switched on?');
  }
  /* the simulator: time passes in wait(), as fast as it can */
  static async sim(path) {
    const l = new Link(), p = spawn(path, ['--serve', tmpdir()], { stdio: ['pipe', 'pipe', 'ignore'] }); let done = null;
    createInterface({ input: p.stdout }).on('line', s => { if (s.startsWith('sx ')) l.heard([...Buffer.from(s.slice(3), 'hex')]); else if (s.startsWith('ok ') && done) { const f = done; done = null; f(); } });
    l.write = d => p.stdin.write(`sx ${Buffer.from(d).toString('hex')}\n`); l.shut = () => p.stdin.end('quit\n');
    l.run = ms => new Promise(r => { done = r; p.stdin.write(`run ${ms}\n`); });
    l.line = t => p.stdin.write(t + '\n');       // (the simulator's own commands: tests)
    l.simulated = true;
    await l.run(900);
    if (!await l.hello()) throw new Error('the simulator did not answer');
    return l;
  }
  constructor() { this.last = null; this.rooms = []; this.frames = 0; this.bad = 0; this.dropped = 0; this.onframe = null; this.version = ''; this.t_frame = 0; }
  heard(d) {
    if (!isOurs(d)) return;
    if (d[4] === 0x40) {
      const f = decode(d);
      if (!f) { this.bad++; return; }
      if (this.last) this.dropped += (f.seq - this.last.seq - 1) & 127;
      this.last = f; this.frames++; this.t_frame = Date.now(); this.onframe?.(f);
    } else if (d[4] === 0x41) this.version = String.fromCharCode(...d.slice(6, -1));
    else if (d[4] === 0x43) this.rooms[d[5]] = { index: d[5], channel: d[6], dbm: -d[7], beacons: d[8] | d[9] << 7, name: String.fromCharCode(...d.slice(10, -1)) };
    else if (d[4] === 0x45) this.kept = decodeKept(d);
    else if (d[4] === 0x44) this.roomsDone = true;
  }
  send(d) { this.write(d); }
  async wait(ms) {
    if (!this.run) return new Promise(r => setTimeout(r, ms));
    for (let k = ms; k > 0; k -= 20) { await this.run(20); if ((this.lapsed = (this.lapsed ?? 0) + 20) >= 2000) { this.lapsed = 0; this.write(frame(1)); } }
  }
  async hello() {
    for (let i = 0; i < 4 && !this.version; i++) { this.write(frame(1)); await this.wait(150); }
    if (this.version && !this.run) { this.timer = setInterval(() => { try { this.write(frame(1)); } catch (_) { /* unplugged */ } }, 2000); this.timer.unref(); }
    return !!this.version;
  }
  /* the captures the FM-1 kept in its own memory */
  async readKept() {
    const out = [];
    for (let i = 0; i < 48; i++) {
      for (let k = 0, j = 0; k < 5; k++) { this.kept = null; this.write(frame(4, i)); while (!this.kept && j++ < 10) await this.wait(20); if (this.kept) break; j = 0; }
      if (!this.kept) throw new Error('The FM-1 stopped answering while its kept captures were read.');
      if (this.kept.i === undefined || i >= this.kept.of) break;
      out.push(this.kept);
    }
    return out;
  }
  get alive() { return this.simulated || Date.now() - this.t_frame < 1500; }
  close() { clearInterval(this.timer); this.shut?.(); }
}
