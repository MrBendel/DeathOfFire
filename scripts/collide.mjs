#!/usr/bin/env node
// Collision check for the run's rooms: starts a run, switches room with SELECT,
// then walks (or dashes) the hero from the spawn in each of 8 directions and
// records the path from dof::motor_probe. Draws every path over the room art
// and the collision grid, so you can see where the hero stops against what is
// painted.
//   node scripts/collide.mjs [--room 0|1|2] [--frames N] [--dash] [--out DIR]
import fs from 'node:fs';
import path from 'node:path';
import { execFileSync } from 'node:child_process';
import { loadRom, parseInputScript, replayInput, readTyped, ROOT } from '../harness/node.mjs';

const opt = (name, fallback) => {
  const i = process.argv.indexOf(`--${name}`);
  return i >= 0 ? process.argv[i + 1] : fallback;
};
const rooms = opt('room', null) === null ? [0, 1, 2] : [Number(opt('room'))];
const frames = Number(opt('frames', 150));
const dash = process.argv.includes('--dash');
const outDir = path.resolve(opt('out', path.join(ROOT, 'build', 'collide')));
fs.mkdirSync(outDir, { recursive: true });

const DIRS = ['UP', 'UP+RIGHT', 'RIGHT', 'DOWN+RIGHT', 'DOWN', 'DOWN+LEFT', 'LEFT', 'UP+LEFT'];
const RUN_AT = 210;       // START departs from the campsite
const SETTLE = 300;       // frames for the run's first room to fade in
const report = {};

for (const room of rooms) {
  report[room] = [];
  for (const dir of DIRS) {
    const emu = loadRom();
    const probe = emu.symbols.addr('dof::motor_probe');
    const pos = () => [readTyped(emu, probe, 'i32') / 4096, readTyped(emu, probe + 4, 'i32') / 4096];
    const pre = [`${RUN_AT}-${RUN_AT + 2}:START`];
    // The first room is the forest (0); SELECT loads the next room shape.
    for (let i = 0; i < room; i++) pre.push(`${RUN_AT + SETTLE - 60 + i * 20}-${RUN_AT + SETTLE - 58 + i * 20}:SELECT`);
    const start = RUN_AT + SETTLE;
    const ev = [];
    if (dash) {
      for (let t = 0; t < frames; t += 18) ev.push(`${start + t}-${start + t + 2}:${dir}+B`, `${start + t + 2}-${start + t + 18}:${dir}`);
    } else {
      ev.push(`${start}-${start + frames}:${dir}`);
    }
    const input = replayInput({ events: parseInputScript([...pre, ...ev].join(' ')) });
    const trail = [];
    for (let f = 0; f < start + frames; f++) {
      emu.setButtons(input(f));
      emu.step();
      if (f >= start - 1) trail.push(pos());
    }
    report[room].push({ dir, trail });
    const [x, y] = trail[trail.length - 1];
    console.log(`room ${room} ${dir.padEnd(10)} start ${trail[0].map((v) => v.toFixed(0)).join(',')}  end ${x.toFixed(1)},${y.toFixed(1)}`);
  }
}

const json = path.join(outDir, `paths${dash ? '_dash' : ''}.json`);
fs.writeFileSync(json, JSON.stringify(report));
execFileSync('python', [path.join(ROOT, 'scripts', 'collide_plot.py'), json, outDir], { stdio: 'inherit' });
