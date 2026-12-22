// The hand screen (docs/CARDS.md), through the buttons only: the row of
// cards and its pages, putting in, taking out, swapping a rarity, choosing
// what a full hand gives up, six slots, the trip to the workshop and back, and that every card's
// text fits and leaves sprite memory with a full collection.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import { loadRom, saveScreenshot, BTN } from '../../harness/node.mjs';

const emu = loadRom();
const out = 'build/hand';
fs.mkdirSync(out, { recursive: true });

function ints(name, n) {
  const b = emu.readBytes(emu.symbols.addr('dof::' + name), n * 4);
  const v = new DataView(b.buffer, b.byteOffset, b.byteLength);
  return Array.from({ length: n }, (_, i) => v.getInt32(i * 4, true));
}
function hs() {
  const v = ints('hand_probe', 22);
  return { selected: v[0], count: v[1], size: v[2], slots: v[3],
    cards: v.slice(4, 4 + v[2]).map((k, i) => `${k}/${v[10 + i]}`),
    help_width: v[16], detail_width: v[17], free_tiles: v[18], free_sprites: v[19], replacing: v[20], kind: v[21] };
}
const step = (b = 0) => { emu.setButtons(b); emu.step(); };
const idle = (n) => { for (let i = 0; i < n; i++) step(); };
const press = (b, wait = 14) => { step(b); step(b); idle(wait); };
const shot = (name) => saveScreenshot(emu, `${out}/${name}.png`, 2);

// Save layout (src/dof_cards.cpp).
const COLLECTION = 512, TRAINING = 4096, SLOTS = COLLECTION + 1290;
const count = (k, t) => COLLECTION + 8 + k * 5 + t;
const level = (k, t) => TRAINING + 8 + k * 5 + t;
const COMMON = 0, EPIC = 3, ULTRA = 4, BLADESONG = 10;

// 1. A full collection: every rarity of the ten kinds, and Bladesong. The
//    camp's START opens the hand screen with the best hand.
emu.reset(); idle(240);
const sram = emu.sram().slice();
let total = 2;
for (let k = 0; k < 10; k++) for (let t = COMMON; t <= EPIC; t++) {
  sram[count(k, t)] = 9; sram[level(k, t)] = [4, 5, 9, 12][t]; total += 9;
}
sram[count(BLADESONG, ULTRA)] = 2;
new DataView(sram.buffer).setInt32(COLLECTION + 1292, total, true);
function boot(s) { emu.reset(); emu.setSram(s); idle(240); press(BTN.START, 40); }
boot(sram);
let h = hs();
shot('best');
assert.deepEqual([h.count, h.size, h.slots], [41, 3, 3]);
assert.equal(h.cards[0], `${BLADESONG}/${ULTRA}`, 'The best card leads');
const best = h.cards;

// 2. A on a card in the hand takes it out; again puts it back, at the end.
press(BTN.A);
assert.deepEqual(hs().cards, best.slice(1), 'Taken out');
shot('taken-out');
press(BTN.A, 3); shot('flying');
idle(14);
assert.deepEqual(hs().cards, [...best.slice(1), best[0]], 'Put back');

// 3. A full hand asks which card a new kind replaces. B backs out of that
//    without leaving the screen; START and SELECT wait for an answer.
const full = hs().cards;
for (let i = 0; i < 3; i++) press(BTN.RIGHT);
const fresh = hs().selected;
shot('full');
press(BTN.A);
assert.deepEqual([hs().replacing, hs().cards], [0, full], 'Choosing a slot, nothing changed yet');
press(BTN.LEFT); assert.equal(hs().replacing, 0, 'Left stops at the first slot');
press(BTN.RIGHT); shot('replace');
press(BTN.RIGHT); press(BTN.RIGHT);
assert.deepEqual([hs().replacing, hs().selected], [2, fresh], 'Right stops at the last slot; the new card stays chosen');
press(BTN.START, 40); press(BTN.SELECT, 40);
assert.equal(hs().replacing, 2, 'START and SELECT do nothing here');
press(BTN.B, 40);
assert.deepEqual([hs().replacing, hs().selected, hs().cards], [-1, fresh, full], 'B keeps the hand as it was');
press(BTN.A); press(BTN.RIGHT); press(BTN.A);
h = hs();
assert.equal(h.replacing, -1);
assert.deepEqual([h.cards[0], h.cards[2]], [full[0], full[2]], 'The other slots are untouched');
assert.ok(!full.includes(h.cards[1]), 'The new card took the middle slot');
shot('replaced');
boot(sram);                                              // the best hand again

// 4. R turns the page; another rarity of a kind in the hand swaps in place.
press(BTN.L);
assert.equal(hs().selected, 0, 'L stops at the first card');
press(BTN.R); press(BTN.R);
assert.equal(hs().selected, 12, 'R turns the page');
press(BTN.LEFT);                                         // card 11: Rare Swift Feet
assert.equal(hs().selected, 11, 'Left crosses to the page before');
shot('swap');
press(BTN.A);
assert.deepEqual(hs().cards, hs().cards.map(c => c === '0/3' ? '0/2' : c));
assert.ok(hs().cards.includes('0/2'), `The Rare Swift Feet took the Epic one's place (${hs().cards})`);
assert.equal(hs().size, 3);

// 5. SELECT visits the workshop, and B there comes back with the hand kept.
const kept = hs().cards;
press(BTN.SELECT, 40);
assert.equal(ints('workshop_probe', 1)[0], 0, 'The workshop opened');
press(BTN.B, 40);
assert.deepEqual(hs().cards, kept, 'Back with the same hand');

// 6. Six slots, filled, and every card looked at.
const six = emu.sram().slice();
six[SLOTS] = 6;
boot(six);
h = hs();
assert.equal(h.slots, 6);
let added = 0, asked = 0;
const visited = new Set();
let tiles = h.free_tiles, sprites = h.free_sprites;
for (let i = 0; i < 41; i++) {
  h = hs();
  visited.add(h.selected);
  if (h.size < 6 && i > 2) { press(BTN.A); if (hs().size > h.size) added++; else if (hs().size < h.size) press(BTN.A); }
  if (i === 8) shot('six');
  h = hs();
  tiles = Math.min(tiles, h.free_tiles); sprites = Math.min(sprites, h.free_sprites);
  // Every new kind's name fits the question, with sprite memory to spare.
  if (h.size === 6 && !h.cards.some(c => c.split('/')[0] === String(h.kind))) {
    press(BTN.A);
    assert.equal(hs().replacing, 0, `Card ${h.selected} asks for a slot`);
    for (let s = 1; s < 6; s++) {
      press(BTN.RIGHT, 4);
      tiles = Math.min(tiles, hs().free_tiles); sprites = Math.min(sprites, hs().free_sprites);
    }
    assert.equal(hs().replacing, 5);
    if (!asked++) shot('replace-six');
    press(BTN.B);
  }
  press(BTN.RIGHT, 6);
}
h = hs();
assert.equal(visited.size, 41, 'Right reaches every card');
assert.equal(h.size, 6, `The hand filled up (${added} added)`);
assert.equal(new Set(h.cards.map(c => c.split('/')[0])).size, 6, 'one of each kind');
shot('last-page');
assert.ok(h.help_width <= 166, `Help lines clear the B key (${h.help_width})`);
assert.ok(h.detail_width <= 118, `The effect clears the attribute icons (${h.detail_width})`);
assert.ok(tiles >= 300 && sprites >= 8, `Sprite memory is left (${tiles} tiles, ${sprites} sprites)`);

// 7. START sets out with exactly that hand, B's trip to camp keeps it too.
press(BTN.B, 40); press(BTN.START, 40);
assert.deepEqual(hs().cards, h.cards, 'B saved the hand');
press(BTN.START, 60);
const v = ints('card_probe', 17);
assert.deepEqual(v.slice(5, 5 + v[4]).map((k, i) => `${k}/${v[11 + i]}`), h.cards, 'The run uses it');

console.log(`ROM hand screen: row and pages, put in, take out, swap, full hand, workshop and back, six slots, ` +
  `41 cards' text fits (${tiles} tiles and ${sprites} sprites left).`);
