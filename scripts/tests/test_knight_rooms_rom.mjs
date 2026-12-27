// Sir Scrape in the ordinary rooms: not before 1-3, there in its first wave,
// and able to reach the hero and land his slam among the other foes. Goes to
// 1-2's mini-boss (R+B+SELECT+START), clears it and walks through a door.
//
// Arguments: a number to vary the room by, and a folder for pictures.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import { loadRom, saveScreenshot, BTN } from '../../harness/node.mjs';
import { cellOf, walkTo } from './level_walk.mjs';

const VARY = Number(process.argv[2] || 0), SHOTS = process.argv[3];
if (SHOTS) fs.mkdirSync(SHOTS, { recursive: true });
const emu = loadRom();
const run = (n, b = 0) => { for (let i = 0; i < n; i++) { emu.setButtons(b); emu.step(); } };
const ints = (name, n) => {
  const b = emu.readBytes(emu.symbols.addr('dof::' + name), n * 4), v = new DataView(b.buffer, b.byteOffset, b.byteLength);
  return Array.from({ length: n }, (_, i) => v.getInt32(i * 4, true));
};
const room = () => ints('run_probe', 1)[0], knight = () => ints('knight_probe', 29);
const toward = (x, y) => {
  const m = ints('motor_probe', 2), dx = (x - m[0]) / 4096, dy = (y - m[1]) / 4096, sx = dx - dy, sy = (dx + dy) / 2;
  return { far: Math.hypot(dx, dy), keys: (Math.abs(sx) > 4 ? sx > 0 ? BTN.RIGHT : BTN.LEFT : 0) | (Math.abs(sy) > 3 ? sy > 0 ? BTN.DOWN : BTN.UP : 0) };
};

run(210 + VARY * 37); run(1, BTN.START); run(200);
run(1, BTN.R | BTN.B | BTN.SELECT | BTN.START); run(150);
assert.equal(room(), 10, "the chord leads to 1-2's mini-boss");
for (let i = 0; i < 60 && ! ints('run_probe', 3)[2]; i++) { run(1, BTN.R | BTN.SELECT); run(9); }
run(100);
assert.equal(knight()[0], 0, 'no knight before 1-3');
for (let t = 0; t < 2400 && room() === 10; t++) {
  const r = ints('run_probe', 7), d = Math.floor(t / 600) % 2, to = toward(r[3 + d], r[5 + d]), shape = ints('room_probe', 1)[0];
  if (to.far < 38 || ints('combat_probe', 18)[14] > 0) run(1, t % 20 === 0 ? BTN.A : 0);
  else if (t % 600 === 0 && shape >= 18 && shape < 66) walkTo(emu, cellOf([r[3 + d] / 4096, r[5 + d] / 4096]));
  else run(1, to.keys);
}
assert.equal(room(), 11, 'a door leads to 1-3');
for (let i = 0; i < 400 && ! knight()[0]; i++) run(1);
assert.equal(knight()[0], 1, "the first wave of 1-3 brings Sir Scrape");

// Go and meet him: he has to get to the hero through the room and the crowd.
let hurt = 0, closest = 999, shot = 0, t = 0, slams = 0, skipped = 0;
for (; t < 3600 && room() === 11 && ints('combat_probe', 5)[4] > 0; t++) {
  const k = knight(), me = toward(k[10], k[11]);
  closest = Math.min(closest, me.far);
  run(1, k[4] ? 0 : me.far > 26 ? me.keys : 0);
  if (k[23] >= 0) hurt = 1;
  slams = k[3]; skipped = k[22];
  if (SHOTS && slams && shot < 40 && t % 6 === 0) saveScreenshot(emu, `${SHOTS}/${VARY}-${String(shot++).padStart(2, '0')}.png`, 2);
  if (slams >= 2 && ! SHOTS) break;
}
assert.ok(slams >= 1, `he reaches the hero and slams (nearest ${closest.toFixed(0)}, ${t} frames, hero hp ${ints('combat_probe', 5)[4]})`);
assert.equal(skipped, 0, 'and is never left out for lack of memory');
console.log(`Knight rooms ${VARY}: joins at 1-3, first slam${hurt ? ' and a hit on the hero' : ''} within ${t} frames, ${slams} slams.`);
