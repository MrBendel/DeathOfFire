// The card workshop (docs/CARD_PROGRESSION.md), through the buttons only:
// (attributes show as icons; Up picks one and a pop-up explains it)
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
  'chip_focus', 'chip', 'style_enhance', 'style_awaken', 'style_fuse', 'style_scrap'];
// Button styles: 0 ready, 1/2 chosen, 3 can't be used, 4 chosen but can't be used.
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
const SWIFT = 0, SHARP = 4, KEEN = 5, IRON = 7, EMBER = 9, BLADESONG = 10;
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
press(BTN.RIGHT); press(BTN.RIGHT); press(BTN.RIGHT);
w = ws();
assert.deepEqual([w.kind, w.tier], [SHARP, COMMON], 'Then Rare, Uncommon and the Commons');

// 3. Open the card and hold A: copies stream in and stop at level 5.
press(BTN.A, 20);
w = ws();
assert.equal(w.mode, 1, 'The card screen opens');
assert.equal(w.level, 1);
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

// 5. The attributes are icons: Up picks one and a pop-up spells it out. A
//    Common has only its level-5 and level-9 attributes. A on the level-9
//    one does nothing yet; A on the level-5 one awakens it for one gem.
press(BTN.UP, 10);
assert.equal(ws().chip_focus, 1, 'Up picks the attribute icons');
assert.equal(ws().chip, 0);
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
press(BTN.DOWN, 10);
assert.equal(ws().chip_focus, 0, 'Down goes back to the buttons');
press(BTN.RIGHT);
assert.equal(ws().style_awaken, 4, 'Awaken looks disabled while chosen: level 9 is a way off');
press(BTN.A, 10);
assert.equal(ws().gems, 2, 'The Awaken button also waits for level 9');
press(BTN.LEFT);

// 6. Scrap: asks first, then trades a spare for an Ember.
press(BTN.LEFT);                                       // Enhance wraps round to Scrap
const spares = ws().spares, embers = ws().embers;
press(BTN.A, 10);
assert.equal(ws().mode, 3, 'Scrap asks first');
press(BTN.B, 10);
assert.equal(ws().spares, spares, 'B keeps the card');
press(BTN.A, 10); press(BTN.A, 10);
assert.equal(ws().spares, spares - 1, 'A scrapped one copy');
assert.equal(ws().embers, embers + 1, 'For one Ember');

// 7. Fuse needs both cards at level 5: train the Rare Keen Eye first.
press(BTN.LEFT);                                       // Fuse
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
press(BTN.RIGHT); press(BTN.RIGHT);                    // Fuse
press(BTN.A, 10);
press(BTN.A, 40);
saveScreenshot(emu, `${out}/fused.png`, 2);
w = ws();
let cp = cardProbe();
assert.equal(cp.fused, 1, 'Fused');
assert.deepEqual([w.kind, w.tier], [BLADESONG, ULTRA], 'Bladesong, Ultra-rare');
assert.equal(w.level, 5, 'It keeps the stronger card\'s level');
assert.equal(w.growth, 45, 'and its growth (Keen Eye had more)');
assert.equal(w.spares, 0);
assert.equal(w.style_enhance, 4, 'No spares: Enhance looks disabled even though it is chosen');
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

console.log(`ROM workshop: older save kept, collection order, hold-to-Enhance (gaps ${spacing.join(',')} frames, stops at ` +
  `level 5, release stops it), attribute icons with a pop-up, Awaken, Scrap, Bladesong fusion, saved across a restart, used in the hand.`);
