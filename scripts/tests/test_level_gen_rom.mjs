// Generated levels, played in the ROM: every template of every biome with
// fresh seeds. Each room must be fully reachable, fit the tile budget, stand
// its props and spots on floor and be walkable from the start to the far end;
// and a foe left at the start must find its way there after the hero.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import { loadRom, saveScreenshot, BTN } from '../../harness/node.mjs';
import { SIZE, FAR, cellOf, planOf, walkTo as walk } from './level_walk.mjs';

// Arguments: rounds, how many frames later to set out (other seeds), and one
// biome to check instead of all.
const ROUNDS = Number(process.argv[2] || 1), LATER = Number(process.argv[3] || 0), ONLY = process.argv[4];
const BIOMES = ['forest', 'marsh', 'desert', 'cavern', 'frost', 'ember'], ALL = 18 + 48 + 6;
const NAMES = ['bend', 'hall', 'courtyard', 'islands', 'crossroads', 'switchback', 'lake', 'gorge', 'arena'];
const FIRST = 18, ARENAS = FIRST + 48;              // room_shape::generated, ::boss_arenas
const shapeOf = p => p.layout === 8 ? ARENAS + p.biome : FIRST + p.biome * 8 + p.layout;
const biomeOf = s => BIOMES[s >= ARENAS ? s - ARENAS : Math.floor((s - FIRST) / 8)];
const out = 'build/level-check';
fs.mkdirSync(out, { recursive: true });

const emu = loadRom();
const run = (n, b = 0) => { for (let i = 0; i < n; i++) { emu.setButtons(b); emu.step(); } };
const ints = (name, n) => {
  const b = emu.readBytes(emu.symbols.addr('dof::' + name), n * 4);
  const v = new DataView(b.buffer, b.byteOffset, b.byteLength);
  return Array.from({ length: n }, (_, i) => v.getInt32(i * 4, true));
};
const shape = () => ints('room_probe', 1)[0];
const level = () => {
  const [layout, biome, seed, tries, thrift, tiles, , , , nodes, floor, unreachable, hero, exit, route, failed] = ints('level_probe', 16);
  return { layout, biome, seed, tries, thrift, tiles, nodes, floor, unreachable, hero, exit, route, failed };
};
const hero = () => ints('motor_probe', 2).map(x => x / 4096);
const walkTo = goal => walk(emu, goal);

const rows = [], seen = new Set();
let slowest = 0, longest = 0;
const starts = new Set();
for (let k = 0; k < ROUNDS * ALL; k++) {
  if (k % ALL === 0) {
    // A fresh run each round, setting out a little later: a different first room.
    emu.reset(); run(210 + LATER + k); run(1, BTN.START); run(200);
    starts.add(`${ints('level_probe', 3)}`);
  }
  const before = shape(), entered = ints('room_probe', 2)[1];
  run(2, BTN.R | BTN.SELECT); run(2);           // no foes to meet on the way
  let took;
  for (let tries = 0; tries < 6 && ints('room_probe', 2)[1] === entered; tries++) {   // a banner can swallow it
    run(2, BTN.SELECT);
    for (took = 2; ints('room_probe', 2)[1] === entered && took < 60; took++) run(1);
  }
  assert.notEqual(shape(), before, 'SELECT moves on');
  if (shape() < FIRST || (ONLY && biomeOf(shape()) !== ONLY)) { run(8); continue; }
  slowest = Math.max(slowest, took);
  run(30);

  const p = level(), name = `${BIOMES[p.biome]}-${NAMES[p.layout]}`, tag = `${name} seed ${p.seed}`;
  assert.equal(shapeOf(p), shape());
  assert.equal(p.failed, 0, `${tag}: a plan was found`);
  assert.equal(p.unreachable, 0, `${tag}: every floor cell can be reached`);
  // (In the acts with deep gorges the last resort only repeats one stretch of cliff.)
  assert.ok(p.tiles <= 860 && p.thrift < (['desert', 'cavern', 'frost', 'ember'].includes(BIOMES[p.biome]) ? 3 : 2), `${tag}: fits in ${p.tiles} tiles without cutting back to plain grass`);
  assert.ok(p.route >= 6, `${tag}: ${p.route} cells from start to end`);
  const [, , badSpots, badSolids, , x, y] = ints('room_probe', 7);
  assert.equal(badSpots, 0, `${tag}: spots on floor (near ${x},${y})`);
  assert.equal(badSolids, 0, `${tag}: props on floor (near ${x},${y})`);
  seen.add(`${name}:${p.seed}`);

  if (p.layout === 8) {
    // The boss stands in the middle with room all round, well away from the hero, who comes in below it.
    const grid = planOf(emu), u = c => c % SIZE, v = c => Math.floor(c / SIZE), mid = 10 * SIZE + 10;
    for (let i = 0; i < 9; i++) assert.ok(grid[mid + (Math.floor(i / 3) - 1) * SIZE + i % 3 - 1] >= 2, `${tag}: the middle is clear`);
    assert.ok(Math.hypot(u(p.hero) - 10, v(p.hero) - 10) >= 3.5, `${tag}: the hero starts away from the boss`);
    assert.ok(u(p.hero) + v(p.hero) > 24 && u(p.exit) + v(p.exit) < 16, `${tag}: in at the bottom, out at the top`);
  }

  // A foe near the start, then off to the far end.
  assert.equal(cellOf(hero()), p.hero, `${tag}: the hero starts where the plan says`);
  // An arena hazard may kill the foe on its way: then try again a little later.
  const unhurt = emu.saveState();
  let near, f, frames;
  for (let tries = 0; tries < 5; tries++) {
    if (tries) {
      emu.loadState(unhurt);       // (screenshots after this show stale scenery)
      // Let another foe use up the wait for the hazard, so it strikes early.
      run(1, BTN.R | BTN.L | BTN.DOWN); run(90 + tries * 14); run(2, BTN.R | BTN.SELECT); run(2);
    }
    run(1, BTN.R | BTN.L | (tries ? BTN.UP : BTN.DOWN)); run(1);      // the big foe lives through a hazard
    frames = walkTo(p.exit);
    if (tries === 0 || frames < 0) saveScreenshot(emu, `${out}/${name}${frames < 0 ? '-stuck' : ''}.png`, 2);
    assert.ok(frames >= 0, `${tag}: walked from ${p.hero} to ${p.exit}, got to ${cellOf(hero())}`);
    assert.equal(ints('room_probe', 8)[7], 0, `${tag}: no move ended inside the trees`);
    near = FAR;
    for (f = 0; f < 1500 && near > 44 && ints('enemy_probe', 15)[14] >= 0; f += 10) {
      run(10);
      const t = ints('enemy_probe', 14).slice(12).map(v => v / 4096), h = hero();
      near = Math.min(near, Math.hypot(t[0] - h[0], t[1] - h[1]));
    }
    if (near <= 44 || ints('enemy_probe', 15)[14] >= 0) break;     // arrived, or alive and lost
  }
  assert.ok(near <= 44, `${tag}: the foe followed (stopped ${Math.round(near)} away)`);
  longest = Math.max(longest, f);
  rows.push(p);
  emu.loadState(unhurt);                        // the foe's bites don't add up over the rounds
}
assert.equal(rows.length, ROUNDS * NAMES.length * (ONLY ? 1 : BIOMES.length));
assert.ok(seen.size >= rows.length - 1, 'Seeds differ');
assert.equal(starts.size, ROUNDS, 'Setting out at another moment gives another first room');
const most = Math.max(...rows.map(p => p.tiles));
console.log(`ROM level generator: ${rows.length} rooms from ${NAMES.length} templates in ${ONLY || 'every biome'}, all walkable end to end and followed by a foe; ` +
  `at most ${most} tiles, ready in ${slowest} frames, foe there within ${longest} frames.`);
