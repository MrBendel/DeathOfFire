// Fights keep their speed (include/dof_pace.h): effects are given up a level at
// a time and come back, a crowd never grows past the limit, and a late room
// hardly drops a frame. The first argument varies the rooms.
import assert from 'node:assert/strict';
import { loadRom, saveScreenshot, BTN } from '../../harness/node.mjs';
import { cellOf, walkTo } from './level_walk.mjs';

const VARY = Number(process.argv[2] || 0), SHOTS = process.argv[3];
const emu = loadRom();
const run = (n, b = 0) => { for (let i = 0; i < n; i++) { emu.setButtons(b); emu.step(); } };
const ints = (name, n) => {
  const b = emu.readBytes(emu.symbols.addr('dof::' + name), n * 4), v = new DataView(b.buffer, b.byteOffset, b.byteLength);
  return Array.from({ length: n }, (_, i) => v.getInt32(i * 4, true));
};
const FIELDS = ['level', 'load', 'dropped', 'particles', 'raised', 'skipped', 'waiting', 'force'];
const pace = () => Object.fromEntries(ints('pace_probe', FIELDS.length).map((v, i) => [FIELDS[i], v]));
const force = (level) => emu.writeBytes(emu.symbols.addr('dof::pace_probe') + 28, new Uint8Array(new Int32Array([level]).buffer));
const room = () => ints('run_probe', 1)[0], alive = () => ints('pressure_probe', 5)[4], hp = () => ints('combat_probe', 5)[4];
const toward = (x, y) => {
  const m = ints('motor_probe', 2), dx = (x - m[0]) / 4096, dy = (y - m[1]) / 4096, sx = dx - dy, sy = (dx + dy) / 2;
  return { far: Math.hypot(dx, dy), keys: (Math.abs(sx) > 4 ? sx > 0 ? BTN.RIGHT : BTN.LEFT : 0) | (Math.abs(sy) > 3 ? sy > 0 ? BTN.DOWN : BTN.UP : 0) };
};

run(210 + VARY * 37); run(1, BTN.START); run(200);
force(0); run(20);
const all = pace().particles;
assert.ok(all >= 5, `particles drift in the first room (${all})`);
if (SHOTS) saveScreenshot(emu, `${SHOTS}/pace-0.png`, 2);
force(1); run(30);
assert.equal(pace().particles, Math.ceil(all / 2), 'level 1 keeps half of them');
force(2); run(30);
assert.equal(pace().particles, 0, 'level 2 keeps none');
if (SHOTS) saveScreenshot(emu, `${SHOTS}/pace-2.png`, 2);
force(0); run(110);
assert.equal(pace().particles, all, 'and they all come back');
force(-1);

// A room of the fourth biome, reached through its first mini-boss.
run(1, BTN.R | BTN.B | BTN.SELECT | BTN.RIGHT | BTN.START); run(150);
const from = room();
assert.ok(from > 60, `the chord leads to the fourth biome (${from})`);
for (let i = 0; i < 60 && ! ints('run_probe', 3)[2]; i++) { run(1, BTN.R | BTN.SELECT); run(9); }
run(100);
for (let t = 0; t < 2400 && room() === from; t++) {
  const r = ints('run_probe', 7), d = Math.floor(t / 600) % 2, to = toward(r[3 + d], r[5 + d]), shape = ints('room_probe', 1)[0];
  if (to.far < 38 || ints('combat_probe', 18)[14] > 0) run(1, t % 20 === 0 ? BTN.A : 0);
  else if (t % 600 === 0 && shape >= 18 && shape < 66) walkTo(emu, cellOf([r[3 + d] / 4096, r[5 + d] / 4096]));
  else run(1, to.keys);
}
assert.equal(room(), from + 1, 'a door leads on');

for (let i = 0; i < 400 && ! alive(); i++) run(1);
let peak = 0, frames = 0;
const start = pace().dropped;
for (; frames < 1500 && hp() > 0; frames++) {
  run(1, [BTN.LEFT, BTN.UP, BTN.RIGHT, BTN.DOWN][Math.floor(frames / 45) % 4] | (frames % 50 === 0 ? BTN.B : 0) | (frames % 14 < 2 ? BTN.A : 0));
  peak = Math.max(peak, alive());
}
const dropped = pace().dropped - start;
assert.ok(peak >= 5 && peak <= 9, `a crowd, but not more than the limit (${peak})`);
assert.ok(dropped <= frames * 0.08, `few dropped frames in a crowd (${dropped} of ${frames})`);
console.log(`ROM pace ${VARY}: ${all} particles thin out and return; ${peak} foes at once, ${dropped} of ${frames} frames dropped.`);
