// SPDX-License-Identifier: MPL-2.0
// A test over USB, begun with a genre on and changed by hand, leaves it so, and what was yours before it: node genre_usb.mjs HOST
import { Link } from '../tools/therewolf-mcp/link.mjs'; import { Tester } from '../tools/therewolf-mcp/check.mjs';
const l = await Link.sim(process.argv[2]), t = new Tester(l), put = (i, v) => t.ask(0x1F, 0, i, v + 8192 & 127, v + 8192 >> 7), bad = [];
const same = (a, b, w) => { const d = a.flatMap((v, i) => v !== b[i] ? [`${i}: ${v} is ${b[i]}`] : []); if (d.length) bad.push(`${w}: ${d.join(', ')}`); };
await put(53, 97); await put(22, 33); await l.wait(150); const yours = await t.dump();
await put(126, 10); await l.wait(200); await put(22, 71); await put(53, 131); await l.wait(150); const edited = await t.dump();
await t.ask(0x10, 1); for (const [i, v] of [[126, 0], [126, 14], [94, 9], [126, 3], [22, 5], [126, 0]]) { await t.set(i, v); await l.wait(120); }
for (let k = 0; k < 26; k++) await t.turn(5, 1).catch(() => {}); await t.ask(0x10, 0); await l.wait(400); same(edited, await t.dump(), 'the genre after a test');
await put(126, 0); await l.wait(200); same(yours, await t.dump(), 'yours after a test and the genre');
l.close(); console.log(bad.length ? 'FAIL ' + bad.join('\n') : 'ok a genre, a test over USB, and yours again'); process.exit(bad.length ? 1 : 0);
