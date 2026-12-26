import assert from 'node:assert/strict';
import fs from 'node:fs';
import {loadRom,BTN,saveScreenshot} from '../../harness/node.mjs';
import {readInts,selectCampHero} from './camp_hero_helpers.mjs';
const emu=loadRom(),out='build/rose-rom-check';fs.mkdirSync(out,{recursive:true});
const ints=(n,c)=>readInts(emu,n,c);
const step=b=>{emu.setButtons(b||0);emu.step();return ints('sai_art::probe',8);};
const idle=n=>{for(let i=0;i<n;i++)step();};
emu.reset();idle(240);selectCampHero(emu,3);
step(BTN.START);for(let i=0;i<110;i++)step(i<60?BTN.L:0);
assert.equal(ints('sai_art::probe',1)[0],3);
assert.ok(ints('combat_probe',5)[4]>0);
step(BTN.R|BTN.SELECT);idle(80);
// The broad sword can break a nearby urn, opening a loot popup and pausing
// this animation-only check. Use the clear forest boss floor instead.
for(let room=0;room<6;room++){step(BTN.SELECT);idle(30);}
for(let i=0;i<8;i++)step(BTN.RIGHT);idle(4);
const initial=ints('combo_probe',3);let parts=0,lift=0,frames=new Set(),states=new Set();
for(let i=0;i<85;i++){
  const p=step([0,3,15,27].includes(i)?BTN.A:0);
  frames.add(p[1]);states.add(p[2]);parts=Math.max(parts,p[3]);lift=Math.max(lift,p[4]);
  assert.ok(p[5]>0);
  if(p[2]===3)saveScreenshot(emu,`${out}/spin.png`,3);
  if(p[1]>=72)saveScreenshot(emu,`${out}/cleave.png`,3);
}
const combo=ints('combo_probe',3);
assert.equal(combo[1]-initial[1],3,'Forehand, return cut and heavy cleave');
assert.equal(combo[2]-initial[2],1,'Fourth buffered press spins');
assert.ok([...frames].some(f=>f>=32&&f<40));
assert.ok([...frames].some(f=>f>=56&&f<64));
assert.ok([...frames].some(f=>f>=72&&f<80));
assert.ok(frames.has(52),'Drawn back-facing spin pose');
assert.equal(lift,0,'Rose keeps her approved grounded spin');
assert.equal(parts,2,'Blue spin uses two streamed half-sprites');
const old=ints('throw_probe',5);let throwing=false;
for(let i=0;i<140;i++){const p=step(i===0?BTN.R:0);throwing||=p[2]===4;if(p[2]===4)saveScreenshot(emu,`${out}/throw.png`,3);}
assert.ok(throwing);assert.equal(ints('throw_probe',5)[3],old[3]+1);assert.equal(ints('throw_probe',5)[4],old[4]+1);
for(const [button,lo,hi] of [[BTN.UP,8,13],[BTN.DOWN,16,21],[BTN.RIGHT,2,7]]){
  let seen=false;for(let i=0;i<14;i++){const p=step(button);if(p[2]===1&&p[1]>=lo&&p[1]<=hi)seen=true;}
  assert.ok(seen,'Dedicated directional run poses');idle(5);
}
idle(25);step(BTN.A);idle(3);step(BTN.B);idle(12);
assert.equal(ints('combo_probe',4)[3],-1);
fs.writeFileSync(`${out}/results.json`,JSON.stringify({frames:[...frames],parts,lift,states:[...states],combo:ints('combo_probe',10)},null,2));
console.log('Rose ROM: campfire selection, three distinct sword cuts, grounded blue spin, rear view, chained knife return, directional running and dash cancellation passed.');
