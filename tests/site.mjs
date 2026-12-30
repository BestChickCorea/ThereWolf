// SPDX-License-Identifier: MPL-2.0
// The site in a real Chrome: every page opens and every local link leads somewhere; the emulator plays in all three ways.
//   PLAYWRIGHT_FROM=.../x.js CHROME=... node tests/site.mjs http://localhost:8790/ [pictures' folder]
import { createRequire } from 'node:module';
import assert from 'node:assert/strict';
const { chromium } = createRequire(process.env.PLAYWRIGHT_FROM ?? import.meta.url)('playwright');
const at = process.argv[2], pics = process.argv[3];
const b = await chromium.launch({ executablePath: process.env.CHROME, args: ['--no-sandbox', '--autoplay-policy=no-user-gesture-required'] });
const errors = [];
const open = async (path, o = {}) => { const p = await b.newPage({ viewport: { width: 1280, height: 900 }, ...o }); p.on('pageerror', e => errors.push(`${path}: ${e.message}`)); p.on('response', r => { if (r.status() >= 400 && !r.url().endsWith('favicon.ico')) errors.push(`${path}: ${r.status()} ${r.url()}`); }); await p.goto(at + path); await p.waitForTimeout(400); return p; };
const seen = new Set();
for (const path of ['', 'manual/', 'install/', 'emu/', 'phone/', 'shapes/', 'controls/']) {
  const p = await open(path);
  for (const u of await p.$$eval('a[href]', a => a.map(x => x.href))) if (u.startsWith(at)) seen.add(u.split('#')[0]);
  const broken = await p.$$eval('a[href^="#"]', a => a.map(x => x.getAttribute('href').slice(1)).filter(i => i && !document.getElementById(i))); assert.deepEqual(broken, [], path);
  if (pics) await p.screenshot({ path: `${pics}/site-${path.replace(/\W/g, '') || 'home'}.png`, fullPage: path === '' });
  await p.close();
  for (const scheme of ['dark', 'light']) {
    const m = await open(path, { viewport: { width: 390, height: 844 }, colorScheme: scheme });
    const over = await m.evaluate(() => document.documentElement.scrollWidth - innerWidth); assert(over <= 0, `${path} is ${over} px too wide on a phone`);
    if (pics && scheme === 'dark') await m.screenshot({ path: `${pics}/phone-${path.replace(/\W/g, '') || 'home'}.png`, fullPage: path === '' });
    await m.close();
  }
}
for (const u of seen) { const r = await fetch(u); await r.arrayBuffer(); /* (left unread, it can crash Node 22) */ assert(r.ok, `${u}: ${r.status}`); }
/* the emulator: listen at the audio's end */
const p = await b.newPage({ viewport: { width: 1280, height: 1050 } }); p.on('pageerror', e => errors.push(`emu: ${e.message}`));
await p.addInitScript(() => { const c = AudioNode.prototype.connect; AudioNode.prototype.connect = function (d, ...r) { if (d === this.context.destination) { const a = this.context.createAnalyser(); a.fftSize = 8192; window.__a = a; c.call(this, a); } return c.call(this, d, ...r); }; });
await p.goto(at + 'emu/'); await p.click('.off'); await p.waitForTimeout(1500);
const hear = () => p.evaluate(() => { const a = window.__a, t = new Float32Array(8192); a.getFloatTimeDomainData(t); let e = 0; for (const x of t) e += x * x; const c = []; for (let k = 40; k < 800; k++) { let s = 0; for (let i = 0; i < 4096; i++) s += t[i] * t[i + k]; c[k] = s; } const best = Math.max(...c.slice(40)); let lag = 0; for (let k = 41; k < 799 && !lag; k++) if (c[k] > best * .85 && c[k] >= c[k - 1] && c[k] >= c[k + 1]) lag = k;   /* the first strong peak: a period, not two */ return { rms: Math.sqrt(e / 8192), hz: a.context.sampleRate / lag }; });
await p.evaluate(() => document.getElementById('air').scrollIntoView({ block: 'end' })); let box = await (await p.$('#air')).boundingBox(); const go = async y => { await p.mouse.move(box.x + box.width / 2, box.y + 24 + (1 - y) * (box.height - 90)); await p.waitForTimeout(900); };
const say = [];
for (const [m, name] of [[0, 'Wand'], [1, 'Hand'], [2, 'Mini']]) {
  await p.click(`.ways button[data-m="${m}"]`); await p.waitForTimeout(m === 2 ? 3500 : 900);
  await go(.2); await p.mouse.down(); await go(.21); const lo = await hear(); await go(.8); const hi = await hear();
  if (pics) await p.screenshot({ path: `${pics}/emu-${name}.png` });
  await p.mouse.up(); await p.waitForTimeout(4500); const off = await hear();
  say.push(`${name}: ${lo.hz.toFixed(0)} to ${hi.hz.toFixed(0)} Hz, ${lo.rms.toFixed(3)} and ${hi.rms.toFixed(3)} loud, let go ${off.rms.toFixed(4)}`);
  assert(lo.rms > .01 && hi.rms > .01 && hi.hz > lo.hz * 1.15 && off.rms < lo.rms / 4, say.at(-1));
}
/* SLIDE: MINI, HOME, knob 4 one step: a finger drawn along the keys, the left end to the middle and on to the right, where it goes silent; then back to the hover */
{ const k4 = n => p.evaluate(n => [...document.querySelectorAll('.knob')].find(x => /KNOB 4/i.test(x.getAttribute('aria-label') ?? '')).dispatchEvent(new WheelEvent('wheel', { deltaY: -n, cancelable: true })), n);
  const to = async (x, ms) => { await p.mouse.move(box.x + box.width * x, box.y + box.height - 66, { steps: 12 }); await p.waitForTimeout(ms); };
  await k4(1); await p.waitForTimeout(4500); assert.match(await p.textContent('#airSay'), /sideways/); await to(.06, 100); await p.mouse.down(); await to(.07, 1200); const l = await hear(); await to(.56, 1500); const r = await hear(); if (pics) await p.screenshot({ path: `${pics}/emu-Slide.png` });
  await to(.97, 4500); const e = await hear(); await p.mouse.up(); say.push(`SLIDE: ${l.hz.toFixed(0)} to ${r.hz.toFixed(0)} Hz, the right end ${e.rms.toFixed(4)}`); assert(l.rms > .01 && r.rms > .01 && r.hz > l.hz * 1.8 && e.rms < l.rms / 4, say.at(-1)); await k4(-1); await p.waitForTimeout(500); }
/* CHOIR: MOON CHOIR, one key pressed and let go; silent until the hand comes, and gone after it */
await p.click('.ways button[data-m="1"]'); await p.waitForTimeout(600); await p.mouse.move(5, 5); await p.evaluate(() => document.getElementById('air').scrollIntoView({ block: 'end' })); box = await (await p.$('#air')).boundingBox();
await p.evaluate(() => { const k = [...document.querySelectorAll('.knob')].find(x => /PRESET/i.test(x.getAttribute('aria-label') ?? '')); window.__k = k; }); for (let i = 0; i < 10; i++) { await p.evaluate(() => __k.dispatchEvent(new WheelEvent('wheel', { deltaY: -1, cancelable: true }))); await p.waitForTimeout(80); }
await p.keyboard.down('KeyD'); await p.waitForTimeout(150); await p.keyboard.up('KeyD'); await p.waitForTimeout(400); const c0 = await hear(); await go(.7); await p.mouse.down(); await go(.71); await p.waitForTimeout(900); const c1 = await hear(); if (pics) await p.screenshot({ path: `${pics}/emu-Choir.png` });
/* and its mouth: the hand opened, then nearly closed, sounds different */
const tone = () => p.evaluate(() => { const a = window.__a, f = new Float32Array(a.frequencyBinCount), hz = a.context.sampleRate / a.fftSize; a.getFloatFrequencyData(f); const sum = (l, h) => { let s = 0; for (let i = Math.round(l / hz); i < h / hz; i++) s += 10 ** (f[i] / 10); return s; }; return 10 * Math.log10(sum(1900, 3200) / sum(600, 1300)); });   /* 'ee' over 'ah', dB */
await p.mouse.up(); for (let i = 0; i < 2; i++) await p.click('#sideBtn'); assert.match(await p.textContent('#sideBtn'), /open/); const near = async fx => { await p.mouse.move(box.x + box.width * fx, box.y + 24 + .3 * (box.height - 90)); await p.mouse.down(); await p.waitForTimeout(5000); let s = 0; for (let i = 0; i < 6; i++) { s += await tone() / 6; await p.waitForTimeout(150); } return s; }; const shut = await near(.03); await p.mouse.up(); const wide = await near(.5);
assert(wide > shut + 4, `the hand does not move the vowel: ${shut} and ${wide} dB`); say.push(`its hand from ah to ee: ${shut.toFixed(0)} to ${wide.toFixed(0)} dB`); /* fingers let the notes in; a fist is silent; a pinch holds it with the hand gone, and the next lets go */
await p.mouse.up(); await p.click('#sideBtn'); const eb = n => p.locator('button', { hasText: new RegExp('^' + n) }).first(); const turnK = async (k, n) => p.evaluate(([k, n]) => { const el = [...document.querySelectorAll('.knob')].find(x => new RegExp('KNOB ' + k, 'i').test(x.getAttribute('aria-label') ?? '')); el.dispatchEvent(new WheelEvent('wheel', { deltaY: -n, cancelable: true })); }, [k, n]);
await eb('FX').click(); await p.waitForTimeout(150); for (let i = 0; i < 4; i++) { await eb('HOME').click(); await p.waitForTimeout(150); } await turnK(1, 1); await p.waitForTimeout(100); await turnK(2, 1); await p.waitForTimeout(150);
await p.click('#holdBtn'); const sh = async s => { await p.click(`#shapes button[data-s="${s}"]`); await p.waitForTimeout(3500); return (await hear()).rms; }; const f0 = await sh(1), f2 = await sh(3), f4 = await sh(6); await p.click('#shapes button[data-s="7"]'); await p.waitForTimeout(700); await p.click('#holdBtn'); await p.waitForTimeout(3000); const kept = (await hear()).rms; await p.click('#shapes button[data-s="7"]').catch(() => {});
if (pics) await p.screenshot({ path: `${pics}/emu-Fingers.png` }); say.push(`fingers: a fist ${f0.toFixed(4)}, two ${f2.toFixed(3)}, open ${f4.toFixed(3)}, pinched and gone ${kept.toFixed(3)}`); assert(f0 < f4 / 5 && f2 > .01 && kept > f4 / 3, say.at(-1));
await p.click('#holdBtn'); await p.waitForTimeout(300); await p.click('#shapes button[data-s="7"]'); await p.waitForTimeout(700); await p.click('#holdBtn');
await p.waitForTimeout(7000); const c2 = await hear();
say.push(`CHOIR: ${c0.rms.toFixed(4)} with no hand, ${c1.rms.toFixed(3)} with, ${c2.rms.toFixed(4)} after`); assert(c0.rms < .003 && c1.rms > .03 && c2.rms < c1.rms / 5, say.at(-1));
await p.evaluate(() => { for (let i = 0; i < 10; i++) __k.dispatchEvent(new WheelEvent('wheel', { deltaY: 1, cancelable: true })); }); await p.waitForTimeout(300);
/* SEQ held: the drums play with no hand at all; held again, they stop. A tap does neither */
const holdB = async n => { const q = await eb(n).boundingBox(); await p.mouse.move(q.x + 20, q.y + 12); await p.mouse.down(); await p.waitForTimeout(900); await p.mouse.up(); await p.waitForTimeout(150); }; await p.waitForTimeout(3000); await eb('SEQ').click(); await p.waitForTimeout(1200); assert((await hear()).rms < .003, 'a tap on SEQ starts the drums'); await holdB('SEQ'); let beat = 0; for (let i = 0; i < 20; i++) { await p.waitForTimeout(110); beat = Math.max(beat, (await hear()).rms); } await p.click('.ways button[data-m="0"]'); await p.waitForTimeout(600); await p.click('#holdBtn'); await p.waitForTimeout(700); await p.click('#shakeBtn'); await p.waitForTimeout(500); assert.match(await p.textContent('#saidText'), /SHAKE \d/, 'the shake button'); await p.click('#holdBtn'); await holdB('SEQ'); await p.waitForTimeout(3500); const still = (await hear()).rms;
say.push(`drums: ${beat.toFixed(3)}, stopped ${still.toFixed(4)}`); assert(beat > .03 && still < .003, say.at(-1));
/* PAINT: LFO, then EDIT three times: the drawing pad opens; a jagged wave drawn with the mouse is heard while it is drawn, brighter than a hill, with no hand; elsewhere the pad is gone */
{ await p.click('.ways button[data-m="0"]'); await p.waitForTimeout(400); if (await p.getAttribute('#holdBtn', 'aria-pressed') === 'true') await p.click('#holdBtn'); await p.evaluate(() => { for (let i = 0; i < 21; i++) __k.dispatchEvent(new WheelEvent('wheel', { deltaY: 1, cancelable: true })); }); await p.waitForTimeout(3500); await eb('LFO').click(); await p.waitForTimeout(150); for (let i = 0; i < 3; i++) { await eb('EDIT').click(); await p.waitForTimeout(150); } await p.waitForSelector('#paint', { state: 'visible' });
  await p.evaluate(() => document.getElementById('paint').scrollIntoView({ block: 'center' })); const c = await (await p.$('#paint')).boundingBox(), X = u => c.x + c.width * (.06 + .88 * u), Y = v => c.y + c.height * (.16 + .7 * (1 - v)), top = () => p.evaluate(() => { const a = window.__a, f = new Float32Array(a.frequencyBinCount), hz = a.context.sampleRate / a.fftSize; a.smoothingTimeConstant = 0; a.getFloatFrequencyData(f); a.smoothingTimeConstant = .8; const s = (l, h) => { let t = 0; for (let i = Math.round(l / hz); i < h / hz; i++) t += 10 ** (f[i] / 10); return t; }; let f0 = 0, m = -999; for (let i = Math.round(60 / hz); i < 700 / hz; i++) if (f[i] > m) m = f[i], f0 = i * hz; return { f0, b: 10 * Math.log10(s(1.6 * f0, 8000) / s(50, 1.4 * f0)) }; });
  const stroke = async f => { await p.mouse.move(X(0), Y(f(0))); await p.mouse.down(); for (let i = 0; i <= 32; i++) { await p.mouse.move(X(i / 32), Y(f(i / 32))); await p.waitForTimeout(15); } await p.waitForTimeout(900); const h = await hear(), b = await top(); if (pics) await p.screenshot({ path: `${pics}/emu-Paint${f.name}.png` }); await p.mouse.up(); await p.waitForTimeout(3000); return { rms: h.rms, hz: b.f0, b: b.b }; };
  const hill = await stroke(function hill(t) { return .5 + .45 * Math.sin(2 * Math.PI * t); }), saws = await stroke(function saws(t) { return t * 4 % 1; }), gone = (await hear()).rms; say.push(`PAINT: a hill ${hill.rms.toFixed(3)}, ${hill.b.toFixed(0)} dB bright; at ${hill.hz.toFixed(0)} Hz; four teeth ${saws.rms.toFixed(3)}, ${saws.b.toFixed(0)} dB; let go ${gone.toFixed(4)}`); assert(hill.rms > .02 && saws.rms > .02 && saws.b > hill.b + 10 && gone < .004, say.at(-1));
  await eb('FX').click(); await p.waitForTimeout(400); assert(await p.isHidden('#paint'), 'the pad stays'); }
/* MIDI OUT: GLO twice, knob 1: notes go on and off, and nothing is left */
await p.evaluate(() => { window.__midi = []; }); for (let i = 0; i < 2; i++) { await eb('GLO').click(); await p.waitForTimeout(150); } await turnK(1, 1); await p.waitForTimeout(400); await p.click('.ways button[data-m="0"]'); await p.waitForTimeout(500); await p.evaluate(() => document.getElementById('air').scrollIntoView({ block: 'end' })); box = await (await p.$('#air')).boundingBox();
if (await p.getAttribute('#holdBtn', 'aria-pressed') === 'true') await p.click('#holdBtn'); await go(.3); await p.mouse.down(); await go(.31); await go(.7); if (pics) await p.screenshot({ path: `${pics}/emu-Midi.png` }); await p.mouse.up(); await p.waitForTimeout(2500); const md = await p.evaluate(() => { const on = new Set(); let n = 0, odd = 0; for (const [s, a] of __midi) { if (s >> 4 === 9) { n++; odd += on.has(a); on.add(a); } else if (s >> 4 === 8) odd += !on.delete(a); } return { n, odd, on: on.size, all: __midi.length }; });
say.push(`MIDI OUT: ${md.n} notes, ${md.all} messages`); assert(md.n > 1 && !md.odd && !md.on, JSON.stringify(md)); await turnK(1, -1); await p.waitForTimeout(200);
await p.focus('#air'); await p.keyboard.press('Space'); await p.keyboard.press('ArrowUp'); await p.waitForTimeout(300); assert.equal(await p.getAttribute('#holdBtn', 'aria-pressed'), 'true');
assert.deepEqual(errors, []); console.log('ok the site: ' + say.join('; ')); await b.close();
