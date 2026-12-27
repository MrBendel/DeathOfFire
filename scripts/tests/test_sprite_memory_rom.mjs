// Every arena leaves room in sprite memory for the fight. The GBA has 1024
// sprite tiles; the hero, HUD and props are loaded when a room starts, and
// what's left has to hold the enemies (a 64x64 elite takes 64 tiles a frame,
// and briefly two frames while it changes pose), the spin, card reveals and
// effects. When props took too much, elites failed to load and stopped the
// game, and the spin was skipped.
//
// Tall props cost the most, and the cost is per kind of prop in a room, not
// per prop: keep their frames narrow (scripts/build_prop_trim.py), give a
// room only one landmark kind (a forest room has the giant oak or the
// colossal redwoods, not both), and check this after adding any.
import assert from 'node:assert/strict';
import { loadRom, BTN, setOutToGlade } from '../../harness/node.mjs';
import {selectCampHero} from './camp_hero_helpers.mjs';

// What a room needs left after its props (and, in the first room, the chest
// and its prompt): two elites changing pose, the spin and a card reveal at
// once. With the giant oak, redwoods and oaks all in one forest room it had
// 302 to 354, and elites failed to load.
const MIN_FREE_TILES = 480;

const emu = loadRom();
const room = emu.symbols.addr('dof::room_probe');
const pal = emu.symbols.addr('dof::palette_probe');
const i32 = (a, i) => new DataView(emu.readBytes(a + i * 4, 4).buffer).getInt32(0, true);
// room_shape order (include/dof_room_gen.h); add a name when adding an arena.
const NAMES = ['clearing', 'sandstone', 'sanctum', 'ravine', 'shrine', 'river', 'boss',
               'brook', 'causeway', 'chasm', 'ember', 'gorge', 'desert boss', 'cavern boss', 'marsh', 'marsh boss', 'frost', 'frost boss',
               ...['forest', 'marsh', 'desert', 'cavern', 'frost', 'ember'].flatMap(b =>
                 ['bend', 'hall', 'courtyard', 'islands', 'crossroads', 'switchback', 'lake', 'gorge'].map(t => `${b} ${t}`)),
               ...['forest', 'marsh', 'desert', 'cavern', 'frost', 'ember'].map(b => `${b} arena`)];
const BOSS = 6;
const run = (n, b = 0) => { for (let i = 0; i < n; i++) { emu.setButtons(b); emu.step(); } };
const tap = b => { run(2, b); run(2); };

emu.reset();
const selectedHero=Number(process.env.DOF_TEST_HERO||0);
if(selectedHero){
 run(240);selectCampHero(emu,selectedHero);tap(BTN.START);run(60,BTN.L);run(80);
}else{
 for (let i = 0; i < 330; i++) { emu.setButtons(setOutToGlade(i)); emu.step(); }
}

const seen = new Map();
for (let k = 0; k < NAMES.length; k++) {
  if (k) {
    const before = i32(room, 0);
    for (let t = 0; t < 6 && i32(room, 0) === before; t++) { tap(BTN.SELECT); run(100); }
  }
  if (i32(room, 0) !== BOSS) tap(BTN.R | BTN.SELECT);   // clear enemies: measure the room itself
  run(60);
  const shape = i32(room, 0);
  seen.set(NAMES[shape], i32(pal, 3));
}

assert.equal(seen.size, NAMES.length, `visited ${seen.size} of ${NAMES.length} arenas`);
const report = [...seen].map(([n, free]) => `${n} ${free}`).join(', ');
for (const [name, free] of seen) {
  assert.ok(free >= MIN_FREE_TILES,
    `${name} leaves ${free} sprite tiles free after its props, under ${MIN_FREE_TILES} (all: ${report})`);
}
assert.equal(i32(pal, 6), 0, 'no animation frame was held back for lack of tiles');
console.log(`ROM sprite memory: every arena leaves at least ${MIN_FREE_TILES} of 1024 tiles free (${report}).`);
