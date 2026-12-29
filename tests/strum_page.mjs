// SPDX-License-Identifier: MPL-2.0
// STRUM in a real browser: the emulator's strings and chords, heard; its controls; and how the phone's page lays them out.
//   PLAYWRIGHT_FROM=.../x.js CHROME=... node tests/strum_page.mjs http://localhost:8790/ [pictures' folder]
import { createRequire } from 'node:module';
import assert from 'node:assert/strict';
const { chromium } = createRequire(process.env.PLAYWRIGHT_FROM ?? import.meta.url)('playwright'), [, , at, pics] = process.argv;
const b = await chromium.launch({ executablePath: process.env.CHROME, args: ['--no-sandbox', '--autoplay-policy=no-user-gesture-required'] }), errors = [], T0 = setTimeout(() => { console.log('TIMED OUT'); process.exit(1); }, 120000);
const until = async (what, f, ms = 15000) => { const t = Date.now(); for (;;) { const v = await f(); if (v) return v; assert(Date.now() - t < ms, what); await new Promise(r => setTimeout(r, 50)); } };
async function emulator() {
  const p = await b.newPage({ viewport: { width: 1240, height: 1000 } }); p.on('pageerror', e => errors.push('emu: ' + e.message));
  await p.addInitScript(() => { const c = AudioNode.prototype.connect; AudioNode.prototype.connect = function (d, ...r) { if (d === this.context.destination) { const a = this.context.createAnalyser(); a.fftSize = 8192; window.__a = a; c.call(this, a); } return c.call(this, d, ...r); }; });
  await p.goto(at + 'emu/'); await p.locator('.tc button', { hasText: 'Turn the synth on' }).click(); const hear = () => p.evaluate(() => { const t = new Float32Array(8192); window.__a.getFloatTimeDomainData(t); return Math.sqrt(t.reduce((s, x) => s + x * x, 0) / 8192); });
  const ctl = name => p.locator('.tc .c', { has: p.locator('label', { hasText: new RegExp(`^${name}$`) }) }).first();
  await until('the controls do not answer', () => p.locator('.tc .state', { hasText: 'Connected' }).count()); assert(await p.locator('#strumBox').isHidden(), 'strings with STRUM off');
  await p.getByLabel('Built-in sound').selectOption({ label: 'Harp run' }); await p.locator('#strumBox').waitFor({ state: 'visible' }); await p.waitForTimeout(600);
  const names = () => p.$$eval('#strum .chords button', l => l.map(x => x.textContent)), now = () => p.$$eval('#strum .chords button', l => l.findIndex(x => x.getAttribute('aria-pressed') === 'true') + 1);
  assert.deepEqual((await names()).slice(0, 5), ['Am', 'F', 'C', 'G', '·']); assert.equal(await now(), 1); const quiet = await hear();
  const cv = p.locator('#strum canvas'); await cv.scrollIntoViewIfNeeded(); const r = await cv.boundingBox(), go = async (x, steps) => p.mouse.move(r.x + r.width * x, r.y + r.height / 2, { steps });
  await go(.02, 1); await p.mouse.down(); await go(.98, 30); await p.waitForTimeout(150); const loud = await hear(); if (pics) await p.screenshot({ path: `${pics}/strum-emu.png` }); await p.mouse.up();
  assert(quiet < .003 && loud > .02, `${quiet.toFixed(4)} before, ${loud.toFixed(3)} strummed`); assert.equal(await now(), 1, 'the first strum plays the first chord');
  await go(.02, 1); await p.mouse.down(); await go(.98, 30); await go(.02, 30); await p.mouse.up(); await until('there and back again is not two chords on', async () => await now() === 3, 3000);
  await p.locator('#strum .chords button').nth(3).click(); await until('a chord is not chosen', async () => await now() === 4, 3000); await p.locator('#strumBtn').click(); await p.waitForTimeout(700); assert.equal(await now(), 4, 'the chord chosen is the one strummed'); await p.locator('#strumBtn').click(); await until('the button does not strum', async () => await now() === 1, 3000);
  /* the controls: a ready song changed is one of yours; a song's list; sixteen strings */
  assert.equal(await ctl('Root').locator('select').evaluate(s => s.selectedOptions[0].textContent), 'A'); await ctl('Kind').locator('select').selectOption({ label: 'Minor 9' }); await until('it does not become yours', async () => await ctl('Song').locator('select').evaluate(s => s.selectedOptions[0].textContent) === 'Yours 1'); await until('Am9', async () => (await names())[0] === 'Am9', 3000);
  assert.equal(await ctl('Song').locator('option').count(), 22); await ctl('Strum').locator('select').selectOption({ label: '16 strings' }); await p.waitForTimeout(200); await ctl('Strum').locator('select').selectOption({ index: 0 }); await until('the strings stay', async () => p.locator('#strumBtn').isHidden(), 3000);
  await p.close(); return `HARP RUN: ${quiet.toFixed(4)} before a strum, ${loud.toFixed(3)} after`;
}
async function phone(w, h) {
  const p = await b.newPage({ viewport: { width: w, height: h }, hasTouch: true, isMobile: true }); p.on('pageerror', e => errors.push('phone: ' + e.message)); await p.goto(at + 'phone/');
  await p.evaluate(() => { [[9, 3], [5, 5], [0, 7], [7, 4], [2, 18], [10, 8]].forEach(([r, k], i) => strum.chord(i + 1, r, k)); strumShow(64 + 10); strum.at(2); }); await p.waitForTimeout(200);
  const o = await p.evaluate(() => ({ wide: document.documentElement.scrollWidth - innerWidth, cv: document.querySelector('#strum canvas').getBoundingClientRect().toJSON(), h: innerHeight, cut: [...document.querySelectorAll('#strum .chords button')].filter(x => x.scrollWidth > x.clientWidth + 1).map(x => x.textContent), pad: document.getElementById('pad').hidden }));
  if (pics) await p.screenshot({ path: `${pics}/strum-phone-${w}.png` }); assert(o.wide <= 0 && o.cv.height >= 150 && o.cv.top < o.h - 100 && o.pad, JSON.stringify(o)); assert.deepEqual(o.cut, [], 'a chord name is cut off'); await p.close();
}
const r = await Promise.allSettled([emulator(), phone(390, 844), phone(320, 640)]); for (const x of r) if (x.status === 'rejected') errors.push(x.reason.message);
clearTimeout(T0); await b.close(); if (errors.length) { console.log('FAIL', errors.join('\n')); process.exit(1); } console.log('ok strum in the browser: ' + r[0].value);
