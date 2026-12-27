// SPDX-License-Identifier: MPL-2.0
// MINI's 48 s test and its reading over USB, through the helper's own link: node tests/mini_usb.mjs simulator (built with companion on: the simulator, tests/data's readings)
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { Link } from '../tools/therewolf-mcp/link.mjs';
import { set } from '../tools/therewolf-mcp/protocol.mjs';
const l = await Link.sim(process.argv[2]);
assert.equal(l.version, /APP_VERSION "(.*)"/.exec(readFileSync('app/app.h', 'utf8'))[1]);
const BIT = { SEL: 1, GLO: 5, REC: 11 };       // (plat.h's button numbers)
for (const k of ['SEL', 'SEL', 'GLO', 'REC']) { l.line(`buttons ${1 << BIT[k]}`); await l.wait(80); l.line('buttons 0'); await l.wait(200); }
await l.wait(20000); await l.wait(29500);
const got = [], cms = new Set(); l.onframe = f => { if (f.capturing) { got.push(...f.keys.map(k => k[0])); cms.add(f.distance); assert.equal(f.keys.every(k => k[1] === 0), true); } };
l.send(set(0, 0)); await l.wait(300); l.send(set(2, 60)); await l.wait(45000);
assert.equal(got.length, 14544); assert.deepEqual([...cms].sort((a, b) => a - b), [0, 1, 2, 3, 126, 127]);
const file = readFileSync(process.env.TW_KEYS, 'utf8').trim().split('\n').map(Number), at = file.findIndex((_, i) => i + 40 < file.length && got.slice(0, 40).every((v, j) => v === file[i + j]));
assert(at >= 0 && got.slice(0, 9000).every((v, j) => v === file[at + j]), 'every reading, in order');
got.length = 0; l.send(set(0, 1)); await l.wait(200); l.send(set(2, 3)); await l.wait(4000); assert(got.length > 800, `live ${got.length}`);
console.log('ok MINI over USB: the test kept, whole, and live readings'); l.close(); process.exit(0);
