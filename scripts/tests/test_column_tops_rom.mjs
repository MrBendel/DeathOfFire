// The cavern's stalagmites and the ice spires are drawn without a top: they are
// meant to run on up out of the picture. Wherever the hero goes, the place where
// the art stops must stay off screen. This takes the hero to the highest spots
// all across every cavern and frost room, dashing up at each.
//
// Arguments: how many frames later to set out (other seeds), and one biome.
import assert from 'node:assert/strict';
import { loadRom, BTN } from '../../harness/node.mjs';
import { SIZE, FAR, cellOf, distances, planOf, walkTo } from './level_walk.mjs';

const LATER = Number(process.argv[2] || 0), ONLY = process.argv[3];
const ROOMS = new Map([[11, 'cavern'], [13, 'cavern'], [16, 'frost'], [17, 'frost']]);  // room_shape, built rooms
for (let i = 0; i < 8; i++) { ROOMS.set(18 + 24 + i, 'cavern'); ROOMS.set(18 + 32 + i, 'frost'); }
ROOMS.set(66 + 3, 'cavern'); ROOMS.set(66 + 4, 'frost');                                // boss arenas

const emu = loadRom();
const run = (n, b = 0) => { for (let i = 0; i < n; i++) { emu.setButtons(b); emu.step(); } };
const ints = (name, n) => {
  const b = emu.readBytes(emu.symbols.addr('dof::' + name), n * 4), v = new DataView(b.buffer, b.byteOffset, b.byteLength);
  return Array.from({ length: n }, (_, i) => v.getInt32(i * 4, true));
};
const probe = () => { const p = ints('room_probe', 10); return { shape: p[0], entered: p[1], tops: p[8], columns: p[9] }; };
const hero = () => ints('motor_probe', 2).map(x => x / 4096);
const sideways = c => c % SIZE - Math.floor(c / SIZE), down = c => c % SIZE + Math.floor(c / SIZE);

emu.reset(); run(210 + LATER); run(1, BTN.START); run(200);
const bad = [], columns = [];
for (let k = 0; k < 72; k++) {
  const { entered } = probe();
  run(2, BTN.R | BTN.SELECT); run(2);
  for (let tries = 0; tries < 6 && probe().entered === entered; tries++) {
    run(2, BTN.SELECT);
    for (let f = 0; probe().entered === entered && f < 60; f++) run(1);
  }
  const { shape, tops } = probe(), biome = ROOMS.get(shape);
  if (!biome || (ONLY && ONLY !== biome)) { run(8); continue; }
  run(40);
  let frames = 0;
  const fresh = emu.saveState();                // falls cost hearts: start each climb with all of them
  const dashes = () => { for (const b of [BTN.UP, BTN.UP | BTN.LEFT, BTN.UP | BTN.RIGHT]) { run(3, b); run(2, b | BTN.B); run(26, b); } };
  if (shape >= 18) {
    // The highest reachable cell in each strip across the room.
    const grid = planOf(emu), d = distances(grid, cellOf(hero()));
    let climbs = 0;
    for (let strip = -16; strip <= 16; strip += 4) {
      const cells = [...grid.keys()].filter(c => d[c] < FAR && Math.abs(sideways(c) - strip) < 2).sort((a, b) => down(a) - down(b));
      if (!cells.length) continue;
      emu.loadState(fresh);
      assert.ok(walkTo(emu, cells[0]) >= 0, `room ${shape}: the hero got to ${cellOf(hero())}, not ${cells[0]} (hearts ${ints('combat_probe', 5)[4]})`);
      dashes();
      climbs++;
      frames += probe().tops - tops;
    }
    assert.ok(climbs >= 3, `room ${shape}: ${climbs} high spots visited`);
  } else {
    for (const b of [BTN.UP, BTN.LEFT, BTN.UP, BTN.RIGHT, BTN.UP, BTN.RIGHT, BTN.UP]) { run(90, b); dashes(); }
  }
  const now = probe();
  if (shape < 18) frames = now.tops - tops;
  columns.push(`${shape}: ${now.columns}`);
  if (frames) bad.push(`room ${shape} showed a cut-off top for ${frames} frames`);
  emu.loadState(fresh);
}
assert.equal(columns.length, ONLY ? 11 : 22);
assert.deepEqual(bad, []);
console.log(`ROM column tops: never on screen in ${columns.length} rooms (columns in room ${columns.join(', ')}).`);
