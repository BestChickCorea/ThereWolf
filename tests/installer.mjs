// SPDX-License-Identifier: MPL-2.0
// The installer page (dist/ThereWolf Installer.html) in Chrome, opened from disk, on a fake Web MIDI; and the package taken
// back out of the page, given to felucca-bsp's real update loader on a pipe with a simulated flash (as fm1-base's
// tests/installer_fast_test.mjs, Copyright (C) 2026 Charles Vestal, MPL-2.0).
//   PLAYWRIGHT_FROM=/some/node_modules/.. node tests/installer.mjs [SHOTS]
import { spawn, execFileSync } from "child_process";
import { createRequire } from "module";
import fs from "fs";
import os from "os";
import path from "path";
import { fileURLToPath, pathToFileURL } from "url";
import { Updater, unpack7 } from "../base/web/fm1ota.js";
import { productOf, logicalImage, checkUfw } from "../base/web/fm1pkg.js";
const version = process.env.TW_VERSION || (await import("node:fs")).readFileSync(new URL("../app/app.h", import.meta.url), "utf8").match(/APP_VERSION "([^"]+)"/)[1];
const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), "..");
const need = createRequire(process.env.PLAYWRIGHT_FROM || import.meta.url);
const { chromium } = (() => { try { return need('playwright'); } catch { return need('playwright-core'); } })();
const page_ = path.join(ROOT, "dist/ThereWolf Installer.html"), html = fs.readFileSync(page_, "utf8");
let fails = 0;
const check = (ok, m) => { console.log(`  ${ok ? "ok  " : "FAIL"} ${m}`); if (!ok) fails++; };

const files = JSON.parse(html.match(/const FILES = (\{.*?\});\n/)[1]);
const pk = Object.keys(files).find((k) => k.includes("therewolf"));
const raw = new Uint8Array(Buffer.from(files[pk], "base64"));
check(Buffer.compare(Buffer.from(raw), fs.readFileSync(path.join(ROOT, "dist/therewolf.fwsc"))) === 0, "the package in the page is the one just built");
const image = logicalImage(raw);
let good = true; try { checkUfw(image); } catch (e) { good = false; }
check(good && /^FM-1_616\d*$/.test(productOf(raw)), "its checksums and identity");

{ // the real loader, a simulated flash
  const tmp = fs.mkdtempSync(path.join(os.tmpdir(), "ae-")), exe = path.join(tmp, "ldr"), nor = path.join(tmp, "nor");
  execFileSync("cc", ["-std=c11", "-D_DEFAULT_SOURCE", "-O1", "-w", "-Ibsp/chip", "-DLDR_FAST_CHUNK=4096u", "-DOTA_FRAME_MAX=4200u",
    "bsp/tests/ldr_pipe.c", "-o", exe], { cwd: path.join(ROOT, "base") });
  const run = async (killAfter) => {
    const proc = spawn(exe, ["run", nor], { env: { ...process.env, LDR_PIPE_TRY_MS: "3000" } });
    const input = { name: "Felucca Update", state: "connected", open: async () => {}, onmidimessage: null };
    const output = { name: "Felucca Update", state: "connected", open: async () => {}, send: (b) => proc.stdin.write(Buffer.from(b)) };
    const exit = new Promise((r) => proc.on("exit", (c) => { input.state = output.state = "disconnected"; r(c); }));
    proc.stdin.on("error", () => {});
    let err = "", buf = [], reads = 0;
    proc.stderr.on("data", (d) => { err += d; });
    proc.stdout.on("data", (d) => { for (const x of d) {
      if (x === 0xF0) buf = [];
      buf.push(x);
      if (x === 0xF7 && buf[0] === 0xF0) {
        const u = unpack7(buf.slice(1, -1));
        if (u.length === 15 && u[2] === 0x30 && (u[11] | u[12] << 8) === 4096 && ++reads > killAfter) proc.kill("SIGKILL");
        input.onmidimessage && input.onmidimessage({ data: Uint8Array.from(buf), target: input });
      } } });
    const up = new Updater({ inputs: new Map([["i", input]]), outputs: new Map([["o", output]]) });
    up.pause = 0;
    let ok = false; try { ok = await up.resume(image, () => {}); } catch (e) { err += e.code || e; }
    if (!ok) proc.kill();
    return { ok, exit: await exit, err, reads };
  };
  const same = () => Buffer.compare(fs.readFileSync(nor).subarray(0x4000, 0x93000), Buffer.from(image.subarray(0x4400, 0x93400))) === 0;
  execFileSync(exe, ["init", nor, path.join(tmp, "other.img")]);
  const cut = await run(30);
  check(!cut.ok && !same(), "the real update loader: power cut part way, not finished");
  const r = await run(Infinity);
  check(r.ok && r.exit === 0 && same(), `... resumed: ${r.reads} blocks, the simulated flash now holds ThereWolf exactly ${r.err.trim().slice(-120)}`);
  fs.rmSync(tmp, { recursive: true, force: true });
}

const b = await chromium.launch({ executablePath: process.env.CHROME || undefined, args: ['--autoplay-policy=no-user-gesture-required', '--no-sandbox'] });
for (const midi of [true, false]) {
  const ctx = await b.newContext({ viewport: { width: 900, height: 900 }, offline: true }), p = await ctx.newPage(), errs = [];
  p.on("pageerror", (e) => errs.push(e.message));
  await p.addInitScript((m) => {
    window.asked = 0;
    const f = async () => { window.asked++; return { inputs: new Map(), outputs: new Map(), addEventListener() {}, removeEventListener() {} }; };
    Object.defineProperty(navigator, "requestMIDIAccess", { value: m ? f : undefined, configurable: true });
  }, midi);
  await p.goto(pathToFileURL(page_).href);
  await p.waitForTimeout(800);
  if (!midi) {
    check(await p.isDisabled("#go"), "a browser without Web MIDI: Install stays off: " + (await p.textContent("#status") + await p.textContent("#alert")).slice(0, 90));
  } else {
    check(await p.isEnabled("#go") && (await p.textContent("#status")).includes(`ThereWolf ${version}`), "opened from disk, offline: the package loads, Install is on");
    check(/ran on one FM-1; what is new here has not/.test(await p.textContent(".fwbox")), "it says what has run on a real FM-1");
    check(await p.locator('.baklink[href*="m-flasher"]:visible').count() === 1, "it links M-Flasher for the backup");
    check(await p.isVisible("#mbootopt") && !await p.isChecked("#mboot"), "m-bootloader is offered and not ticked");
    if (process.argv[2]) await p.screenshot({ path: path.join(process.argv[2], "installer.png") });
    await p.click("#go");
    check(await p.isVisible("#confirm") && await p.isDisabled("#confirmgo") && await p.evaluate(() => window.asked) === 0, "Install asks about the backup before anything else");
    if (process.argv[2]) await p.screenshot({ path: path.join(process.argv[2], "confirm.png") });
    await p.check("#bakok"); await p.click("#confirmgo"); await p.waitForTimeout(1500);
    const said = (await p.textContent("#status")) + (await p.textContent("#alert"));
    check(await p.evaluate(() => window.asked) > 0 && said.length > 10, "with no FM-1 connected it says so: " + said.slice(0, 90));
  }
  check(!errs.length, "no page errors " + errs.join("; "));
  await ctx.close();
}
await b.close();
console.log(fails ? `${fails} FAILED` : "all passed");
process.exit(fails ? 1 : 0);
