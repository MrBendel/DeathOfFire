// A run is kept at the start of each level. Plays level 1-1 (rooms cleared with
// R+SELECT), switches the game off in 1-2 and picks the run up again; then dies
// and checks the run is gone; then sets out from a biome reached earlier.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import { loadRom, saveScreenshot, BTN } from '../../harness/node.mjs';
import { cellOf, walkTo } from './level_walk.mjs';

const out = 'build/run';
fs.mkdirSync(out, { recursive: true });
let emu = loadRom();
const run = (n, b = 0) => { for (let i = 0; i < n; i++) { emu.setButtons(b); emu.step(); } };
const press = (b, wait = 12) => { run(2, b); run(wait); };
const ints = (name, n) => {
  const b = emu.readBytes(emu.symbols.addr('dof::' + name), n * 4), v = new DataView(b.buffer, b.byteOffset, b.byteLength);
  return Array.from({ length: n }, (_, i) => v.getInt32(i * 4, true));
};
const KEYS = ['menu', 'row', 'room', 'reached', 'catch_up', 'stored', 'restored', 'pips'];
const kept = () => Object.fromEntries(ints('checkpoint_probe', 8).map((v, i) => [KEYS[i], v]));
const room = () => ints('run_probe', 1)[0];
const boons = () => [...emu.readBytes(emu.symbols.addr('dof::flame_probe') + 24, 22)].join();
const hero = () => ints('combat_probe', 5)[4];

// Switching off: a new game with the same battery memory.
const off = change => {
  const sram = emu.sram().slice();
  change?.(sram);
  emu = loadRom();
  emu.setSram(sram);
  run(240);
};
const setOut = () => { press(BTN.START, 0); for (let i = 0; i < 260 && ! kept().menu && ! room(); i++) run(1); run(30); };

function throughDoor() {
  run(1, BTN.R | BTN.SELECT); run(150);
  const here = room(), generated = () => { const s = ints('room_probe', 1)[0]; return s >= 18 && s < 66; };
  for (let t = 0; t < 2400 && room() === here; t++) {
    const r = ints('run_probe', 7), m = ints('motor_probe', 2), d = Math.floor(t / 600) % 2;
    const dx = (r[3 + d] - m[0]) / 4096, dy = (r[5 + d] - m[1]) / 4096;
    if (Math.hypot(dx, dy) < 38 || ints('combat_probe', 18)[14] > 0) run(1, t % 20 === 0 ? BTN.A : 0);
    else if (t % 600 === 0 && generated()) walkTo(emu, cellOf([r[3 + d] / 4096, r[5 + d] / 4096]));
    else {
      const sx = dx - dy, sy = (dx + dy) / 2;
      run(1, (Math.abs(sx) > 4 ? sx > 0 ? BTN.RIGHT : BTN.LEFT : 0) | (Math.abs(sy) > 3 ? sy > 0 ? BTN.DOWN : BTN.UP : 0));
    }
  }
  assert.equal(room(), here + 1, `a door leads on from room ${here}`);
}

// A fresh save goes straight in: nothing to choose yet.
run(240); setOut(); run(120);
assert.equal(kept().menu, 0, 'a new save has no start menu');
assert.equal(room(), 1);
saveScreenshot(emu, `${out}/level-1-1.png`, 3);
for (let r = 1; r <= 5; r++) { assert.equal(kept().pips, r); assert.equal(kept().stored, 0); throughDoor(); run(60); }
assert.equal(kept().stored, 1, 'the run is kept at the start of 1-2');
assert.equal(kept().room, 6);
assert.equal(kept().pips, 1, 'the pips start again');
run(60);
saveScreenshot(emu, `${out}/level-1-2.png`, 3);
const before = { boons: boons(), hp: hero(), shape: ints('room_probe', 1)[0] };

// Off in the middle of 1-2, and on again.
off(); setOut();
assert.equal(kept().menu, 2, 'the run left, or a new one');
saveScreenshot(emu, `${out}/start-continue.png`, 3);
press(BTN.A); run(120);
assert.equal(kept().restored, 1);
assert.equal(room(), 6, 'picked up in 1-2');
assert.equal(boons(), before.boons, 'with its boons');
assert.equal(hero(), before.hp, 'and its health');
assert.equal(ints('room_probe', 1)[0], before.shape, 'in the room its door led to');

// Beaten: the run is gone, and with no other biome reached there's no choice.
for (let f = 0; f < 12000 && hero() > 0; f++) run(1);
assert.equal(hero(), 0, 'standing still in 1-2 is fatal');
run(300);
assert.equal(kept().room, 0, 'a lost run is not kept');

// Reaching the third biome opens starts at the second and third.
const RUN = 16 * 1024;
off(sram => { new DataView(sram.buffer, sram.byteOffset).setInt32(RUN + 8, 2, true); });
setOut();
assert.equal(kept().menu, 3, 'one start for each biome reached');
saveScreenshot(emu, `${out}/start-biomes.png`, 3);
press(BTN.A); run(60);
assert.equal(room(), 41, 'the furthest is first: 3-1');
let picks = 0;
for (let i = 0; i < 40 && kept().catch_up > 0; i++) {
  if (picks === 0) saveScreenshot(emu, `${out}/catch-up.png`, 3);
  picks = 4 - kept().catch_up; press(BTN.A, 40);
}
assert.equal(kept().catch_up, 0, 'the catch-up boons are all picked');
const levels = boons().split(',').reduce((a, b) => a + Number(b), 0);
assert.ok(levels >= 3, `the catch-up boons are held (${levels} levels)`);
run(100);
saveScreenshot(emu, `${out}/level-3-1.png`, 3);
off(); setOut();
press(BTN.DOWN); assert.equal(kept().row, 1);
press(BTN.DOWN); press(BTN.A); run(120);
assert.equal(room(), 1, 'the whole journey is still there');
assert.equal(kept().catch_up, 0);
console.log('ROM levels: a run is kept each level, picked up with its boons and health, lost on death, and later biomes open as starts with boons to catch up.');
