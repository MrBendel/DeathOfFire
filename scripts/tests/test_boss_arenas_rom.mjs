// Every act's boss in its generated arena, started with the playtest chord
// (R+B+SELECT, with a direction or L for the later bosses). The boss waits in
// the middle; it finds the hero wherever they go, past ponds and lava;
// nothing ends up inside a wall; and a scrappy fight never upsets the game.
//
// Arguments: rounds (each has other arenas), and one biome to check.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import { loadRom, saveScreenshot, BTN } from '../../harness/node.mjs';
import { SIZE, FAR, cellOf, distances, planOf, walkTo } from './level_walk.mjs';

const ROUNDS = Number(process.argv[2] || 1), ONLY = process.argv[3];
const THORNHIDE = 7, WARDEN = 2, BROOD = 8, BRIARBILL = 9;      // enemy_kind
const FIGHTS = [
  { biome: 'forest', room: 20, chord: 0, kind: THORNHIDE },
  { biome: 'marsh', room: 40, chord: BTN.LEFT, kind: BRIARBILL },
  { biome: 'desert', room: 60, chord: BTN.UP, kind: WARDEN },
  { biome: 'cavern', room: 80, chord: BTN.RIGHT, kind: BROOD },
  { biome: 'frost', room: 100, chord: BTN.DOWN, kind: BROOD },
  { biome: 'ember', room: 120, chord: BTN.L, kind: WARDEN },
];
const ARENAS = 66, SETTLED = 200;                               // room_shape::boss_arenas
const out = 'build/boss-arenas';
fs.mkdirSync(out, { recursive: true });

const emu = loadRom();
const run = (n, b = 0) => { for (let i = 0; i < n; i++) { emu.setButtons(b); emu.step(); } };
const ints = (name, n) => {
  const b = emu.readBytes(emu.symbols.addr('dof::' + name), n * 4), v = new DataView(b.buffer, b.byteOffset, b.byteLength);
  return Array.from({ length: n }, (_, i) => v.getInt32(i * 4, true));
};
const hero = () => ints('motor_probe', 2).map(x => x / 4096);
const foe = () => { const t = ints('enemy_probe', 15); return { at: [t[12] / 4096, t[13] / 4096], kind: t[14] }; };
const hearts = () => ints('combat_probe', 5)[4];
const apart = (a, b) => Math.hypot(a[0] - b[0], a[1] - b[1]);

const report = [];
for (let round = 0; round < ROUNDS; round++) for (const { biome, room, chord, kind } of FIGHTS) {
  if (ONLY && biome !== ONLY) continue;
  emu.reset(); run(210 + round * 137); run(1, BTN.START); run(200);
  run(1, BTN.R | BTN.B | BTN.SELECT | chord); run(190);
  const [layout, , seed] = ints('level_probe', 3), tag = `${biome} seed ${seed}`;
  assert.equal(ints('run_probe', 1)[0], room);
  assert.equal(ints('room_probe', 1)[0], ARENAS + FIGHTS.findIndex(f => f.biome === biome), `${tag}: the act's own arena`);
  assert.equal(layout, 8);
  if (!round) saveScreenshot(emu, `${out}/${biome}-start.png`, 2);

  const grid = planOf(emu);
  const start = emu.saveState();                // (screenshots after loading show stale scenery)

  // Stand at the far sides of the arena in turn: does the boss get there?
  // Only for bosses that are the nearest foe, so the probe is about them.
  let slowest = 0;
  if (kind !== BROOD && biome !== 'desert') {
    const cells = [...grid.keys()].filter(c => grid[c] >= 2);
    const u = c => c % SIZE, v = c => Math.floor(c / SIZE);
    for (const side of [c => u(c) - v(c), c => v(c) - u(c), c => -u(c) - v(c)]) {
      const goal = cells.reduce((a, b) => side(b) > side(a) ? b : a);
      emu.loadState(start);
      const life = hearts();                    // it may well get the hero on the way
      walkTo(emu, goal);
      let near = FAR, f = 0;
      for (; f < 1500 && near > 60; f++) {
        run(1);
        near = apart(foe().at, hero());
        if (hearts() < life || ints('run_probe', 1)[0] !== room) near = 0;    // reached with a shot or a leap
      }
      assert.ok(near <= 60, `${tag}: the boss came for the hero at ${goal} (stopped ${Math.round(near)} away)`);
      slowest = Math.max(slowest, f);
    }
    emu.loadState(start);
  }

  // A fight: circle, slash and dash.
  let wet = 0, frames = 0, dry = 0;
  for (; frames < 2400 && hearts() > 0 && ints('run_probe', 1)[0] === room; frames++) {
    const h = hero(), f = foe(), dx = f.at[0] - h[0], dy = f.at[1] - h[1], sx = dx - dy, sy = (dx + dy) / 2;
    const away = Math.floor(frames / 90) % 3 === 2;
    let b = 0;
    if (f.kind >= 0) {
      const s = away ? -1 : 1;
      if (Math.abs(sx) > 8) b |= sx * s > 0 ? BTN.RIGHT : BTN.LEFT;
      if (Math.abs(sy) > 6) b |= sy * s > 0 ? BTN.DOWN : BTN.UP;
      if (frames % 12 === 0) b |= apart(f.at, h) < 40 ? BTN.A : BTN.R;
      if (away && frames % 45 === 0) b |= BTN.B;
    } else if (frames % 20 === 0) b = BTN.A;
    run(1, b);
    if (f.kind === kind) {
      // The biggest foes stay on floor (a leap passes over a pond, but lands beside it).
      const c = cellOf(foe().at);
      wet = grid[c] === 1 ? wet + 1 : 0;
      assert.ok(wet < 60, `${tag}: the boss is not left standing in the water`);
      assert.notEqual(grid[c], 0, `${tag}: the boss is not in the wall`);
      dry++;
    }
    if (!round && frames === SETTLED) saveScreenshot(emu, `${out}/${biome}-fight.png`, 2);
  }
  // (Elsewhere its lieutenants may stay nearer than the boss.)
  if (['forest', 'marsh', 'ember'].includes(biome)) assert.ok(dry > 60 || hearts() <= 0, `${tag}: the boss fought`);
  assert.equal(ints('room_probe', 8)[7], 0, `${tag}: no move ended inside a wall`);
  assert.equal(ints('room_probe', 9)[8], 0, `${tag}: no cut-off column top was seen`);
  report.push(`${biome} ${frames} frames${slowest ? `, there within ${slowest}` : ''}`);
}
console.log(`ROM boss arenas: ${report.join('; ')}.`);
