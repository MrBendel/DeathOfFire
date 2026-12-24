// The camp menu, the Hearth and the pause menu, through the buttons only:
// where each leads, what is dimmed, the playtest list, that a press which
// closes a menu does nothing else, and that the pause menu draws completely
// over every arena with enemies about.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import { loadRom, saveScreenshot, BTN } from '../../harness/node.mjs';

const emu = loadRom();
const out = 'build/menus';
fs.mkdirSync(out, { recursive: true });

function ints(name, n) {
  const b = emu.readBytes(emu.symbols.addr('dof::' + name), n * 4);
  const v = new DataView(b.buffer, b.byteOffset, b.byteLength);
  return Array.from({ length: n }, (_, i) => v.getInt32(i * 4, true));
}
const names = ['screen', 'item', 'inside', 'index', 'works', 'windows', 'help_width', 'text_width',
  'dropped', 'free_tiles', 'free_sprites'];
const menu = () => Object.fromEntries(ints('menu_probe', names.length).map((v, i) => [names[i], v]));
const step = (b = 0) => { emu.setButtons(b); emu.step(); };
const idle = (n) => { for (let i = 0; i < n; i++) step(); };
const press = (b, wait = 12) => { step(b); step(b); idle(wait); };
const shot = (name) => saveScreenshot(emu, `${out}/${name}.png`, 2);
const [CAMP, PAUSE, HEARTH] = [1, 2, 3];

// ---- 1. Camp, nothing owned yet: Cards is dimmed and leads nowhere.
emu.reset(); idle(240);
shot('camp');
press(BTN.SELECT);
assert.deepEqual([menu().screen, menu().item, menu().works], [CAMP, 0, 1], 'SELECT opens the camp menu');
press(BTN.UP); assert.equal(menu().item, 0, 'Up stops at the top');
press(BTN.DOWN);
assert.deepEqual([menu().item, menu().works], [1, 0], 'No cards yet');
shot('camp-no-cards');
press(BTN.A, 40); assert.equal(menu().screen, CAMP, 'A on a dimmed row stays');
const before = ints('motor_probe', 2);
press(BTN.B, 30);
assert.equal(menu().screen, 0, 'B closes it');
assert.deepEqual(ints('motor_probe', 2), before, 'and is not also a dash');

// ---- 2. A save with cards, Embers and a history.
const sram = emu.sram().slice(), view = new DataView(sram.buffer, sram.byteOffset);
[...'DOFSAV1\0'].forEach((c, i) => { sram[i] = c.charCodeAt(0); });
[2, 30, 27, 2, 11, 0, 0, 0].forEach((v, i) => view.setInt32(8 + i * 4, v, true));
for (let k = 0; k < 10; k++) { sram[512 + 8 + k * 5 + 3] = 2; sram[4096 + 8 + k * 5 + 3] = 12; }
view.setInt32(512 + 1292, 20, true);
sram[512 + 1290] = 6;                      // six hand slots
function camp() { emu.reset(); emu.setSram(sram); idle(240); }
camp();
press(BTN.SELECT); shot('camp-menu');
let m = menu(), widest = m.help_width, tiles = m.free_tiles, sprites = m.free_sprites;
for (let i = 1; i < 5; i++) { press(BTN.DOWN); m = menu(); assert.deepEqual([m.item, m.works], [i, 1]); }
press(BTN.DOWN); assert.equal(menu().item, 4, 'Down stops at the bottom');
assert.equal(m.dropped, 0);
widest = Math.max(widest, m.help_width);
tiles = Math.min(tiles, m.free_tiles); sprites = Math.min(sprites, m.free_sprites);

// Each row goes where it says.
function choose(row) { camp(); press(BTN.SELECT); for (let i = 0; i < row; i++) press(BTN.DOWN); press(BTN.A, 60); }
choose(0); assert.equal(ints('hand_probe', 2)[1], 10, 'Set out: the hand screen');
choose(1); assert.deepEqual(ints('workshop_probe', 3), [0, 0, 3], 'Cards: the workshop');
press(BTN.B, 60); press(BTN.SELECT); assert.equal(menu().screen, CAMP, 'B there comes back to camp');
choose(3); assert.equal(ints('bestiary_probe', 1)[0], 1, 'Bestiary');
choose(4); shot('training');

// ---- 3. The Hearth: 30 Embers buy Ember Heart (10), then its next level
// costs 20, then nothing is left.
choose(2);
m = menu();
assert.deepEqual([m.screen, m.item, m.works], [HEARTH, 0, 1]); shot('hearth');
const save = () => { const v = new DataView(emu.sram().slice().buffer); return Array.from({ length: 8 }, (_, i) => v.getInt32(8 + i * 4, true)); };
press(BTN.A); assert.deepEqual([save()[1], save()[5]], [20, 1], 'Bought and saved');
press(BTN.A); assert.deepEqual([save()[1], save()[5]], [0, 2]);
assert.equal(menu().works, 0, 'Nothing left: dimmed'); shot('hearth-poor');
press(BTN.A); assert.deepEqual([save()[1], save()[5]], [0, 2], 'A changes nothing');
press(BTN.DOWN); press(BTN.DOWN); press(BTN.DOWN); assert.equal(menu().item, 2);
widest = Math.max(widest, menu().help_width);
press(BTN.B, 60); assert.equal(menu().screen, 0, 'Back at camp');

// ---- 4. Pause. Six cards in the hand, no boons, nothing found.
camp(); press(BTN.START, 40); press(BTN.START, 60);
assert.equal(ints('card_probe', 5)[4], 6, 'A hand of six');
idle(60);
press(BTN.START);
m = menu();
assert.deepEqual([m.screen, m.item, m.inside, m.windows], [PAUSE, 0, 0, 1]); shot('pause-hand');
press(BTN.RIGHT); assert.equal(menu().inside, 1, 'Right steps in');
for (let i = 1; i < 6; i++) { press(BTN.RIGHT); assert.equal(menu().index, i); widest = Math.max(widest, menu().help_width); }
press(BTN.RIGHT); assert.equal(menu().index, 5); shot('pause-card');
press(BTN.B); assert.deepEqual([menu().screen, menu().inside], [PAUSE, 0], 'B steps out first');
press(BTN.DOWN); assert.deepEqual([menu().item, menu().works], [1, 0]); shot('pause-no-boons');
press(BTN.A); assert.equal(menu().inside, 0, 'Nothing to step into');
const still = ints('motor_probe', 2);
press(BTN.B, 4); assert.equal(menu().screen, 0, 'B carries on with the run');
assert.deepEqual(ints('motor_probe', 2), still, 'without a dash');

// ---- 5. Its Debug list does what the chords do.
function debug(row) {
  press(BTN.START); for (let i = 0; i < 3; i++) press(BTN.DOWN);
  press(BTN.A); for (let i = 0; i < row; i++) press(BTN.DOWN);
  assert.deepEqual([menu().item, menu().inside, menu().index], [3, 1, row]);
}
debug(0); shot('pause-debug'); press(BTN.A, 60);
assert.equal(menu().screen, 0);
assert.equal(ints('pressure_probe', 5)[4], 0, 'Clear the room: no enemies left');
shot('resumed');
debug(3); press(BTN.A, 200);
assert.equal(ints('card_probe', 1)[0], 1, 'Drop a card: picked up');
for (let i = 0; i < 6; i++) { debug(2); press(BTN.A, 40); press(BTN.A, 120); }
press(BTN.START); press(BTN.DOWN); shot('pause-boons'); press(BTN.A);
assert.equal(menu().inside, 1, 'The boons taken are listed');
for (let i = 0; i < 18; i++) { press(BTN.DOWN); widest = Math.max(widest, menu().help_width); }
shot('pause-boon-last');
press(BTN.B); press(BTN.DOWN); press(BTN.A); assert.deepEqual([menu().item, menu().inside], [2, 1]); shot('pause-found');
let textWidth = menu().text_width;
press(BTN.START); assert.equal(menu().screen, 0, 'START closes it from anywhere');

// ---- 6. Every arena and every generated template, with its enemies: windows and all.
const tight = [];
for (let room = 0; room < 60; room++) {
  const shape = ints('room_probe', 1)[0];
  debug(1); press(BTN.A, 60);       // a generated room takes a moment to lay out
  assert.notEqual(ints('room_probe', 1)[0], shape, 'Next arena');
  step(BTN.R | BTN.L | BTN.DOWN); idle(40);      // a few more foes (not in boss rooms)
  press(BTN.START);
  for (const row of [0, 1, 2, 3]) {
    if (row) press(BTN.DOWN);
    m = menu();
    assert.equal(m.screen, PAUSE); assert.equal(m.windows, 1, `Windows fit in arena ${room}`);
    tight.push([m.free_tiles, m.free_sprites, m.dropped, room, row]);
    textWidth = Math.max(textWidth, m.text_width); widest = Math.max(widest, m.help_width);
    if (m.dropped) shot(`dropped-${room}-${row}`);
  }
  if (room === 9) shot('pause-boss');
  press(BTN.START);
}
const lost = tight.filter(t => t[2]);
assert.deepEqual(lost, [], 'Nothing was left out for lack of memory');
const [, , , tightRoom, tightRow] = tight.reduce((a, b) => b[1] < a[1] ? b : a);
const least = Math.min(...tight.map(t => t[0])), leastSprites = Math.min(...tight.map(t => t[1]));
assert.ok(widest <= 166, `Help lines clear the B key (${widest})`);
assert.ok(textWidth <= 146, `Panel lines fit (${textWidth})`);
console.log(`ROM menus: camp menu (${tiles} tiles, ${sprites} sprites left), Hearth, pause menu with its panels and ` +
  `Debug list, all arenas (at least ${least} tiles, ${leastSprites} sprites left, in arena ${tightRoom} row ${tightRow}); widest help ${widest}, panel ${textWidth}.`);
