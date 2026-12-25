// Room pressure through controls only: a simple fighter clears room 1 and
// fights in room 2. Checks that waves overlap, rooms are bigger, small
// enemies take three hits, room 2 brings an elite, and hits pause the action.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import { loadRom, saveScreenshot, BTN, setOutToGlade } from '../../harness/node.mjs';

const emu = loadRom();
const out = 'build/pressure';
fs.mkdirSync(out, { recursive: true });

function ints(name, n) {
  const b = emu.readBytes(emu.symbols.addr('dof::' + name), n * 4);
  const v = new DataView(b.buffer, b.byteOffset, b.byteLength);
  return Array.from({ length: n }, (_, i) => v.getInt32(i * 4, true));
}
const FIELDS = ['room', 'waves', 'waves_spawned', 'overlapped', 'alive', 'peak_alive', 'room_enemies',
  'elites', 'elite_kills', 'pauses', 'paused_frames', 'fodder_hp', 'pickups', 'pickup_x', 'pickup_y'];
const pressure = () => Object.fromEntries(ints('pressure_probe', FIELDS.length).map((v, i) => [FIELDS[i], v]));
const hp = () => ints('combat_probe', 5)[4];
const run = () => ints('run_probe', 3);   // room, rooms_entered, doors_open
function step(buttons = 0) { emu.setButtons(buttons); emu.step(); }

// Screen-space d-pad toward a world offset.
function toward(dx, dy) {
  const sx = dx - dy, sy = (dx + dy) / 2;
  return (Math.abs(sx) > Math.abs(sy) * 0.414 ? (sx > 0 ? BTN.RIGHT : BTN.LEFT) : 0) |
         (Math.abs(sy) > Math.abs(sx) * 0.414 ? (sy > 0 ? BTN.DOWN : BTN.UP) : 0);
}

// A hit-and-run fighter: throw the knife from range, dash in, swing a few
// times, dash back out. With nothing to fight, collect the embers.
function fight(frame) {
  const e = ints('enemy_probe', 15), m = ints('motor_probe', 2);
  if (e[14] < 0) {
    const p = pressure();
    return p.pickups > 0 ? toward((p.pickup_x - m[0]) / 4096, (p.pickup_y - m[1]) / 4096) : 0;
  }
  const dx = (e[12] - m[0]) / 4096, dy = (e[13] - m[1]) / 4096, d = Math.hypot(dx - dy, (dx + dy) / 2);
  const b = toward(dx, dy), away = toward(-dx, -dy), phase = frame % 40;
  if (d > 60) return b | (frame % 12 === 0 ? BTN.R : 0);
  if (phase < 4) return b | (phase === 0 ? BTN.B : 0);
  if (phase < 16) return b | (phase % 4 === 0 ? BTN.A : 0);
  if (phase < 20) return away | (phase === 16 ? BTN.B : 0);
  return away | (frame % 12 === 0 ? BTN.R : 0);
}

emu.reset();
for (let i = 0; i < 300; i++) step(setOutToGlade(i));

let p = pressure(), f;
assert.equal(p.room, 1);
assert.equal(p.waves, 4, 'Room 1 has four waves');
// The hero has only a few hit points, and a script dodges badly. So the
// fighter keeps a save state every 30 frames: when it gets hit, it goes back
// two save states and tries again with a shifted rhythm. Only the buttons
// change, so this still tests the rooms rather than how well a script fights.
let rewinds = 0, rhythm = 0;
function fightUntil(done, limit) {
  let marks = [], f = 0, shift = 0, last = hp();
  while (f < limit && ! done()) {
    if (f % 30 === 0 && (marks.length === 0 || marks.at(-1).f !== f)) {
      marks.push({ f, state: emu.saveState() });
      if (marks.length > 2) marks.shift();
    }
    step(fight(f + rhythm + shift * 13));
    const h = hp();
    if (last > 0 && h < last && rewinds < 400) {
      const mark = marks[0];
      emu.loadState(mark.state);
      marks = [mark];
      f = mark.f;
      ++shift;
      ++rewinds;
      last = hp();
      continue;
    }
    last = h;
    ++f;
  }
  return f;
}

// Whether a wave overlaps the last one depends on how fast this fighter
// happens to kill, so it may try a few rhythms.
const start = emu.saveState();
for (; rhythm < 3; rhythm++) {
  emu.loadState(start);
  f = fightUntil(() => run()[2] !== 0 || hp() <= 0, 9000);
  if (pressure().overlapped >= 1) break;
}
assert.ok(hp() > 0, 'The fighter survives room 1');
p = pressure();
saveScreenshot(emu, `${out}/room1-cleared.png`, 2);
assert.ok(run()[2] > 0, 'Room 1 is cleared');
assert.equal(p.waves_spawned, 4);
assert.ok(p.overlapped >= 1, 'Later waves come in while enemies are still up');
assert.ok(p.room_enemies >= 10, `Room 1 has at least 10 enemies (${p.room_enemies})`);
assert.equal(p.fodder_hp, 10, 'Small enemies take a whole combo in room 1');
// Normal cuts pause one frame, kills and heavy cuts two (see docs/art/SPIN_COMBO.md).
assert.ok(p.pauses > 0 && p.paused_frames >= p.pauses, 'Hits pause the action');
assert.equal(p.elites, 0, 'No elite in room 1');
const room1 = p;

// Through a door: walk to it, press A, and accept whatever reward comes up.
for (let i = 0; i < 1500 && run()[0] === 1; i++) {
  const r = ints('run_probe', 7), m = ints('motor_probe', 2);
  const dx = (r[3] - m[0]) / 4096, dy = (r[5] - m[1]) / 4096;   // door_x[0], door_y[0]
  step(Math.hypot(dx, dy) > 30 ? toward(dx, dy) : (i % 20 === 0 ? BTN.A : 0));
}
assert.equal(run()[0], 2, 'The fighter reaches room 2');

for (let i = 0; i < 300 && pressure().room !== 2; i++) step();
f = fightUntil(() => pressure().waves_spawned >= 2 || pressure().room !== 2, 9000);
for (let i = 0; i < 120; i++) step(fight(f + i));   // let the elite appear
p = pressure();
saveScreenshot(emu, `${out}/room2-elite.png`, 2);
assert.equal(p.room, 2);
assert.ok(p.elites >= 1, 'Room 2 brings an elite');
assert.ok(p.fodder_hp >= 10);

fs.writeFileSync(`${out}/results.json`, JSON.stringify({ room1, room2: p }, null, 2));
console.log(`ROM pressure: room 1 cleared (${room1.room_enemies} enemies, ${room1.overlapped} overlapping waves, ` +
  `peak ${room1.peak_alive} at once, ${room1.pauses} impact pauses), room 2 elite present ` +
  `(${rewinds} rewinds).`);
