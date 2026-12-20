// Combo buffering, airborne finisher, damage, collision and cancellation in ROM.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {loadRom,saveScreenshot,BTN} from '../../harness/node.mjs';
const emu=loadRom(),out='build/combo-check';fs.mkdirSync(out,{recursive:true});
function ints(name,n){const b=emu.readBytes(emu.symbols.addr('dof::'+name),n*4),v=new DataView(b.buffer,b.byteOffset,b.byteLength);return Array.from({length:n},(_,i)=>v.getInt32(i*4,true));}
const names=['stage','normals','finishers','tick','queued','hits','cancels','pose','lift','parts'];
function probe(){return Object.fromEntries(ints('combo_probe',10).map((v,i)=>[names[i],v]));}
function step(buttons=0){emu.setButtons(buttons);emu.step();return probe();}
function boot(){emu.reset();for(let i=0;i<300;i++)step(i===210?BTN.START:0);}
boot();let starts=[],old=0,poses=new Set(),peak=0,shot=false,spinStart,spinEnd,tileIds;
for(let i=0;i<90;i++){
 const p=step([0,5,21].includes(i)?BTN.A:0);
 if(p.normals>old){starts.push(i);old=p.normals;}
 if(p.tick>=0){
  poses.add(p.pose);peak=Math.max(peak,p.lift);assert.equal(p.parts,4);
  const memory=ints('combo_probe',18);
  assert.equal(memory[13],128,'Four cropped effect pieces use 128 tiles / 4 KiB');
  const ids=memory.slice(14,18);
  if(tileIds)assert.deepEqual(ids,tileIds,'Effect frames reuse their existing VRAM blocks');else tileIds=ids;
  spinStart??=ints('motor_probe',2);spinEnd=ints('motor_probe',2);
 }
 if(p.tick===12){saveScreenshot(emu,`${out}/cyclone.png`,3);shot=true;}
}
const travel=Math.hypot((spinEnd[0]-spinStart[0])/4096,(spinEnd[1]-spinStart[1])/4096);
assert.ok(travel<=9,`Planted finisher only travels eight units (${travel})`);
assert.equal(probe().normals,2);assert.equal(probe().finishers,1,'Third buffered press executes the cyclone');
assert.ok(starts[1]-starts[0]<=13,'Follow-up starts at recovery tick 12, with no dead cooldown');
assert.equal(poses.size,12,'All twelve approved cyclone poses play');assert.equal(peak,6,'The body and VFX jump together');assert.ok(shot);
assert.equal(probe().tick,-1);assert.equal(probe().parts,0,'Finisher VFX are released');
// A fourth press during the spin flows straight back into the normal chain.
boot();let finisherAt=-1,nextAt=-1;
for(let i=0;i<70;i++){
 const p=step([0,5,21,39].includes(i)?BTN.A:0);
 if(finisherAt<0&&p.finishers===1)finisherAt=i;
 if(nextAt<0&&p.normals===3)nextAt=i;
}
assert.ok(nextAt-finisherAt>=22&&nextAt-finisherAt<=23,'Queued attack starts as the 22-frame spin ends');
// Directional movement is released on landing, before the catch finishes.
boot();let landingPos,moved=false;
for(let i=0;i<52;i++){
 const before=probe();
 if(before.tick>=17&&landingPos===undefined)landingPos=ints('motor_probe',2);
 const p=step(([0,5,21].includes(i)?BTN.A:0)|(before.tick>=16?BTN.RIGHT:0));
 if(p.tick>=18&&p.tick<22&&landingPos){const pos=ints('motor_probe',2);if(pos[0]!==landingPos[0]||pos[1]!==landingPos[1])moved=true;}
}
assert.ok(moved,'Movement resumes during the landing/catch instead of waiting for idle');
// One held press is one attack, rather than an automatic finisher.
boot();for(let i=0;i<100;i++)step(BTN.A);assert.equal(probe().normals,1);assert.equal(probe().finishers,0);
step();step(BTN.A);assert.equal(probe().stage,1,'A late press starts a fresh chain');
// Dash cancels the airborne animation and clears any queued attack.
boot();for(let i=0;i<35;i++)step([0,5,21].includes(i)?BTN.A:0);
assert.ok(probe().tick>=6);step(BTN.B);step();assert.equal(probe().tick,-1);assert.equal(probe().parts,0);assert.equal(probe().queued,0);assert.equal(probe().cancels,1);
// Fight actual enemies. Hitstop still accepts an A press for the next link.
boot();let hitBuffer=false,afterBuffer=false,lastHits=0,seen=new Set();
for(let i=0;i<1800&&probe().hits<2;i++){
 const e=ints('enemy_probe',15),m=ints('motor_probe',2);
 const dx=(e[12]-m[0])/4096,dy=(e[13]-m[1])/4096,sx=dx-dy,sy=(dx+dy)/2;
 let direction=(Math.abs(sx)>Math.abs(sy)*.4?(sx>0?BTN.RIGHT:BTN.LEFT):0)|(Math.abs(sy)>Math.abs(sx)*.4?(sy>0?BTN.DOWN:BTN.UP):0);
 const hits=ints('combat_probe',4)[3];
 const press=hits>lastHits||i%8===0;
 if(hits>lastHits)hitBuffer=true;
 const p=step((e[14]>=0&&Math.hypot(sx,sy)>25?direction:0)|(press?BTN.A:0));
 if(hitBuffer&&p.finishers>0)afterBuffer=true;
 if(p.tick>=3&&p.tick<17){seen.add(p.tick);if(p.hits>0)saveScreenshot(emu,`${out}/hit.png`,3);}
 lastHits=hits;
}
assert.ok(probe().hits>0,'The finisher damages real enemies');
assert.ok(hitBuffer&&afterBuffer,'Presses made during hitstop still produce finishers');
fs.writeFileSync(`${out}/results.json`,JSON.stringify({starts,poses:[...poses],peak,travel,tileIds,hits:probe().hits,hitBuffer,afterBuffer},null,2));
console.log('ROM combo: buffered 12-tick links, third-press airborne cyclone, 12 poses, jump, real hits, held-input guard, timeout and dash cancel passed.');
