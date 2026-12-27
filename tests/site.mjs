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
for (const path of ['', 'manual/', 'install/', 'emu/', 'phone/', 'wand.html']) {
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
for (const u of seen) { const r = await fetch(u); assert(r.ok, `${u}: ${r.status}`); }
/* the emulator: listen at the audio's end */
const p = await b.newPage({ viewport: { width: 1280, height: 1050 } }); p.on('pageerror', e => errors.push(`emu: ${e.message}`));
await p.addInitScript(() => { const c = AudioNode.prototype.connect; AudioNode.prototype.connect = function (d, ...r) { if (d === this.context.destination) { const a = this.context.createAnalyser(); a.fftSize = 8192; window.__a = a; c.call(this, a); } return c.call(this, d, ...r); }; });
await p.goto(at + 'emu/'); await p.click('.off'); await p.waitForTimeout(1500);
const hear = () => p.evaluate(() => { const a = window.__a, t = new Float32Array(8192); a.getFloatTimeDomainData(t); let e = 0; for (const x of t) e += x * x; const c = []; for (let k = 40; k < 800; k++) { let s = 0; for (let i = 0; i < 4096; i++) s += t[i] * t[i + k]; c[k] = s; } const best = Math.max(...c.slice(40)); let lag = 0; for (let k = 41; k < 799 && !lag; k++) if (c[k] > best * .85 && c[k] >= c[k - 1] && c[k] >= c[k + 1]) lag = k;   /* the first strong peak: a period, not two */ return { rms: Math.sqrt(e / 8192), hz: a.context.sampleRate / lag }; });
await p.evaluate(() => document.getElementById('air').scrollIntoView({ block: 'end' })); const box = await (await p.$('#air')).boundingBox(), go = async y => { await p.mouse.move(box.x + box.width / 2, box.y + 24 + (1 - y) * (box.height - 90)); await p.waitForTimeout(900); };
const say = [];
for (const [m, name] of [[0, 'Wand'], [1, 'Hand'], [2, 'Mini']]) {
  await p.click(`.ways button[data-m="${m}"]`); await p.waitForTimeout(m === 2 ? 3500 : 900);
  await go(.2); await p.mouse.down(); await go(.21); const lo = await hear(); await go(.8); const hi = await hear();
  if (pics) await p.screenshot({ path: `${pics}/emu-${name}.png` });
  await p.mouse.up(); await p.waitForTimeout(4500); const off = await hear();
  say.push(`${name}: ${lo.hz.toFixed(0)} to ${hi.hz.toFixed(0)} Hz, ${lo.rms.toFixed(3)} and ${hi.rms.toFixed(3)} loud, let go ${off.rms.toFixed(4)}`);
  assert(lo.rms > .01 && hi.rms > .01 && hi.hz > lo.hz * 1.15 && off.rms < lo.rms / 4, say.at(-1));
}
await p.focus('#air'); await p.keyboard.press('Space'); await p.keyboard.press('ArrowUp'); await p.waitForTimeout(300); assert.equal(await p.getAttribute('#holdBtn', 'aria-pressed'), 'true');
assert.deepEqual(errors, []); console.log('ok the site: ' + say.join('; ')); await b.close();
