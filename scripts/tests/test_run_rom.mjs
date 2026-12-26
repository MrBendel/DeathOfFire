// The shape of a run: six acts of four levels of five rooms. A mini-boss ends
// the first three levels, the act's boss the fourth. Starts at each act's first
// mini-boss (playtest chord R+B+SELECT+A, with the act's direction), clears
// rooms with R+SELECT and goes on through the doors to the boss.
//
// Argument: one act to check, 1 to 6.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import { loadRom, saveScreenshot, BTN } from '../../harness/node.mjs';
import { cellOf, walkTo } from './level_walk.mjs';

const ONLY = Number(process.argv[2] || 0);
const CHORDS = [0, BTN.LEFT, BTN.UP, BTN.RIGHT, BTN.DOWN, BTN.L];
const NAMES = ['Woods', 'Marsh', 'Desert', 'Cavern', 'Frostpeak', 'Sanctum'];
const out = 'build/run';
fs.mkdirSync(out, { recursive: true });

const ACT = 20, LEVEL = 5;
let emu = loadRom();
const run = (n, b = 0) => { for (let i = 0; i < n; i++) { emu.setButtons(b); emu.step(); } };
const ints = (name, n) => {
  const b = emu.readBytes(emu.symbols.addr('dof::' + name), n * 4), v = new DataView(b.buffer, b.byteOffset, b.byteLength);
  return Array.from({ length: n }, (_, i) => v.getInt32(i * 4, true));
};
const room = () => ints('run_probe', 1)[0];
const shape = () => ints('room_probe', 1)[0];
const elites = () => ints('pressure_probe', 8)[7];
const generated = s => s >= 18 && s < 66;
const report = [];

for (let act = 0; act < 6; act++) {
  if (ONLY && ONLY !== act + 1) continue;
  emu = loadRom();     // no run kept from the last act
  run(210 + act * 31); run(1, BTN.START); run(200);
  run(1, BTN.R | BTN.B | BTN.SELECT | BTN.A | CHORDS[act]); run(150);
  assert.equal(room(), act * ACT + LEVEL, `${NAMES[act]}: the chord leads to the first mini-boss`);
  let seen = new Set();
  let minis = 0;
  for (let stage = LEVEL; stage < ACT; stage++) {
    assert.equal(room(), act * ACT + stage);
    if (stage % LEVEL === 1) seen = new Set();
    assert.equal(ints('checkpoint_probe', 8)[7], (stage - 1) % LEVEL + 1, `${NAMES[act]} ${stage}: a pip lit for each room of the level`);
    const s = shape();
    if (generated(s)) assert.equal(Math.floor((s - 18) / 8), act, `${NAMES[act]} ${stage}: the act's own look`);
    assert.ok(!seen.has(s), `${NAMES[act]} ${stage}: no room comes twice in a level`);
    seen.add(s);
    if (stage % LEVEL === 0) {
      for (let i = 0; i < 120 && elites() < 1; i++) run(1);
      assert.ok(elites() >= 1, `${NAMES[act]} ${stage}: a mini-boss is here`);
      minis++;
      saveScreenshot(emu, `${out}/act${act + 1}-${stage}.png`, 2);
    }
    // Clear it at once (the late acts kill a hero who stands about), and let the doors land.
    for (let i = 0; i < 60 && ! ints('run_probe', 3)[2]; i++) { run(1, BTN.R | BTN.SELECT); run(9); }
    run(100);
    assert.ok(ints('run_probe', 3)[2] > 0, `${NAMES[act]} ${stage}: doors open`);
    const here = room();
    for (let t = 0; t < 2400 && room() === here; t++) {
      const r = ints('run_probe', 7), m = ints('motor_probe', 2), d = Math.floor(t / 600) % 2;
      const dx = (r[3 + d] - m[0]) / 4096, dy = (r[5 + d] - m[1]) / 4096;
      if (Math.hypot(dx, dy) < 38 || ints('combat_probe', 18)[14] > 0) run(1, t % 20 === 0 ? BTN.A : 0);
      else if (t % 600 === 0 && generated(shape())) walkTo(emu, cellOf([r[3 + d] / 4096, r[5 + d] / 4096]));
      else {
        const sx = dx - dy, sy = (dx + dy) / 2;
        run(1, (Math.abs(sx) > 4 ? sx > 0 ? BTN.RIGHT : BTN.LEFT : 0) | (Math.abs(sy) > 3 ? sy > 0 ? BTN.DOWN : BTN.UP : 0));
      }
    }
    assert.equal(room(), here + 1, `${NAMES[act]} ${stage}: a door leads on`);
    for (let i = 0; i < 120 && ints('run_probe', 3)[2]; i++) run(1);     // until the new room is running
    run(2);
  }
  assert.equal(room(), (act + 1) * ACT);
  assert.equal(shape(), 66 + act, `${NAMES[act]}: the act ends in its boss's arena`);
  assert.equal(minis, 3);
  report.push(NAMES[act]);
}
console.log(`ROM run: ${report.join(', ')}: four levels of five rooms, three mini-bosses, no room twice in a level, and the boss at the end.`);
