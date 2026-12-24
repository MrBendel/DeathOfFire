// Every room against its painted collision mask: the hero spawn, chest and
// doors stand on clear floor, every prop and barrel stands on floor, and no
// move (hero or enemy) ever ends inside a wall or low solid while the hero
// runs and dashes in all eight directions. Screenshots with the collision
// overlay on (B+SELECT) go to build/room-masks/ for a look.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import { loadRom, saveScreenshot, BTN, setOutToGlade } from '../../harness/node.mjs';

const emu = loadRom();
const address = emu.symbols.addr('dof::room_probe');
const fallAddress = emu.symbols.addr('dof::fall_probe');
const falls = () => new DataView(emu.readBytes(fallAddress, 4).buffer).getInt32(0, true);
const NAMES = ['clearing', 'sandstone', 'sanctum', 'ravine', 'shrine', 'river', 'boss',
               'brook', 'causeway', 'chasm', 'ember'];
const BOSS = 6;
const out = 'build/room-masks';
fs.mkdirSync(out, { recursive: true });

function probe() {
  const b = emu.readBytes(address, 32);
  const v = new DataView(b.buffer, b.byteOffset, b.byteLength);
  const [shape, roomsChecked, badSpots, badSolids, solids, badX, badY, insideSolid] =
    Array.from({ length: 8 }, (_, i) => v.getInt32(i * 4, true));
  return { shape, roomsChecked, badSpots, badSolids, solids, badX, badY, insideSolid };
}

function run(frames, buttons = 0) {
  for (let i = 0; i < frames; i++) {
    emu.setButtons(buttons);
    emu.step();
  }
}

function tap(buttons) {
  run(2, buttons);
  run(2);
}

// R+SELECT clears a room's enemies, except in the boss room, where it
// moves on to the next room like SELECT.
function clearEnemies() {
  if (probe().shape !== BOSS) tap(BTN.R | BTN.SELECT);
}

// Each room gets a fresh run, so falls in one room can't end the test in a
// later one. SELECT steps through every arena in world order.
function reach(room) {
  emu.reset();
  for (let i = 0; i < 330; i++) {
    emu.setButtons(setOutToGlade(i));
    emu.step();
  }
  clearEnemies();                // clear room 1's enemies before they reach the hero
  run(60);
  for (let k = 0; k < room; k++) {
    const before = probe().shape;
    for (let tries = 0; tries < 6 && probe().shape === before; tries++) {
      tap(BTN.SELECT);
      run(100);
    }
    clearEnemies();
  }
  tap(BTN.B | BTN.SELECT);       // collision overlay on
}

const DIRS = [BTN.RIGHT, BTN.RIGHT | BTN.DOWN, BTN.DOWN, BTN.DOWN | BTN.LEFT,
              BTN.LEFT, BTN.LEFT | BTN.UP, BTN.UP, BTN.UP | BTN.RIGHT];
const seen = new Map();

for (let room = 0; room < NAMES.length; room++) {
  reach(room);
  const p = probe();
  assert.ok(!seen.has(p.shape), `room ${room} is a new shape (got ${NAMES[p.shape]} again)`);
  seen.set(p.shape, p);
  assert.equal(p.badSpots, 0, `${NAMES[p.shape]}: spawn, chest or door off the floor (near world ${p.badX},${p.badY})`);
  assert.equal(p.badSolids, 0, `${NAMES[p.shape]}: a prop or barrel stands off the floor (world ${p.badX},${p.badY})`);

  clearEnemies();                // so the walk is uninterrupted
  saveScreenshot(emu, `${out}/${NAMES[p.shape]}-spawn.png`, 2);
  // Walking may dash the hero into a pit; one fall is fine, but stop there
  // so repeated falls don't end the run.
  const fallsBefore = falls();
  for (const [i, dir] of DIRS.entries()) {
    if (falls() > fallsBefore) break;
    run(45, dir);
    run(2, dir | BTN.B);         // dash on
    run(20, dir);
    if (i % 2 === 1) saveScreenshot(emu, `${out}/${NAMES[p.shape]}-${i}.png`, 2);
  }
  assert.equal(probe().insideSolid, 0, `${NAMES[p.shape]}: a move ended inside a wall or low solid`);
}

assert.equal(seen.size, NAMES.length, `all ${NAMES.length} room shapes were checked`);
console.log(`ROM room masks: ${[...seen.values()].map(p => `${NAMES[p.shape]} (${p.solids} solids)`).join(', ')}: ` +
  'spots on clear floor, props on floor, no move ended inside a wall.');
