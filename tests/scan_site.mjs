// SPDX-License-Identifier: MPL-2.0
// SCAN in a real Chrome: in the emulator with no camera, a drawing scanned and heard; on the phone's page the frame opens, and hands over or closes.
//   PLAYWRIGHT_FROM=.../x.js CHROME=... node tests/scan_site.mjs http://localhost:8790/ [pictures' folder] [a camera picture, .y4m, with a face]
import { createRequire } from 'node:module'; import assert from 'node:assert/strict';
const { chromium } = createRequire(process.env.PLAYWRIGHT_FROM ?? import.meta.url)('playwright'), [at, pics, face] = process.argv.slice(2), errors = [], say = [];
const start = args => chromium.launch({ executablePath: process.env.CHROME, args: ['--no-sandbox', '--autoplay-policy=no-user-gesture-required', ...args] });
const open = async (b, path, o) => { const p = await b.newPage(o); p.on('pageerror', e => errors.push(`${path}: ${e.message}`)); await p.goto(at + path); await p.waitForTimeout(500); return p; };
const shot = (p, n) => pics && p.screenshot({ path: `${pics}/scan-${n}.png` });
async function emulator() {
  const b = await start([]), p = await open(b, 'emu/', { viewport: { width: 1280, height: 1000 } }), home = p.locator('button', { hasText: /^HOME/ }).first();
  await p.click('.ways button[data-m="0"]'); await p.waitForTimeout(3500); for (let i = 0; i < 8 && await p.isHidden('#paintBox'); i++) { await home.click(); await p.waitForTimeout(200); }
  assert(await p.isVisible('#scan'), 'no SCAN in the emulator'); const wave = () => p.evaluate(() => Array.from(paint.wave)); const was = await wave();
  const run = async (n, act) => { await p.click('#scan'); const f = p.frameLocator('iframe[title="Scan a face"]'); await f.locator('#say', { hasText: /camera/ }).waitFor(); await p.waitForTimeout(700); assert(await f.locator('#keep').isDisabled(), 'it keeps nothing'); for (let i = 0; i < n; i++) await f.locator('#own').click(); await p.waitForTimeout(150); if (n) await shot(p, 'drawing' + n); await act(f); await p.waitForTimeout(500); assert.equal(await p.locator('iframe').count(), 0, 'the frame stays'); };
  await run(0, f => f.locator('#close').click()); assert.deepEqual(await wave(), was, 'closing changed the tone');
  await run(1, f => f.locator('#keep').click()); await p.waitForTimeout(700); const moon = await wave(); await run(2, f => f.locator('#keep').click()); await p.waitForTimeout(700); const hills = await wave();
  const far = (a, c) => a.reduce((s, v, i) => s + Math.abs(v - c[i]), 0) / 64; assert(far(was, moon) > 8 && far(moon, hills) > 8, `the tone: ${far(was, moon)} ${far(moon, hills)}`); await shot(p, 'emulator');
  /* LIVE: a drawing, then another, heard as they change; off, the tone is as it was; kept, it stays */
  { await p.click('#scan'); const f = p.frameLocator('iframe[title="Scan a face"]'), t0 = await wave(); await p.waitForTimeout(700); assert(await f.locator('#live').isVisible(), 'no LIVE'); await f.locator('#live').click(); await f.locator('#own').click(); await p.waitForTimeout(900); await shot(p, 'live'); await f.locator('#live').click(); await p.waitForTimeout(900); assert(far(await wave(), t0) < 1, 'LIVE off: not as before'); await f.locator('#live').click(); await f.locator('#own').click(); await p.waitForTimeout(600); await f.locator('#own').click(); await p.waitForTimeout(600); await f.locator('#keep').click(); await p.waitForTimeout(900); assert(far(await wave(), t0) > 5, `LIVE kept: ${far(await wave(), t0)}`); }
  say.push(`the emulator: a moon and hills ${far(moon, hills).toFixed(0)} of 127 apart`); await b.close();
}
async function phone() {
  const b = await start(['--use-fake-ui-for-media-stream', '--use-fake-device-for-media-stream', ...(face ? [`--use-file-for-fake-video-capture=${face}`] : [])]), p = await open(b, 'phone/', { viewport: { width: 400, height: 820 } });
  assert(await p.isHidden('#scanBox') && await p.isHidden('#hint')); await p.evaluate(() => { fw = 1; paintFit(); }); assert(await p.isVisible('#hint'), 'no word on how to paint'); await shot(p, 'hint'); await p.evaluate(() => paintShow(1)); assert(await p.isHidden('#scanBox'), 'offered to an older FM-1'); await p.evaluate(() => { fw = 2; paintFit(); }); await shot(p, 'button');
  { await p.click('#scan'); const g = p.frameLocator('iframe[title="Scan a face"]'); await g.locator('#keep').waitFor(); assert(await g.locator('#live').isHidden(), 'LIVE for an FM-1 that cannot'); await g.locator('#close').click(); await p.evaluate(() => { fw = 3; }); }
  await p.click('#scan'); const f = p.frameLocator('iframe[title="Scan a face"]');
  await f.locator('#say', { hasText: /Smile|No face|did not load/ }).waitFor({ timeout: 45000 }); await p.waitForTimeout(1500); await shot(p, 'camera'); const said = await f.locator('#say').textContent(); const fit = await f.locator('#cam').evaluate(c => { const v = c.querySelector('video'), r = c.getBoundingClientRect(); return [r.width / r.height, v.videoWidth / v.videoHeight]; }); assert(Math.abs(fit[0] / fit[1] - 1) < 0.03, `the frame is ${fit[0].toFixed(2)}, the picture ${fit[1].toFixed(2)}`); if (face) assert.match(said, /Smile/, 'the face is not found');
  if (/Smile/.test(said)) { await f.locator('#live').click(); await p.waitForTimeout(500); assert(await p.evaluate(() => !!live?.left), 'LIVE sends no face'); assert.match(await f.locator('#say').textContent(), /live/); await shot(p, 'live-phone'); await f.locator('#live').click(); await p.evaluate(() => { tones = []; }); await f.locator('#keep').click(); say.push('a face found and kept'); } else { await f.locator('#light').click(); await p.waitForTimeout(600); await f.locator('#keep').click(); say.push('the camera, light and dark, kept'); }
  await p.waitForTimeout(300); const q = await p.evaluate(() => tones.length); assert.equal(q, 69, `${q} messages wait for the FM-1`); assert.match(await p.textContent('#say'), /Kept/); await shot(p, 'kept'); await b.close();
}
await Promise.all([emulator(), phone()]); assert.deepEqual(errors, []); console.log('ok SCAN: ' + say.join('; '));
