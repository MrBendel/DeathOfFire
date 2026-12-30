// Sure Throw, the projectile card, through a prepared save and the buttons
// only: each awakening adds a projectile (two at most) for every hero, the
// extras hit real foes for less than the real one. Without the card nothing extra flies.
// Usage: node scripts/tests/test_extra_shots_rom.mjs [hero]
import assert from 'node:assert/strict';
import fs from 'node:fs';
import { loadRom, BTN, saveScreenshot } from '../../harness/node.mjs';
import { readInts } from './camp_hero_helpers.mjs';

const emu = loadRom(), out = 'build/extra-shots';
fs.mkdirSync(out, { recursive: true });
const ints = (name, n) => readInts(emu, name, n);
const step = b => { emu.setButtons(b || 0); emu.step(); };
const idle = n => { for (let i = 0; i < n; i++) step(); };
const names = ['throws', 'arrows', 'axes', 'hits', 'last_damage', 'knives', 'peak_bombs', 'peak_boomerangs', 'bonus', 'damage_pct'];
const probe = () => Object.fromEntries(ints('extra_probe', names.length).map((v, i) => [names[i], v]));

// Save layout (src/dof_cards.cpp): the collection at 512, training at 4096.
const SURE_THROW = 8, at = SURE_THROW * 5;
emu.reset(); idle(240);
const fresh = emu.sram().slice();
function start(hero, level, awakened) {
  const s = fresh.slice(), v = new DataView(s.buffer, s.byteOffset);
  v.setInt32(28, 4, true);          // more health
  v.setInt32(44, hero, true);
  if (level) {
    s[512 + 8 + at] = 1;
    s[4096 + 8 + at] = level;
    s[4096 + 8 + 1280 + 2560 + at] = awakened;
  }
  emu.reset(); emu.setSram(s); idle(240);
  if (level) { step(BTN.START); idle(40); }     // owning a card, the hand screen comes first
  step(BTN.START); for (let i = 0; i < 110; i++) step(i < 60 ? BTN.L : 0);
}
// Sir Scrape on the clear test floor; walk up and fight.
function fight(frames, attack) {
  for (let i = 0; i < 6; i++) { step(BTN.SELECT); idle(35); }
  step(BTN.R | BTN.L | BTN.B | BTN.DOWN); idle(90);
  for (let i = 0; i < frames && probe().hits < 3; i++) {
    const k = ints('knight_probe', 28), m = ints('motor_probe', 2);
    const dx = (k[10] - m[0]) / 4096, dy = (k[11] - m[1]) / 4096, sx = dx - dy, sy = (dx + dy) / 2;
    const dir = (Math.abs(sx) > Math.abs(sy) * .35 ? (sx > 0 ? BTN.RIGHT : BTN.LEFT) : 0) |
                (Math.abs(sy) > Math.abs(sx) * .35 ? (sy > 0 ? BTN.DOWN : BTN.UP) : 0);
    step((Math.hypot(sx, sy) > 26 || i % 16 === 0 ? dir : 0) | (i % 5 === 0 ? attack : 0));
  }
}

const heroes = { sky: [0, BTN.R, 'throws'], sai: [2, BTN.R, 'throws'], rose: [3, BTN.R, 'throws'],
                 wren: [4, BTN.A, 'arrows'], tor: [5, BTN.A, 'axes'] };
const results = {}, only = process.argv[2];
for (const [name, [hero, attack, kind]] of Object.entries(heroes)) {
  if (only && only !== name) continue;
  for (const [level, awakened, extra, pct] of [[0, 0, 0, 0], [5, 0, 0, 45], [5, 5, 1, 45], [9, 9, 2, 65]]) {
    start(hero, level, awakened);
    // One attack in a quiet moment: how many extras fly.
    step(BTN.R | BTN.SELECT); idle(80);
    const before = probe();
    assert.equal(before.bonus, extra, `${name}: ${extra} extra projectiles at level ${level}, awakened ${awakened}`);
    assert.equal(before.damage_pct, pct, `${name}: +${pct}% projectile damage`);
    for (let i = 0; i < 70; i++) {
      step((name === 'tor' ? [0, 3, 15, 27] : [0]).includes(i) ? attack : 0);
      if (extra === 2 && i === (name === 'tor' ? 40 : 18)) saveScreenshot(emu, `${out}/${name}.png`, 2);
    }
    idle(40);
    assert.equal(probe()[kind] - before[kind], extra, `${name}: one attack sends ${extra} more`);
  }
  start(hero, 9, 9);     // afresh: a broken pot's loot pop-up would eat the chord
  step(BTN.R | BTN.SELECT); idle(80);
  fight(2600, attack);
  const p = probe();
  assert.ok(ints('knight_probe', 1)[0] > 0, 'A foe to fight appeared');
  assert.ok(p.hits > 0, `${name}: an extra projectile hurts a real foe`);
  results[name] = p;
}
fs.writeFileSync(`${out}/results${only ? '-' + only : ''}.json`, JSON.stringify(results, null, 2));
console.log(`Sure Throw: none, one and two extra projectiles for ${only || 'all five heroes'}, projectile damage, and real hits passed.`, JSON.stringify(Object.fromEntries(Object.entries(results).map(([k, v]) => [k, v.hits + 'x' + v.last_damage]))));
