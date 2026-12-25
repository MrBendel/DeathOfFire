// The shape of a run: six acts of eight rooms, mini-bosses in the third and
// sixth, the act's boss in the last. Starts at each act's first mini-boss
// (playtest chord R+B+SELECT+A, with the act's direction), clears rooms with
// R+SELECT and goes on through the doors to the boss.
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

const emu = loadRom();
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
  emu.reset(); run(210 + act * 31); run(1, BTN.START); run(200);
  run(1, BTN.R | BTN.B | BTN.SELECT | BTN.A | CHORDS[act]); run(150);
  assert.equal(room(), act * 8 + 3, `${NAMES[act]}: the chord leads to the first mini-boss`);
  const seen = new Set();
  let minis = 0;
  for (let stage = 3; stage < 8; stage++) {
    assert.equal(room(), act * 8 + stage);
    const s = shape();
    if (generated(s)) assert.equal(Math.floor((s - 18) / 8), act, `${NAMES[act]} ${stage}: the act's own look`);
    assert.ok(!seen.has(s), `${NAMES[act]} ${stage}: no room comes twice`);
    seen.add(s);
    run(40);
    if (stage === 3 || stage === 6) {
      const before = elites();
      assert.ok(before >= 1, `${NAMES[act]} ${stage}: a mini-boss is here`);
      minis++;
      saveScreenshot(emu, `${out}/act${act + 1}-${stage}.png`, 2);
    }
    // Clear it, let the doors land, and go through one.
    run(1, BTN.R | BTN.SELECT); run(150);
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
    run(150);
  }
  assert.equal(room(), (act + 1) * 8);
  assert.equal(shape(), 66 + act, `${NAMES[act]}: the act ends in its boss's arena`);
  assert.equal(minis, 2);
  report.push(NAMES[act]);
}
console.log(`ROM run: ${report.join(', ')}: two mini-bosses, no room twice, and the boss in the eighth.`);
