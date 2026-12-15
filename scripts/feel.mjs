#!/usr/bin/env node
// Movement measurements from the Movement Lab, frame by frame, read from
// dof::motor_probe (src/dof_motor.cpp). Starts the lab from the title screen.
//   node scripts/feel.mjs "30-60:RIGHT 40:RIGHT+B"   (frames counted from entering the lab)
//   node scripts/feel.mjs --all "..."                 print every frame, not just moving ones
import { loadRom, parseInputScript, replayInput, readTyped } from '../harness/node.mjs';

const args = process.argv.slice(2);
const all = args.includes('--all');
const script = args.filter((a) => !a.startsWith('--')).join(' ');
const LAB_AT = 200;   // frame "A" is pressed on the title (Movement Lab is the default choice)
const SETTLE = 60;    // frames for the lab to fade in

const emu = loadRom();
const probe = emu.symbols.addr('dof::motor_probe');
const fx = (a) => readTyped(emu, a, 'i32') / 4096;
const read = () => ({
  x: fx(probe), y: fx(probe + 4), speed: fx(probe + 8),
  dash: readTyped(emu, probe + 12, 'i32'), charges: readTyped(emu, probe + 16, 'i32'), face: readTyped(emu, probe + 20, 'i32'),
});

const events = parseInputScript(script);
const input = replayInput({ events });
const last = events.length ? events[events.length - 1][0] : 0;
const pre = replayInput({ events: parseInputScript(`${LAB_AT}:A`) });
for (let f = 0; f < LAB_AT + SETTLE; f++) { emu.setButtons(pre(f)); emu.step(); }

const FACES = ['UL', 'U', 'UR', 'L', '-', 'R', 'DL', 'D', 'DR'];
let prev = read();
const start = prev;
console.log('frame buttons        world x/y        screen px/frame  speed  dash chg face');
for (let f = 0; f <= last + 40; f++) {
  const mask = input(f);
  emu.setButtons(mask);
  emu.step();
  const p = read();
  const sx = (p.x - p.y) - (prev.x - prev.y);
  const sy = (p.x + p.y) / 2 - (prev.x + prev.y) / 2;
  if (all || p.speed > 0.001 || mask) {
    const names = ['A', 'B', 'SEL', 'ST', 'R', 'L', 'U', 'D', 'RB', 'LB'].filter((_, i) => mask & (1 << i));
    const btn = names.map((n) => ({ R: 'RIGHT', L: 'LEFT', U: 'UP', D: 'DOWN', RB: 'R', LB: 'L' })[n] || n).join('+') || '-';
    console.log(
      String(f).padStart(5), btn.padEnd(14),
      `${p.x.toFixed(1).padStart(7)} ${p.y.toFixed(1).padStart(7)}`,
      `   ${sx.toFixed(2).padStart(6)} ${sy.toFixed(2).padStart(6)}`,
      `  ${p.speed.toFixed(2).padStart(5)}`,
      `${String(p.dash).padStart(5)} ${String(p.charges).padStart(3)}  ${FACES[p.face] ?? p.face}`,
    );
  }
  prev = p;
}
const d = Math.hypot((prev.x - start.x) - (prev.y - start.y), (prev.x + prev.y) / 2 - (start.x + start.y) / 2);
console.log(`moved ${d.toFixed(1)} screen px`);
