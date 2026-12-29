// SPDX-License-Identifier: MPL-2.0
// The page of controls: in the emulator, and against a "real" FM-1 over a made-up Web MIDI (the simulator's --serve behind it).
//   PLAYWRIGHT_FROM=.../x.js CHROME=... node tests/controls.mjs http://localhost:8790/ build/serve/build/host/therewolf_host [pictures' folder]
import { createRequire } from 'node:module';
import assert from 'node:assert/strict';
import { Link } from '../tools/therewolf-mcp/link.mjs';
const { chromium } = createRequire(process.env.PLAYWRIGHT_FROM ?? import.meta.url)('playwright'), [, , at, host, pics] = process.argv;
const b = await chromium.launch({ executablePath: process.env.CHROME, args: ['--no-sandbox', '--autoplay-policy=no-user-gesture-required'] }), errors = [], say = [];
const T0 = setTimeout(() => { console.log('TIMED OUT'); process.exit(1); }, 280000);
const open = async (path, w = 1240) => { const p = await b.newPage({ viewport: { width: w, height: 1000 } }); p.setDefaultTimeout(20000); p.on('pageerror', e => errors.push(`${path}: ${e.message}`)); await p.goto(at + path); return p; };
const until = async (what, f, ms = 20000) => { const t = Date.now(); for (;;) { const v = await f(); if (v) return v; assert(Date.now() - t < ms, what); await new Promise(r => setTimeout(r, 60)); } };
const ctl = (p, name) => p.locator('.tc .c', { has: p.locator('label', { hasText: new RegExp(`^${name}$`) }) }).first(), btn = (p, t) => p.locator('.tc button', { hasText: t });
async function emulator() {
  const p = await open('emu/#controls');
  assert(await ctl(p, 'Bright').locator('input').isDisabled()); await btn(p, 'Turn the synth on').click();
  await until('the emulator does not answer', () => p.locator('.tc .state', { hasText: 'Connected' }).count()); await p.waitForTimeout(700);
  const n = await p.locator('.tc .c').count(), off = await p.locator('.tc .c input:disabled, .tc .c select:disabled').count(); assert(n > 105 && !off, `${n} controls, ${off} off`); say.push(`${n} controls`);
  assert.deepEqual(await p.$$eval('.tc .c', l => l.filter(e => !e.querySelector('label').textContent || (e.querySelector('select') ? !e.querySelector('option') : !e.querySelector('output').textContent)).map(e => e.textContent)), [], 'controls with no name, value or choices');
  assert.equal(await p.$$eval('.tc .c', l => l.filter(e => { const r = e.getBoundingClientRect(); return r.height < 40 || getComputedStyle(e).position !== 'static'; }).length), 0, 'a control that does not show');
  /* here to there: the voice, and its controls' names with it */
  await ctl(p, 'Voice').locator('select').selectOption({ label: 'Bells' }); await until('the voice does not rename its control', () => ctl(p, 'Made of').count());
  await ctl(p, 'Echo').locator('input').fill('80'); await until('80%', async () => await ctl(p, 'Echo').locator('output').innerText() === '80%');
  /* there to here: HOME's first page, KNOB 2 is the scale */
  const sc = () => ctl(p, 'Scale').locator('select').inputValue(), s0 = await sc();
  await p.evaluate(() => [...document.querySelectorAll('.knob')].find(x => /KNOB 2/i.test(x.getAttribute('aria-label') ?? '')).dispatchEvent(new WheelEvent('wheel', { deltaY: -1, cancelable: true }))); await until('the FM-1\'s knob does not reach the page', async () => await sc() !== s0);
  /* a sound, how to play, and back again */
  await p.getByLabel('Built-in sound').selectOption({ label: 'Face choir' }); await until('Face choir has no parts', () => ctl(p, 'Parts').count());
  await btn(p, /^Hand$/).click(); await until('Hand', async () => await btn(p, /^Hand$/).getAttribute('aria-pressed') === 'true');
  for (let i = 0; i < 3; i++) { const u = btn(p, 'Undo'); await until('Undo stays off', () => u.isEnabled()); const t = Date.now(); await u.click(); await u.click({ timeout: 60, force: true }).catch(() => {}); await p.waitForTimeout(50); await until('Undo does not end', async () => i === 2 || await u.isEnabled()); if (!i) say.push(`a sound undone in ${Date.now() - t} ms`); } await p.waitForTimeout(700);
  assert.equal(await ctl(p, 'Voice').locator('select').inputValue(), '1', 'undo: the voice'); assert.equal(await ctl(p, 'Echo').locator('output').innerText(), '15%', 'undo: the echo');
  await btn(p, 'Save changes').click(); await until('saving', () => btn(p, /^Saved$/).count());
  if (pics) { await p.evaluate(() => document.getElementById('controls').scrollIntoView()); await p.waitForTimeout(300); await p.screenshot({ path: `${pics}/controls-emu.png` }); }
  await p.close();
}
async function real() {
  const l = await Link.sim(host), p = await open('controls/'), out = [], todo = [], h = l.heard.bind(l); let quit = false;
  l.heard = d => { h(d); if (d[4] !== 0x40) out.push(d); };
  assert.equal(await p.getByLabel('Built-in sound').evaluate(s => s.selectedOptions[0]?.textContent), 'Classic', 'before Connect');
  if (pics) await p.screenshot({ path: `${pics}/controls-page.png`, fullPage: true });
  await p.exposeFunction('toFm1', d => { todo.push(d); });
  await p.evaluate(() => { const i = { name: 'ThereWolf', open: async () => {}, onmidimessage: null }, o = { name: 'ThereWolf', open: async () => {}, send: d => toFm1([...d]) }; window.fromFm1 = l => l.forEach(d => i.onmidimessage?.({ data: Uint8Array.from(d) })); navigator.requestMIDIAccess = async () => ({ inputs: new Map([['1', i]]), outputs: new Map([['1', o]]) }); });
  const turn = (async () => { while (!quit) { for (const d of todo.splice(0)) l.write(d); await l.run(20); if (out.length) await p.evaluate(x => fromFm1(x), out.splice(0).map(d => [...d])); else await new Promise(r => setTimeout(r, 10)); } })();
  await btn(p, 'Connect').click(); await until('Connect', () => p.locator('.tc .state', { hasText: 'Connected.' }).count(), 15000); await p.waitForTimeout(800);
  await ctl(p, 'Space').locator('input').fill('90'); await until('Space', async () => await ctl(p, 'Space').locator('output').innerText() === '90%');
  const roll = p.locator('.move', { has: p.locator('h4', { hasText: /^Phone near$/ }) }); await roll.locator('select').selectOption({ label: 'Echo' }); await until('a first job starts at no amount', async () => /[1-9]/.test(await roll.locator('output').innerText()));
  quit = true; await turn; l.close(); await until('unplugged is not noticed', () => p.locator('.tc .state.bad').count(), 12000); assert(await btn(p, 'Connect').isVisible()); await p.close(); say.push('over USB: connected, changed, unplugged');
}
async function narrow() { const p = await open('controls/', 390), o = await p.evaluate(() => document.documentElement.scrollWidth - innerWidth); assert(o <= 0, `${o} px too wide on a phone`); if (pics) await p.screenshot({ path: `${pics}/controls-phone.png` }); await p.close(); }
await Promise.all([emulator(), real(), narrow()]); assert.deepEqual(errors, []); clearTimeout(T0); await b.close(); console.log(`ok controls: ${say.join('; ')}`); process.exit(0);
