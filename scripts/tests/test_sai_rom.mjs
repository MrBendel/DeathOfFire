// Select the sai duelist through camp UI, then exercise his real ROM combat.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import { loadRom, BTN, saveScreenshot } from '../../harness/node.mjs';
import { selectCampHero } from './camp_hero_helpers.mjs';

const emu = loadRom(), out = 'build/sai-rom-check';
fs.mkdirSync(out, { recursive: true });
function ints(name, n) {
  const b = emu.readBytes(emu.symbols.addr('dof::' + name), n * 4);
  const v = new DataView(b.buffer, b.byteOffset, b.byteLength);
  return Array.from({length:n}, (_, i) => v.getInt32(i * 4, true));
}
function step(buttons = 0) { emu.setButtons(buttons); emu.step(); return ints('sai_art::probe', 8); }
function idle(n) { for (let i=0; i<n; i++) step(); }
function press(b, wait=12) { step(b); step(); idle(wait); }
function heroSave() { const s = emu.sram().slice(); return new DataView(s.buffer,s.byteOffset).getInt32(44,true); }

emu.reset(); idle(240);
selectCampHero(emu,2);
assert.equal(heroSave(),2,'The new duelist is available without rescues');
saveScreenshot(emu,`${out}/selected.png`,3);
selectCampHero(emu,0); assert.equal(heroSave(),0,'Sky remains selectable');
selectCampHero(emu,2); assert.equal(heroSave(),2);
assert.equal(ints('sai_art::probe',1)[0],2);
const saved = emu.sram().slice();
emu.reset(); emu.setSram(saved); idle(240);
assert.equal(ints('sai_art::probe',1)[0],2,'Saved hero survives a fresh boot');
saveScreenshot(emu,`${out}/camp.png`,3);
press(BTN.START,2);
for(let i=0;i<100;i++) step(i<60?BTN.L:0);
assert.ok(ints('combat_probe',5)[4]>0,'Set out with the selected hero');
assert.equal(ints('sai_art::probe',1)[0],2);
saveScreenshot(emu,`${out}/ready.png`,3);
const first = ints('combo_probe',3);
let states = new Set(), spinPos, endPos, maxLift=0, maxParts=0, minTiles=1024, frames=new Set();
for(let i=0;i<55;i++) {
  const p=step([0,3,10].includes(i)?BTN.A:0);
  states.add(p[2]); frames.add(p[1]); maxLift=Math.max(maxLift,p[4]); maxParts=Math.max(maxParts,p[3]); minTiles=Math.min(minTiles,p[5]);
  const c=ints('combo_probe',10);
  if(c[3]>=0) { spinPos??=ints('motor_probe',2); endPos=ints('motor_probe',2); }
  if(p[2]===3&&p[4]===4) saveScreenshot(emu,`${out}/spin.png`,3);
}
const combo=ints('combo_probe',10);
assert.equal(combo[1]-first[1],2,'Two presses are normal strikes');
assert.equal(combo[2]-first[2],1,'Third buffered press performs the spin');
assert.ok(states.has(2)&&states.has(3));
assert.equal(maxLift,4,'Approved small hop');
assert.equal(maxParts,4,'Two arcs use four streamed half-sprites');
assert.ok(minTiles>0,'Sprite VRAM retains headroom');
assert.ok(frames.has(52),'Back-facing spin pose is displayed');
assert.ok(Math.hypot((endPos[0]-spinPos[0])/4096,(endPos[1]-spinPos[1])/4096)<=9,'Forward burst stays small');
idle(20);
press(BTN.A,1); idle(2); step(BTN.B); idle(10);
assert.equal(ints('combo_probe',4)[3],-1,'Dash cancels the finisher');
idle(30);
const throws=ints('throw_probe',5);
let thrown=false;
for(let i=0;i<135;i++) { const p=step(i===0?BTN.R:0); if(p[2]===4) thrown=true; }
assert.ok(thrown,'Uses dedicated sai throw body poses');
assert.equal(ints('throw_probe',5)[3],throws[3]+1);
assert.equal(ints('throw_probe',5)[4],throws[4]+1);
saveScreenshot(emu,`${out}/returned.png`,3);
// Repeated finishers in a real decorated room; optional VFX must never exhaust VRAM.
step(BTN.R|BTN.SELECT); idle(80); // training shortcut: clear foes for allocation stress
const beforeStress=ints('combo_probe',3)[2];
for(let i=0;i<600;i++) {
  const phase=i%60;      // the chain, its spin and the blade's rest
  const p=step([0,3,10].includes(phase)?BTN.A:0);
  assert.ok(p[5]>0); minTiles=Math.min(minTiles,p[5]);
}
assert.ok(ints('combo_probe',3)[2]-beforeStress>=8,`Repeated finishers remain responsive: ${ints('combo_probe',3)}, hp ${ints('combat_probe',5)[4]}`);
fs.writeFileSync(`${out}/results.json`,JSON.stringify({maxLift,maxParts,minTiles,frames:[...frames],combo:ints('combo_probe',10)},null,2));
console.log('Sai ROM: saved camp selection, two-hit chain, third-press hop-spin, back view, bounded lunge, dash cancel, returning sai and repeated streamed effects passed.');
