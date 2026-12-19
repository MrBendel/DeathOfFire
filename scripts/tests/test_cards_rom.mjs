// Cards, first slice (docs/CARDS.md): a fresh save has no cards and no hand;
// cards dropped with the playtest chord (R+START) are picked up, flip over,
// count by tier and are saved at once; luck protection turns up a Rare or
// better; the Start screen shows the hand; and after a restart the saved
// cards become the hand, whose stats change the hero (Long Dash, Thick Hide).
import assert from 'node:assert/strict';
import fs from 'node:fs';
import { loadRom, saveScreenshot, BTN } from '../../harness/node.mjs';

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
function boot() { for (let i = 0; i < 300; i++) step(i === 210 ? BTN.START : 0); }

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
    if (emu.frame === pickedAt + 12) saveScreenshot(emu, `${out}/card-flip.png`);   // fully flipped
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

// 4. Restart with the same battery save: the cards are still there and the
//    best of them are the hand.
const sram = emu.sram().slice();
emu.reset();
emu.setSram(sram);
boot();
p = probe();
assert.equal(p.found_total, drops, 'Cards survived the restart');
assert.equal(p.found_run, 0, 'A new run has found nothing yet');
assert.equal(p.hand_size, 3, 'Three slots, three cards');
const tiers = p.hand_tiers.slice(0, 3);
assert.deepEqual([...tiers].sort((a, b) => b - a), tiers, 'Best cards first');
assert.equal(new Set(p.hand_kinds.slice(0, 3)).size, 3, 'One card of each kind');
assert.ok(tiers[0] >= 2, 'The Rare (or better) card leads the hand');

// 5. The hand's stats: a hand with Thick Hide has more health.
const THICK_HIDE = 6;
const thick = p.hand_kinds.slice(0, 3).indexOf(THICK_HIDE);
if (thick >= 0) assert.ok(hp() > baseHp, 'Thick Hide raises max health');

step(BTN.START); step();
for (let f = 0; f < 10; f++) step();
saveScreenshot(emu, `${out}/hand-screen-2.png`);
step(BTN.B); step();

const result = { first_run: probe(), hand_tiers: tiers, hp: hp(), base_hp: baseHp };
fs.writeFileSync(`${out}/results.json`, JSON.stringify(result, null, 1));
console.log('cards ok:', JSON.stringify({ tiers: p.tiers, hand: p.hand_kinds.slice(0, 3), hand_tiers: tiers }));
