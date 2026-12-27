// SPDX-License-Identifier: MPL-2.0
// The assistant's check_everything and read_screen, through its server, on the firmware in the simulator: node usb_check.mjs HOST
import { spawn } from 'node:child_process'; import { createInterface } from 'node:readline'; import { fileURLToPath } from 'node:url'; import { mkdtempSync } from 'node:fs'; import { tmpdir } from 'node:os';
const p = spawn(process.execPath, [fileURLToPath(new URL('../tools/therewolf-mcp/server.mjs', import.meta.url)), '--sim', process.argv[2]], { stdio: ['pipe', 'pipe', 'inherit'], env: { ...process.env, THEREWOLF_DATA: mkdtempSync(tmpdir() + '/tw') } }), wait = new Map(); let n = 0;
createInterface({ input: p.stdout }).on('line', s => { const m = JSON.parse(s); wait.get(m.id)?.(m); });
const ask = (method, params) => new Promise(r => { wait.set(++n, r); p.stdin.write(JSON.stringify({ jsonrpc: '2.0', id: n, method, params }) + '\n'); });
const tool = async name => { const r = (await ask('tools/call', { name, arguments: {} })).result; if (r.isError) { console.log('FAIL', name, r.content[0].text); process.exit(1); } return r.content[0].text; };
await ask('initialize', { protocolVersion: '2025-06-18', capabilities: {}, clientInfo: { name: 't', version: '1' } });
const a = await tool('read_screen'); let r; do r = await tool('check_everything'); while (r.startsWith('Still')); const b = await tool('read_screen');
p.kill(); const same = a.replace(/Engine \d+%/, '') === b.replace(/Engine \d+%/, '');
if (!/All \d+ checks passed/.test(r) || !same) { console.log('FAIL usb check\n' + r + (same ? '' : `\nbefore: ${a}\nafter: ${b}`)); process.exit(1); }
if (process.argv[3]) console.log(a + '\n' + r); console.log('ok the whole FM-1 over USB:', r.match(/All \d+ checks passed/)[0]);
process.exit(0);
