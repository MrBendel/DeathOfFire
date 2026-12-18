// Spreading fire through controls only (docs/DESIGN.md, "The world burns").
// In the forest clearing the fire knife lights the grass, the fire spreads,
// burns out and sets enemies alight, with a bounded number of flame sprites.
// Sandstone has nothing to burn.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import { loadRom, saveScreenshot, BTN } from '../../harness/node.mjs';

const emu = loadRom();
const out = 'build/fire';
fs.mkdirSync(out, { recursive: true });

function ints(name, n) {
  const b = emu.readBytes(emu.symbols.addr('dof::' + name), n * 4);
  const v = new DataView(b.buffer, b.byteOffset, b.byteLength);
  return Array.from({ length: n }, (_, i) => v.getInt32(i * 4, true));
}
const FIELDS = ['fuel', 'burning', 'peak_burning', 'ignited', 'burnt', 'enemy_burns', 'sprites',
  'by_knife', 'by_dash', 'by_death', 'by_spread', 'by_walker', 'by_prop', 'refused', 'shape', 'missed_frames'];
const fire = () => Object.fromEntries(ints('fire_probe', FIELDS.length).map((v, i) => [FIELDS[i], v]));
const hp = () => ints('combat_probe', 5)[4];
function step(buttons = 0) { emu.setButtons(buttons); emu.step(); }
function run(n, buttons = 0) { for (let i = 0; i < n; i++) step(buttons); }
function tap(buttons) { step(buttons); run(3); }

for (let i = 0; i < 300; i++) step(i === 210 ? BTN.START : 0);
let f = fire();
assert.equal(f.shape, 0, 'run starts in the forest clearing');
assert.ok(f.fuel > 400, `the clearing has grass to burn (${f.fuel} cells)`);
assert.equal(f.ignited, 0, 'nothing burns before the fight');

// Throw the fire knife: it lights grass where it turns back or hits.
tap(BTN.R);
run(60);
f = fire();
assert.ok(f.by_knife > 0, 'the knife lights the grass');

// Keep throwing at whatever comes, and watch the fire take hold.
let maxSprites = 0, shot = false;
// The hero stands still, so stop before she burns out and clear the room.
for (let i = 0; i < 900; i++) {
  if (hp() <= 2) { tap(BTN.R | BTN.SELECT); break; }
  step(i % 40 === 0 ? BTN.R : 0);
  f = fire();
  maxSprites = Math.max(maxSprites, f.sprites);
  if (!shot && f.burning >= 20) { saveScreenshot(emu, `${out}/clearing-burning.png`, 2); shot = true; }
}
run(200);
f = fire();
assert.ok(f.by_spread > 10, `fire spreads cell to cell (${f.by_spread})`);
assert.ok(f.peak_burning >= 15, `a real blaze (${f.peak_burning} cells at once)`);
assert.ok(f.burnt > 0, 'cells burn out');
assert.ok(f.enemy_burns > 0, 'enemies in the fire catch Burn');
assert.ok(maxSprites > 0 && maxSprites <= 20, `flames are drawn, at most 20 (${maxSprites})`);
assert.ok(f.ignited <= f.fuel, 'only fuel burns');
assert.ok(f.missed_frames <= 2, `the fire costs no frames (${f.missed_frames} late)`);
const clearing = f;

// Sandstone: SELECT cycles clearing, river, ravine, shrine, boss, sandstone.
for (let k = 0; k < 5; k++) { tap(BTN.SELECT); run(40); }
f = fire();
assert.equal(f.shape, 1, 'reached sandstone');
assert.equal(f.fuel, 0, 'sandstone has nothing to burn');
tap(BTN.R);
run(80);
assert.equal(fire().ignited, 0, 'the knife lights nothing on stone');

fs.writeFileSync(`${out}/results.json`, JSON.stringify({ clearing, sandstone: fire(), maxSprites }, null, 2));
console.log(`ROM fire: clearing ${clearing.fuel} fuel cells, ${clearing.ignited} caught ` +
  `(knife ${clearing.by_knife}, spread ${clearing.by_spread}, walkers ${clearing.by_walker}, deaths ${clearing.by_death}), ` +
  `peak ${clearing.peak_burning} burning, ${clearing.burnt} burnt out, ${clearing.enemy_burns} enemy burns, ` +
  `at most ${maxSprites} flame sprites; sandstone burns nothing.`);
