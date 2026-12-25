import assert from 'node:assert/strict';
import fs from 'node:fs';
import { loadRom, BTN, saveScreenshot } from '../../harness/node.mjs';
import { readInts,selectCampHero } from './camp_hero_helpers.mjs';
const emu=loadRom(),out='build/camp-heroes-rom';fs.mkdirSync(out,{recursive:true});
const step=b=>{emu.setButtons(b||0);emu.step();};
const idle=n=>{for(let i=0;i<n;i++)step();};
const tap=b=>{step(b);idle(15);};
const roster=()=>readInts(emu,'camp_roster_probe',17);
const saveHero=()=>{const s=emu.sram().slice();return new DataView(s.buffer,s.byteOffset).getInt32(44,true);};
emu.reset();idle(240);
assert.equal(roster()[0],0);
assert.equal(roster()[2],(1<<2)|(1<<3),'Sai and Rose rest around the fire from the start');
const frames=[new Set(),new Set(),new Set(),new Set()];
for(let i=0;i<160;i++) {step();const p=roster();for(let j=0;j<4;j++)if(p[5+j]>=0)frames[j].add(p[5+j]);}
assert.equal(frames[2].size,4,'Whittling animates');assert.equal(frames[3].size,4,'Book reading animates');
saveScreenshot(emu,`${out}/start.png`,3);
for(const hero of [2,3,0,3,2,0]) {
  const previous=roster()[0];selectCampHero(emu,hero);
  const p=roster();
  assert.equal(p[3],2);
  assert.ok(p[2]&(1<<previous),'Previous controlled warrior returns to their seat');
  assert.equal(p[2]&(1<<hero),0,'Controlled warrior leaves their seat');
  assert.equal(saveHero(),hero,'Selection saved without changing the save layout');
  assert.equal(readInts(emu,'sai_art::probe',1)[0],hero);
  saveScreenshot(emu,`${out}/hero-${hero}.png`,3);
}
const active=saveHero();tap(BTN.SELECT);tap(BTN.R);tap(BTN.L);
assert.equal(saveHero(),active,'Menus no longer cycle heroes');tap(BTN.B);
selectCampHero(emu,3);const saved=emu.sram().slice();
emu.reset();emu.setSram(saved);idle(240);
assert.equal(roster()[0],3,'Rose persists through boot');
assert.equal(roster()[2],(1<<0)|(1<<2));
let sky=new Set();for(let i=0;i<130;i++){step();sky.add(roster()[5]);}
assert.equal(sky.size,4,'Sky warms her hands while inactive');
// Camp progression keeps the 3 unique playable warriors (Sky, Sai, Rose) without a palette-swap 4th.
tap(BTN.R);tap(BTN.R);tap(BTN.R);
assert.equal(roster()[2]&(1<<1),0,'No palette-swap Kael at campfire');
assert.equal(roster()[3],2,'Two inactive warriors seated around fire');
fs.writeFileSync(`${out}/results.json`,JSON.stringify({switches:roster()[4],active:roster()[0],mask:roster()[2],activityFrames:frames.map(s=>[...s])},null,2));
console.log('Camp warriors: fixed seats, hand-warming/whittling/reading idle loops, approach+A swaps, old hero returns to seat, SRAM persistence, and 3-hero roster passed.');
