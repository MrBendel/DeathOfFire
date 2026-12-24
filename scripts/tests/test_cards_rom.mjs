// Cards, first slice (docs/CARDS.md): a fresh save has no cards and no hand;
// cards dropped with the playtest chord (R+START) are picked up, flip over,
// count by tier and are saved at once; luck protection turns up a Rare or
// better; the Start screen shows the hand; and after a restart, leaving camp
// opens the hand screen (best cards first), where a chosen hand is used by
// the run, changes the hero's stats and is saved for the next one.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import { loadRom, saveScreenshot, BTN, setOutToGlade } from '../../harness/node.mjs';

const emu = loadRom();
const out = 'build/cards';
fs.mkdirSync(out, { recursive: true });

function ints(name, n) {
  const b = emu.readBytes(emu.symbols.addr('dof::' + name), n * 4);
  const v = new DataView(b.buffer, b.byteOffset, b.byteLength);
  return Array.from({ length: n }, (_, i) => v.getInt32(i * 4, true));
}
const probe = () => {
  const v = ints('card_probe', 24);
  return {
    found_run: v[0], dropped_run: v[1], last_kind: v[2], last_tier: v[3], hand_size: v[4],
    hand_kinds: v.slice(5, 11), hand_tiers: v.slice(11, 17), luck: v[17], found_total: v[18],
    tiers: v.slice(19, 24),
  };
};
const hp = () => ints('combat_probe', 5)[4];
function step(buttons = 0) { emu.setButtons(buttons); emu.step(); }
function boot() { for (let i = 0; i < 300; i++) step(setOutToGlade(i)); }

// 1. A fresh save: nothing owned, nothing in the hand.
boot();
let p = probe();
assert.equal(p.found_total, 0, 'A fresh save has no cards');
assert.equal(p.hand_size, 0, 'No cards, no hand');
const baseHp = hp();

// 2. Clear the room (R+SELECT) so nothing interrupts, then drop cards at the
//    hero's feet; each is picked up and saved.
step(BTN.R | BTN.SELECT); step();
for (let f = 0; f < 30; f++) step();
const drops = 40;
let pickedAt = -1;
for (let i = 0; i < drops; i++) {
  step(BTN.R | BTN.START);
  for (let f = 0; f < 40; f++) {
    step();
    if (pickedAt < 0 && probe().found_run === 1) pickedAt = emu.frame;
    if (emu.frame === pickedAt + 28) saveScreenshot(emu, `${out}/card-flip.png`);   // illustrated front, fully open
  }
}
p = probe();
assert.equal(p.dropped_run, drops, 'Every chord dropped a card');
assert.equal(p.found_run, drops, 'Every card was picked up');
assert.equal(p.found_total, drops, 'The collection counted them');
assert.equal(p.tiers.reduce((a, b) => a + b, 0), drops, 'Tier counts add up');
assert.ok(p.tiers[0] > 0, 'Commons drop');
assert.ok(p.tiers[2] + p.tiers[3] + p.tiers[4] >= 1, 'Luck protection turned up a Rare or better in 40 drops');
assert.ok(p.last_kind >= 0 && p.last_kind < 10, 'A basic card kind');

// 3. The Start screen lists the hand (none yet this run: the hand is fixed).
step(BTN.START); step();
for (let f = 0; f < 10; f++) step();
saveScreenshot(emu, `${out}/hand-screen.png`);
step(BTN.B); step();
for (let f = 0; f < 10; f++) step();

// 4. Restart with the same battery save: the cards are still there. Leaving
//    camp now opens the hand screen, which starts with the best cards.
function press(buttons, wait = 4) { step(buttons); step(); for (let f = 0; f < wait; f++) step(); }
function restart(sram) { emu.reset(); emu.setSram(sram); boot(); }   // boot ends on the hand screen
function ownedOrder(sram) {
  // The camp list: each owned kind at its best tier, best first, ties by kind.
  const owned = [];
  for (let k = 0; k < 10; k++) {
    let best = -1;
    for (let tier = 0; tier < 5; tier++) if (sram[512 + 8 + k * 5 + tier]) best = tier;
    if (best >= 0) owned.push({ k, best });
  }
  return owned.sort((a, b) => b.best - a.best || a.k - b.k).map(o => o.k);
}
const sram = emu.sram().slice();
restart(sram);
saveScreenshot(emu, `${out}/hand-choose.png`);
p = probe();
assert.equal(p.found_total, drops, 'Cards survived the restart');
assert.equal(p.hand_size, 3, 'Three slots, three cards');
const tiers = p.hand_tiers.slice(0, 3);
assert.deepEqual([...tiers].sort((a, b) => b - a), tiers, 'Best cards first');
assert.equal(new Set(p.hand_kinds.slice(0, 3)).size, 3, 'One card of each kind');
assert.ok(tiers[0] >= 2, 'The Rare (or better) card leads the hand');
const order = ownedOrder(sram);
assert.ok(order.length >= 5, 'Forty drops found at least five kinds');
assert.deepEqual(p.hand_kinds.slice(0, 3), order.slice(0, 3), 'The best hand is the top of the list');

// 5. Choose a hand. The row shows every card you own, each rarity of a
//    kind on its own (rarest first, then card-list order), one per kind in
//    the hand: A takes a card out, puts it in, or swaps in another rarity of
//    a kind already there. Take the top card out, act on cards 3 and 4
//    (with a full hand, a second A gives up the first slot), then set out. (test_hand_rom.mjs covers the
//    screen itself.)
function ownedList(sram) {
  const list = [];
  for (let tier = 4; tier >= 0; tier--) for (let k = 0; k < 10; k++) if (sram[512 + 8 + k * 5 + tier]) list.push({ k, tier });
  return list;
}
const list = ownedList(sram);
let simHand = p.hand_kinds.slice(0, 3).map((k, i) => ({ k, tier: tiers[i] }));
let wasFull = false;
function simA(row) {
  const c = list[row], at = simHand.findIndex(h => h.k === c.k);
  if (at >= 0 && simHand[at].tier !== c.tier) simHand[at] = c;
  else if (at >= 0) simHand.splice(at, 1);
  else if (simHand.length < 3) simHand.push(c);
  else { press(BTN.A); simHand[0] = c; wasFull = true; }     // the first slot
}
press(BTN.A); simA(0);                          // card 0: take out
assert.equal(probe().hand_size, 3, 'Nothing is saved until you leave');
press(BTN.RIGHT); press(BTN.RIGHT); press(BTN.RIGHT);
press(BTN.A); simA(3);                          // card 3
press(BTN.RIGHT);
press(BTN.A); simA(4);                          // card 4
saveScreenshot(emu, `${out}/hand-full.png`);
press(BTN.START, 60);
p = probe();
const chosen = simHand.map(h => h.k);
assert.equal(p.found_run, 0, 'A new run has found nothing yet');
assert.deepEqual(p.hand_kinds.slice(0, simHand.length), chosen, 'The run uses the chosen hand');
assert.deepEqual(p.hand_tiers.slice(0, simHand.length), simHand.map(h => h.tier), 'at the chosen rarities');
assert.equal(p.hand_size, simHand.length, wasFull ? 'The full hand stayed full' : 'The hand has what was chosen');

// 6. The hand's stats: a hand with Thick Hide has more health.
const THICK_HIDE = 6;
if (chosen.includes(THICK_HIDE)) assert.ok(hp() > baseHp, 'Thick Hide raises max health');
step(BTN.START); step();
for (let f = 0; f < 10; f++) step();
saveScreenshot(emu, `${out}/hand-screen-2.png`);
step(BTN.B); step();

// 7. The choice is saved: after another restart the hand screen opens with it.
restart(emu.sram().slice());
p = probe();
assert.deepEqual(p.hand_kinds.slice(0, chosen.length), chosen, 'The chosen hand was saved');
press(BTN.START, 60);
assert.deepEqual(probe().hand_kinds.slice(0, chosen.length), chosen, 'And the next run uses it');

const result = { first_run: probe(), hand_tiers: tiers, hp: hp(), base_hp: baseHp };
fs.writeFileSync(`${out}/results.json`, JSON.stringify(result, null, 1));
console.log('cards ok:', JSON.stringify({ tiers: p.tiers, hand: p.hand_kinds.slice(0, 3), hand_tiers: tiers }));
