#!/usr/bin/env node
// Plays the run headless with random running, dashing and attacking, and
// fails if the game stops on an error screen (a Butano assert).
//   node scripts/stress.mjs [--frames 6000] [--seed 7] [rom.gba]
import { loadRom, saveScreenshot } from '../harness/node.mjs';

const args = process.argv.slice(2);
const opt = (name, def) => { const i = args.indexOf(name); return i >= 0 ? +args.splice(i, 2)[1] : def; };
const frames = opt('--frames', 6000);
const seed0 = opt('--seed', 7);
let seed = seed0 >>> 0;
const emu = loadRom(args[0]);
const rnd = () => (seed = (seed * 1103515245 + 12345) >>> 0) / 2 ** 32;
const DIRS = [0x10, 0x20, 0x40, 0x80, 0x50, 0x90, 0x60, 0xa0];

// Butano's error screen is text on black with a red heading (the game-over
// screen is black too, but its text is cream).
const isErrorScreen = () => {
  const fb = emu.frameBuffer();
  let dark = 0, red = 0;
  for (let i = 0; i < fb.length; i += 4) {
    if (fb[i] + fb[i + 1] + fb[i + 2] < 30) dark++;
    else if (fb[i] > 180 && fb[i + 1] < 100 && fb[i + 2] < 100) red++;
  }
  return dark / (fb.length / 4) > 0.8 && red > 40;
};

let dir = 0x10;
let blackFor = 0;
for (let f = 0; f < frames; f++) {
  let m = 0;
  if (f === 210) m = 8;              // START: depart from camp
  else if (f > 300) {
    if (f % 40 === 0) dir = DIRS[Math.floor(rnd() * 8)];
    m = dir | (rnd() < 0.08 ? 2 : 0) | (rnd() < 0.15 ? 1 : 0) | (rnd() < 0.08 ? 256 : 0);
  }
  emu.setButtons(m);
  emu.step();
  if (f > 400 && f % 30 === 0) {
    blackFor = isErrorScreen() ? blackFor + 1 : 0;
    if (blackFor >= 4) {   // two seconds of it: not a fade
      saveScreenshot(emu, `build/stress-error-${seed0}.png`, 3);
      console.log(`error screen at frame ${f} (seed ${seed0})`);
      process.exit(1);
    }
  }
}
console.log(`ok: ${frames} frames, no error screen`);
