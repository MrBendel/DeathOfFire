// The card workshop (docs/CARD_PROGRESSION.md), through the buttons only:
// (a list of commands under the card; Right steps to the attribute icons)
// an older save gains training without losing its cards; L at camp opens the
// collection; holding A Enhances with spare copies of the same card, faster
// and faster, and stops at level 5 to wait for an awakening; letting go stops
// it; Awaken spends gems; Scrap trades a spare for Embers; Fuse makes
// Bladesong from a level-5 Sharp Edge and Keen Eye; all of it survives a
// restart; and the screens leave sprite memory to spare.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import { loadRom, saveScreenshot, BTN } from '../../harness/node.mjs';

const emu = loadRom();
const out = 'build/workshop';
fs.mkdirSync(out, { recursive: true });

function ints(name, n) {
  const b = emu.readBytes(emu.symbols.addr('dof::' + name), n * 4);
  const v = new DataView(b.buffer, b.byteOffset, b.byteLength);
  return Array.from({ length: n }, (_, i) => v.getInt32(i * 4, true));
}
const W = ['mode', 'kind', 'tier', 'selected', 'level', 'growth', 'spares', 'gems', 'embers', 'meter',
  'offered', 'holds', 'milestone_stops', 'holding', 'flight', 'button', 'free_tiles', 'free_sprites',
  'chip_focus', 'chip', 'ready_enhance', 'ready_fuse', 'ready_scrap', 'rows', 'awaken_ready', 'help_width',
  'popup_width', 'badges'];
const ws = () => Object.fromEntries(ints('workshop_probe', W.length).map((v, i) => [W[i], v]));
const cardProbe = () => { const v = ints('card_probe', 29); return { found_total: v[18], gems: v[24], enhanced: v[25], awakened: v[26], fused: v[27], scrapped: v[28] }; };

function step(b = 0) { emu.setButtons(b); emu.step(); }
function press(b, wait = 8) { step(b); step(b); for (let i = 0; i < wait; i++) step(); }
function idle(n) { for (let i = 0; i < n; i++) step(); }

// Save layout (src/dof_cards.cpp): the collection at 512, training at 4096.
const COLLECTION = 512, TRAINING = 4096;
const count = (k, t) => COLLECTION + 8 + k * 5 + t;
const FOUND_TOTAL = COLLECTION + 1292;
const LEVEL = (k, t) => TRAINING + 8 + k * 5 + t;
const GEMS = TRAINING + 8 + 1280 + 2560 + 1280;
const SWIFT = 0, DASH_LENGTH = 2, SHARP = 4, KEEN = 5, IRON = 7, EMBER = 9, BLADESONG = 10;
const COMMON = 0, UNCOMMON = 1, RARE = 2, EPIC = 3, ULTRA = 4;

// 1. An older save: cards, but no training block yet.
emu.reset();
idle(240);
const sram = emu.sram().slice();
const dv = new DataView(sram.buffer);
sram[count(SHARP, COMMON)] = 40;
sram[count(KEEN, RARE)] = 12;
sram[count(IRON, COMMON)] = 2;
sram[count(SWIFT, UNCOMMON)] = 3;
sram[count(EMBER, EPIC)] = 1;
dv.setInt32(FOUND_TOTAL, 58, true);
for (let i = 0; i < 8; i++) sram[TRAINING + i] = 0xff;        // no training yet
function boot(s) { emu.reset(); emu.setSram(s); idle(240); }
boot(sram);
let saved = emu.sram();
assert.equal(String.fromCharCode(...saved.slice(TRAINING, TRAINING + 7)), 'DOFTRN1', 'The training block is added');
assert.equal(saved[count(SHARP, COMMON)], 40, 'The collection is kept');
assert.equal(saved[LEVEL(SHARP, COMMON)], 1, 'Every card starts at level 1');
assert.equal(new DataView(saved.buffer).getInt32(GEMS, true), 0, 'No gems yet');

// Give the save 3 gems to awaken with, as if from an elite and a boss.
const withGems = emu.sram().slice();
new DataView(withGems.buffer).setInt32(GEMS, 3, true);
boot(withGems);

// 2. L at camp opens the collection: rarest first, each rarity on its own.
press(BTN.L, 40);
let w = ws();
saveScreenshot(emu, `${out}/collection.png`, 2);
assert.equal(w.mode, 0, 'The collection opens');
assert.deepEqual([w.kind, w.tier], [EMBER, EPIC], 'The Epic card comes first');
assert.equal(w.badges, 4, 'Every card with a spare is marked; the lone Epic is not');
for (let f = 0; f < 34; f++) step(BTN.RIGHT);           // held: it repeats after 20 frames, then every 6
idle(8);
w = ws();
assert.equal(w.selected, 3 + 1, 'Holding a direction repeats it');
press(BTN.LEFT);
w = ws();
assert.deepEqual([w.kind, w.tier], [SHARP, COMMON], 'Then Rare, Uncommon and the Commons');

// 3. Open the card and hold A: copies stream in and stop at level 5.
press(BTN.A, 20);
w = ws();
assert.equal(w.mode, 1, 'The card screen opens');
assert.equal(w.level, 1);
assert.equal(w.rows, 3, 'Sharp Edge has a recipe, so Fuse is listed');
assert.equal(w.ready_fuse, 0, 'but not usable at level 1');
saveScreenshot(emu, `${out}/card.png`, 2);
assert.equal(w.spares, 39, 'One copy is the card; the rest are spares');
const gaps = [];
let last = -1;
for (let f = 0; f < 400; f++) {
  step(BTN.A);
  const n = ws().offered;
  if (n !== last) { if (last >= 0) gaps.push(f); last = n; }
  if (f === 70) saveScreenshot(emu, `${out}/enhancing.png`, 2);
}
idle(30);
w = ws();
saveScreenshot(emu, `${out}/milestone.png`, 2);
// Common copies give 20 growth; levels 1-4 need 30, 40, 50 and 60: nine copies.
assert.equal(w.offered, 9, `Nine copies reach level 5 (${w.offered})`);
assert.equal(w.level, 5, 'Level 5');
assert.equal(w.milestone_stops, 1, 'The stream stopped at the level-5 attribute');
assert.equal(w.holding, 0, 'Holding A no longer feeds it');
assert.equal(w.spares, 30);
const spacing = gaps.slice(1).map((f, i) => f - gaps[i]);
assert.ok(spacing.every((d, i) => i === 0 || d <= spacing[i - 1] + 10), `The stream speeds up (${spacing})`);
assert.ok(Math.min(...spacing) >= 16, `Never faster than the floor (${spacing})`);

// 4. A new hold goes past the locked attribute; letting go stops it.
const before = ws().offered;
for (let f = 0; f < 40; f++) step(BTN.A);
idle(120);
w = ws();
assert.equal(w.offered - before, 2, `A 40-frame hold used two copies (${w.offered - before})`);
assert.equal(w.holding, 0, 'Releasing A stopped the stream');
assert.equal(w.flight, -1, 'The last copy landed');
assert.equal(w.growth, 40, 'Growth carries over within the level');

// 5. The attributes are icons: Right steps over to them, straight to the one
//    that can be awakened, and a pop-up spells it out. A on the level-9 one
//    does nothing yet; A on the level-5 one awakens it for one gem.
assert.equal(ws().awaken_ready, 1, 'The level-5 icon pulses');
press(BTN.RIGHT, 10);
assert.equal(ws().chip_focus, 1, 'Right picks the attribute icons');
assert.equal(ws().chip, 0);
saveScreenshot(emu, `${out}/attribute-ready.png`, 2);
press(BTN.RIGHT, 10);
assert.equal(ws().chip, 1, 'Right moves the pop-up to the level-9 icon');
saveScreenshot(emu, `${out}/attribute-popup.png`, 2);
press(BTN.A, 10);
assert.equal(ws().gems, 3, 'The level-9 attribute waits for level 9');
press(BTN.LEFT, 10);
press(BTN.A, 30);
saveScreenshot(emu, `${out}/awakened.png`, 2);
assert.equal(ws().gems, 2, 'Awakening from the icon spent a gem');
assert.equal(cardProbe().awakened, 1);
assert.equal(ws().awaken_ready, 0, 'Nothing pulses until level 9');
press(BTN.LEFT, 10);
assert.equal(ws().chip_focus, 0, 'Left from the first icon goes back to the commands');

// 6. Scrap: asks first, then trades a spare for an Ember.
press(BTN.UP);                                         // Enhance wraps round to Scrap
assert.equal(ws().button, 2);
const spares = ws().spares, embers = ws().embers;
press(BTN.A, 10);
assert.equal(ws().mode, 3, 'Scrap asks first');
saveScreenshot(emu, `${out}/scrap.png`, 2);
press(BTN.B, 10);
assert.equal(ws().spares, spares, 'B keeps the card');
press(BTN.A, 10); press(BTN.DOWN); press(BTN.A, 10);
assert.deepEqual([ws().mode, ws().spares], [1, spares], 'So does No');
press(BTN.A, 10); press(BTN.A, 10);
assert.equal(ws().spares, spares - 1, 'A scrapped one copy');
assert.equal(ws().embers, embers + 1, 'For one Ember');

// 7. Fuse needs both cards at level 5: train the Rare Keen Eye first.
press(BTN.UP);                                         // Fuse
assert.equal(ws().button, 1);
press(BTN.A, 10);
assert.equal(ws().mode, 2, 'The fuse preview opens');
saveScreenshot(emu, `${out}/fuse-preview.png`, 2);
press(BTN.A, 10);
assert.equal(cardProbe().fused, 0, 'Keen Eye is still level 1: nothing is used up');
press(BTN.B, 10);
press(BTN.L, 20); press(BTN.L, 20);                    // back two cards: the Rare Keen Eye
w = ws();
assert.deepEqual([w.kind, w.tier], [KEEN, RARE]);
assert.equal(w.button, 0, 'A newly opened card starts on Enhance');
for (let f = 0; f < 200; f++) step(BTN.A);
idle(30);
w = ws();
assert.equal(w.level, 5, 'Three Rare copies (75 growth each) reach level 5');
assert.equal(w.growth, 45);
press(BTN.DOWN);                                       // Fuse
assert.equal(ws().ready_fuse, 1, 'Both cards are level 5: Fuse lights up');
press(BTN.A, 10);
saveScreenshot(emu, `${out}/fuse-ready.png`, 2);
press(BTN.A, 40);
saveScreenshot(emu, `${out}/fused.png`, 2);
w = ws();
let cp = cardProbe();
assert.equal(cp.fused, 1, 'Fused');
assert.deepEqual([w.kind, w.tier], [BLADESONG, ULTRA], 'Bladesong, Ultra-rare');
assert.equal(w.level, 5, 'It keeps the stronger card\'s level');
assert.equal(w.growth, 45, 'and its growth (Keen Eye had more)');
assert.equal(w.spares, 0);
assert.deepEqual([w.ready_enhance, w.ready_scrap], [0, 0], 'No spares: Enhance and Scrap are dimmed');
assert.equal(w.rows, 2, 'Bladesong has no recipe, so Fuse is not listed');
assert.ok(w.help_width <= 166, `Help lines clear the B key (${w.help_width})`);
assert.ok(w.popup_width <= 136, `Pop-up lines fit (${w.popup_width})`);
saved = emu.sram();
assert.equal(saved[count(KEEN, RARE)], 12 - 3 - 1, 'The trained Keen Eye was used up; its spares stay');
assert.equal(saved[LEVEL(KEEN, RARE)], 1, 'and go back to level 1');
assert.equal(saved[count(SHARP, COMMON)], 40 - 11 - 1 - 1, 'One Sharp Edge was used up');
assert.equal(saved[LEVEL(SHARP, COMMON)], 1);
assert.ok(ws().free_tiles >= 300, `The card screen leaves sprite tiles (${ws().free_tiles})`);
assert.ok(ws().free_sprites >= 8, `and sprites (${ws().free_sprites})`);

// 8. Back to camp, restart: everything was saved.
press(BTN.B, 10); press(BTN.B, 40);
boot(emu.sram().slice());
press(BTN.L, 40);
w = ws();
assert.deepEqual([w.kind, w.tier], [BLADESONG, ULTRA], 'Bladesong leads the collection after a restart');
press(BTN.A, 20);
w = ws();
assert.equal(w.level, 5);
assert.equal(w.gems, 2, 'Gems were saved');

// 9. The hand screen can take Bladesong, and the run uses it.
press(BTN.B, 10); press(BTN.B, 40);
press(BTN.START, 40);                                  // camp -> hand screen
const hand = () => { const v = ints('card_probe', 17); return { size: v[4], kinds: v.slice(5, 11), tiers: v.slice(11, 17) }; };
saveScreenshot(emu, `${out}/hand.png`, 2);
press(BTN.START, 60);
const h = hand();
assert.ok(h.kinds.slice(0, h.size).includes(BLADESONG), `The best hand includes Bladesong (${h.kinds})`);

// 10. A full collection: every card's screen, command and icon, for text that
//     would run out of its window and for sprite memory.
const full = emu.sram().slice();
let owned = 0;
for (let k = 0; k < 10; k++) for (let t = COMMON; t <= EPIC; t++) {
  full[count(k, t)] = 9; full[LEVEL(k, t)] = [4, 5, 9, 12][t]; owned += 9;
}
full[count(BLADESONG, ULTRA)] = 2;
new DataView(full.buffer).setInt32(FOUND_TOTAL, owned + 2, true);
new DataView(full.buffer).setInt32(GEMS, 4, true);
boot(full);
press(BTN.L, 40);
saveScreenshot(emu, `${out}/full-collection.png`, 2);
let tiles = ws().free_tiles, sprites = ws().free_sprites;
press(BTN.R, 20);
assert.equal(ws().selected, 12, 'R turns the page');
saveScreenshot(emu, `${out}/full-page2.png`, 2);
press(BTN.L, 20);
press(BTN.A, 20);
const visited = new Set();
for (let i = 0; i < 41; i++) {
  w = ws();
  visited.add(`${w.kind}/${w.tier}`);
  for (let r = 0; r < w.rows; r++) press(BTN.DOWN, 3);
  press(BTN.RIGHT, 4);
  for (let c = 0; c < 5; c++) press(BTN.RIGHT, 3);
  if ([DASH_LENGTH, EMBER].includes(w.kind) && w.tier === EPIC) saveScreenshot(emu, `${out}/full-card${w.kind}.png`, 2);
  w = ws();
  tiles = Math.min(tiles, w.free_tiles); sprites = Math.min(sprites, w.free_sprites);
  press(BTN.B, 4);
  press(BTN.R, 8);
}
w = ws();
assert.equal(visited.size, 41, 'R visits every card');
assert.deepEqual([w.kind, w.tier], [BLADESONG, ULTRA], 'R went through every card and back round');
assert.ok(w.help_width <= 166, `Every help line clears the B key (${w.help_width})`);
assert.ok(w.popup_width <= 136, `Every pop-up fits (${w.popup_width})`);
assert.ok(tiles >= 300 && sprites >= 8, `A full page and every card leave sprite memory (${tiles} tiles, ${sprites} sprites)`);

console.log(`ROM workshop: older save kept, collection order, hold-to-Enhance (gaps ${spacing.join(',')} frames, stops at ` +
  `level 5, release stops it), attribute icons with a pop-up, commands and help bar, Awaken, Scrap, Bladesong fusion, saved across a restart, used in the hand, every card's text fits (${tiles} tiles and ${sprites} sprites left).`);
