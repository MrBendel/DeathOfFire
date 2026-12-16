#!/usr/bin/env node
// Plays the first room with a pile of boons and reports how the Flames fired,
// from dof::flame_probe (src/dof_boons.cpp). Opens the boon screen with L
// (cycles Cinder, Spark, Stoke).
//   node scripts/flames.mjs [--picks N] [--frames N] [--wait N] [--seed N] [--shot FILE]
// --seed picks left, middle or right on each boon screen.
import { loadRom, parseInputScript, replayInput, readTyped, saveScreenshot } from '../harness/node.mjs';

const opt = (name, fallback) => {
  const i = process.argv.indexOf(`--${name}`);
  return i >= 0 ? Number(process.argv[i + 1]) : fallback;
};
const picks = opt('picks', 8);
const frames = opt('frames', 2400);
const wait = opt('wait', 0);
const seed = opt('seed', 0);
const shotAt = process.argv.indexOf('--shot');

const NAMES = [
  'Kindled Blade', 'Quickstep', 'Hearthstone', 'Tailwind', 'Wide Arc', 'Second Wind', 'Stormcall',
  'Phantom Knives', 'Ember Wake', 'Searing Strike', 'Kindling', 'Flashpoint', 'Deep Coals',
  'Static Strike', 'Thunder Dash', 'Conductor', 'Overvolt', 'Firestorm',
];

const s = [`${150 + wait}-${152 + wait}:UP`, `${170 + wait}-${172 + wait}:A`];
let f = 420 + wait;
for (let i = 0; i < picks; i++) {
  const side = Math.floor(seed / 3 ** i) % 3;
  s.push(`${f}-${f + 2}:L`);
  if (side) s.push(`${f + 25}-${f + 27}:${side === 1 ? 'LEFT' : 'RIGHT'}`);
  s.push(`${f + 40}-${f + 42}:A`);
  f += 80;
}
// Swing around in every direction with the odd dash, so foes come to us.
const dirs = ['RIGHT', 'LEFT', 'UP', 'DOWN', 'UP+RIGHT', 'DOWN+LEFT'];
for (let t = f + 60; t < frames; t += 12) {
  const d = dirs[Math.floor(t / 96) % dirs.length];
  s.push(`${t}-${t + 6}:${d}`, `${t + 6}-${t + 8}:${d}+${Math.floor(t / 12) % 8 === 0 ? 'B' : 'A'}`);
}

const emu = loadRom();
const probe = emu.symbols.addr('dof::flame_probe');
const input = replayInput({ events: parseInputScript(s.join(' ')) });
for (let i = 0; i < frames; i++) { emu.setButtons(input(i)); emu.step(); }
if (shotAt >= 0) saveScreenshot(emu, process.argv[shotAt + 1]);

const n = (o) => readTyped(emu, probe + o, 'i32');
const held = NAMES.map((name, i) => [name, readTyped(emu, probe + 24 + i, 'u8')]).filter(([, l]) => l);
console.log('boons:', held.map(([name, l]) => `${name} ${l}`).join(', ') || 'none');
console.log(`burn ticks ${n(0)}  overloads ${n(4)}  jumps ${n(8)}  flashpoints ${n(12)}  dash charges ${n(16)} (dash frames ${n(20)})`);
