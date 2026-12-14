#!/usr/bin/env node
// Build the ROM with devkitARM (through MSYS2 on Windows), then write
// build/DeathOfFire.sym (RAM symbols for harness watches).
//   node scripts/build.mjs [--clean] [--quiet]
import { spawnSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const MSYS = process.env.MSYS2_BASH || 'C:/msys64/usr/bin/bash.exe';
const PYTHON_DIR = process.env.DOF_PYTHON_DIR || '/c/Users/andre/AppData/Local/Programs/Python/Python311';

function toMsys(p) {
  return p.replace(/\\/g, '/').replace(/^([A-Za-z]):/, (_m, d) => '/' + d.toLowerCase());
}

export function build({ clean = false, quiet = false } = {}) {
  const t0 = Date.now();
  const make = `${clean ? 'make clean >/dev/null; ' : ''}make -j8 2>&1`;
  let cmd;
  let r;
  if (process.platform === 'win32') {
    cmd = `export DEVKITPRO=/opt/devkitpro DEVKITARM=/opt/devkitpro/devkitARM; export PATH=${PYTHON_DIR}:$DEVKITARM/bin:$PATH; cd "${toMsys(ROOT)}" && ${make}`;
    r = spawnSync(MSYS, ['-lc', cmd], { encoding: 'utf8', maxBuffer: 64 << 20 });
  } else {
    r = spawnSync('bash', ['-lc', `cd "${ROOT}" && ${make}`], { encoding: 'utf8', maxBuffer: 64 << 20 });
  }
  const log = (r.stdout || '') + (r.stderr || '');
  const ok = r.status === 0 && fs.existsSync(path.join(ROOT, 'DeathOfFire.gba'));
  if (!quiet || !ok) process.stdout.write(log.split('\n').filter((l) => /error|warning|ROM fixed/i.test(l)).join('\n') + '\n');
  if (ok) writeSymbols();
  return { ok, ms: Date.now() - t0, log, error: ok ? null : 'build failed' };
}

function writeSymbols() {
  const nm = process.platform === 'win32'
    ? 'C:/msys64/opt/devkitpro/devkitARM/bin/arm-none-eabi-nm.exe'
    : path.join(process.env.DEVKITARM || '/opt/devkitpro/devkitARM', 'bin', 'arm-none-eabi-nm');
  const r = spawnSync(nm, ['-C', '-n', path.join(ROOT, 'DeathOfFire.elf')], { encoding: 'utf8', maxBuffer: 64 << 20 });
  if (r.status !== 0) return;
  fs.mkdirSync(path.join(ROOT, 'build'), { recursive: true });
  const ram = r.stdout.split('\n').filter((l) => /^0(2|3)[0-9a-f]{6} [bBdDsSgG] /.test(l));
  fs.writeFileSync(path.join(ROOT, 'build', 'DeathOfFire.sym'), ram.join('\n') + '\n');
}

if (process.argv[1] && path.resolve(process.argv[1]) === fileURLToPath(import.meta.url)) {
  const r = build({ clean: process.argv.includes('--clean'), quiet: process.argv.includes('--quiet') });
  console.log(r.ok ? `[build] ok in ${r.ms} ms` : '[build] FAILED');
  process.exit(r.ok ? 0 : 1);
}
