// SPDX-License-Identifier: MPL-2.0
// The folder that becomes ThereWolf.mcpb (tools/make_mcpb.sh installs its USB MIDI package and zips it): node make_mcpb.mjs OUT ICON.png
import { mkdirSync, copyFileSync, writeFileSync, readFileSync, rmSync } from 'node:fs';
import { execFileSync } from 'node:child_process';
import { fileURLToPath } from 'node:url';
const here = fileURLToPath(new URL('.', import.meta.url)), [out, icon] = process.argv.slice(2);
rmSync(out, { recursive: true, force: true }); mkdirSync(out + '/server', { recursive: true });
for (const f of ['server.mjs', 'link.mjs', 'protocol.mjs', 'check.mjs', 'analyze.mjs', 'package.json']) copyFileSync(here + f, `${out}/server/${f}`);
copyFileSync(icon, out + '/icon.png'); copyFileSync(here + '../../LICENSE', out + '/LICENSE');
writeFileSync(out + '/THIRD-PARTY-NOTICES.txt', 'ThereWolf\'s assistant (MPL-2.0, see LICENSE) carries these packages for USB MIDI, each under its own licence, beside it in\nnode_modules: @julusian/midi (MIT), with RtMidi (Copyright (c) 2003-2023 Gary P. Scavone, MIT-style); node-addon-api and\npkg-prebuilds (MIT), and what they need.\n');
const pkg = JSON.parse(readFileSync(here + 'package.json', 'utf8'));
writeFileSync(out + '/package.json', JSON.stringify({ name: pkg.name, version: pkg.version, private: true, type: 'module', dependencies: pkg.dependencies }, null, 2) + '\n');
const tools = JSON.parse(execFileSync(process.execPath, [here + 'server.mjs', '--tools'], { encoding: 'utf8' })).map(({ name, description }) => ({ name, description }));
writeFileSync(out + '/manifest.json', JSON.stringify({ manifest_version: '0.3', name: 'therewolf', display_name: 'ThereWolf FM1', version: pkg.version,
  description: 'Tests an M-VAVE FM-1 running ThereWolf, all of it, and records what it senses of a hand or a phone.',
  long_description: 'Plug in an FM-1 running ThereWolf. Claude can test every button, knob and movement and measure how hard it works, record labelled captures, analyse them and compare sessions. Sessions are kept in the folder you choose. It never writes to the FM-1\'s memory.\n\nUnofficial: not made or endorsed by M-VAVE.',
  author: { name: 'BestChickCorea' }, repository: { type: 'git', url: 'https://github.com/BestChickCorea/therewolf' }, license: 'MPL-2.0', icon: 'icon.png',
  server: { type: 'node', entry_point: 'server/server.mjs', mcp_config: { command: 'node', args: ['${__dirname}/server/server.mjs'], env: { THEREWOLF_DATA: '${user_config.data}' } } },
  user_config: { data: { type: 'directory', title: 'Where sessions are kept', description: 'A folder for the recordings', default: '${HOME}/ThereWolf/measurements', required: true } },
  tools, compatibility: { platforms: ['darwin', 'win32'], runtimes: { node: '>=20.0.0' } } }, null, 2) + '\n');
console.log(`mcpb     ${tools.length} tools`);
