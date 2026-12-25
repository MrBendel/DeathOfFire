// Combo buffering, airborne finisher, damage, collision and cancellation in ROM.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {loadRom,saveScreenshot,BTN, setOutToGlade } from '../../harness/node.mjs';
const emu=loadRom(),out='build/combo-check';fs.mkdirSync(out,{recursive:true});
function ints(name,n){const b=emu.readBytes(emu.symbols.addr('dof::'+name),n*4),v=new DataView(b.buffer,b.byteOffset,b.byteLength);return Array.from({length:n},(_,i)=>v.getInt32(i*4,true));}
const names=['stage','normals','finishers','tick','queued','hits','cancels','pose','lift','parts'];
function probe(){return Object.fromEntries(ints('combo_probe',10).map((v,i)=>[names[i],v]));}
function step(buttons=0){emu.setButtons(buttons);emu.step();return probe();}
function boot(){emu.reset();for(let i=0;i<300;i++)step(setOutToGlade(i));}
boot();let starts=[],old=0,poses=new Set(),peak=0,shot=false,spinStart,spinEnd,tileIds,swings=[];
for(let i=0;i<90;i++){
 const p=step([0,5,17,29].includes(i)?BTN.A:0);
 const sw=ints('combo_probe',19)[18];if(sw&&swings[swings.length-1]!==sw)swings.push(sw);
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
assert.equal(probe().normals,3);assert.equal(probe().finishers,1,'Fourth buffered press executes the cyclone');
assert.deepEqual(swings,[1,2,3],'Swing, backhand, heavy cut');
assert.ok(starts[1]-starts[0]<=13&&starts[2]-starts[1]<=13,'Follow-ups start at recovery tick 12, with no dead cooldown');
assert.equal(poses.size,12,'All twelve approved cyclone poses play');assert.equal(peak,6,'The body and VFX jump together');assert.ok(shot);
assert.equal(probe().tick,-1);assert.equal(probe().parts,0,'Finisher VFX are released');
// After the finisher the blade rests for under half a second. Early presses do
// nothing; one in the last few frames is kept and starts the next chain on time.
const rest=()=>ints('combo_probe',23)[22];
boot();let finisherAt=-1,nextAt=-1,restShot=false;
for(let i=0;i<120;i++){
 const late=finisherAt>=0&&rest()>0&&rest()<=4;
 const p=step([0,5,17,29,45,58].includes(i)||late&&nextAt<0?BTN.A:0);
 if(!restShot&&p.tick<0&&finisherAt>=0&&rest()===20){saveScreenshot(emu,`${out}/rest.png`,3);restShot=true;}
 if(finisherAt>=0&&rest()>8)assert.equal(p.queued,0,'Presses early in the rest are ignored');
 if(finisherAt<0&&p.finishers===1)finisherAt=i;
 if(nextAt<0&&p.normals===4)nextAt=i;
}
assert.ok(nextAt-finisherAt>=47&&nextAt-finisherAt<=49,`The next chain starts after the 22-frame spin and 26 of rest (${nextAt-finisherAt})`);
assert.ok(restShot);
// Dashing out of the spin doesn't skip the rest, and moving still works in it.
boot();for(let i=0;i<40;i++)step([0,5,17,29].includes(i)?BTN.A:0);
{assert.ok(probe().tick>=0);step(BTN.B);const n=probe().normals;let wait=0;
 for(;wait<80&&probe().normals===n;wait++)step(wait%2?BTN.A:0);
 assert.ok(wait>=26&&wait<=46,`A dashed-out finisher still rests (${wait})`);}
// Directional movement is released on landing, before the catch finishes.
boot();let landingPos,moved=false;
for(let i=0;i<66;i++){
 const before=probe();
 if(before.tick>=17&&landingPos===undefined)landingPos=ints('motor_probe',2);
 const p=step(([0,5,17,29].includes(i)?BTN.A:0)|(before.tick>=16?BTN.RIGHT:0));
 if(p.tick>=18&&p.tick<22&&landingPos){const pos=ints('motor_probe',2);if(pos[0]!==landingPos[0]||pos[1]!==landingPos[1])moved=true;}
}
assert.ok(moved,'Movement resumes during the landing/catch instead of waiting for idle');
// One held press is one attack, rather than an automatic finisher.
boot();for(let i=0;i<100;i++)step(BTN.A);assert.equal(probe().normals,1);assert.equal(probe().finishers,0);
step();step(BTN.A);assert.equal(probe().stage,1,'A late press starts a fresh chain');
// The chain resets a quarter second after a swing ends: a press 40 frames
// after the first swing is swing one again, one at 30 continues the chain.
boot();for(let i=0;i<41;i++)step(i===0||i===40?BTN.A:0);assert.equal(probe().stage,1,'A press after the grace period starts over');
boot();for(let i=0;i<31;i++)step(i===0||i===30?BTN.A:0);assert.equal(probe().stage,2,'A press inside the grace period continues');
// A A Dash: the dash becomes a lunge; one swing then dash is a plain dash.
boot();for(let i=0;i<17;i++)step(i===0||i===5?BTN.A:0);
{let x=ints('combo_probe',22);assert.equal(x[0],2);step(BTN.B);step();x=ints('combo_probe',22);
 assert.equal(x[19],1,'Attack, attack, dash lunges');assert.equal(x[21],1,'The lunge is under way');assert.equal(x[18],4);
 for(let i=0;i<30;i++)step();x=ints('combo_probe',22);assert.equal(x[21],0,'The lunge ends with the dash');assert.equal(x[0],0,'and the chain starts over');assert.ok(rest()>0,'The lunge is a finisher too: the blade rests');}
boot();for(let i=0;i<10;i++)step(i===0?BTN.A:0);step(BTN.B);assert.equal(ints('combo_probe',22)[19],0,'One swing then dash is a plain dash');
// Dash cancels the airborne animation and clears any queued attack.
boot();for(let i=0;i<47;i++)step([0,5,17,29].includes(i)?BTN.A:0);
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
// Lunge through a real enemy: two swings toward it, then dash at it.
boot();let lungeHit=false;
for(let tries=0;tries<40&&!lungeHit;tries++){
 let e=ints('enemy_probe',15),m=ints('motor_probe',2);
 for(let i=0;i<400;i++){
  e=ints('enemy_probe',15);m=ints('motor_probe',2);
  const dx=(e[12]-m[0])/4096,dy=(e[13]-m[1])/4096;if(e[14]>=0&&Math.hypot(dx-dy,(dx+dy)/2)<46)break;
  const sx=dx-dy,sy=(dx+dy)/2;step((Math.abs(sx)>Math.abs(sy)*.4?(sx>0?BTN.RIGHT:BTN.LEFT):0)|(Math.abs(sy)>Math.abs(sx)*.4?(sy>0?BTN.DOWN:BTN.UP):0));
 }
 const dx=(e[12]-m[0])/4096,dy=(e[13]-m[1])/4096,sx=dx-dy,sy=(dx+dy)/2;
 const dirn=(Math.abs(sx)>Math.abs(sy)*.4?(sx>0?BTN.RIGHT:BTN.LEFT):0)|(Math.abs(sy)>Math.abs(sx)*.4?(sy>0?BTN.DOWN:BTN.UP):0);
 for(let i=0;i<16;i++)step(dirn|(i===0||i===5?BTN.A:0));
 step(dirn|BTN.B);for(let i=0;i<10;i++){step(dirn);if(i===3)saveScreenshot(emu,`${out}/lunge.png`,3);}
 lungeHit=ints('combo_probe',22)[20]>0;for(let i=0;i<30;i++)step();
}
assert.ok(lungeHit,'The lunge cuts a real enemy');
assert.ok(hitBuffer&&afterBuffer,'Presses made during hitstop still produce finishers');
fs.writeFileSync(`${out}/results.json`,JSON.stringify({starts,poses:[...poses],peak,travel,tileIds,hits:probe().hits,hitBuffer,afterBuffer},null,2));
console.log('ROM combo: buffered 12-tick links, swing/backhand/heavy then fourth-press airborne cyclone, quarter-second reset, A A Dash lunge, 12 poses, jump, real hits, held-input guard, timeout and dash cancel passed.');
