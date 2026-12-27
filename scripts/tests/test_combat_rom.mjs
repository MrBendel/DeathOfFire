// Runs the actual ROM: eight-way swipe timing, dash cancellation and death poses.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {loadRom,saveScreenshot,BTN, setOutToGlade } from '../../harness/node.mjs';

const emu=loadRom();
const address=emu.symbols.addr('dof::combat_probe');
const fields=['tick','slash_frame','active','hits','hp','death_frame','face','parts','scale_x100','swing_id','body_frame'];
function probe(){const bytes=emu.readBytes(address,44);const view=new DataView(bytes.buffer,bytes.byteOffset,bytes.byteLength);return Object.fromEntries(fields.map((field,i)=>[field,view.getInt32(i*4,true)]))}
function step(buttons=0){emu.setButtons(buttons);emu.step();return probe()}
// Fresh boots also exercise displayed OAM/tile uploads. The current core's
// loaded-state framebuffer can remain stale even while RAM advances.
function boot(){emu.reset();for(let frame=0;frame<300;frame++)step(setOutToGlade(frame))}
fs.mkdirSync('build/combat-check',{recursive:true});
const results=[];
for(const [name,dx,dy] of [['e',1,0],['se',1,1],['s',0,1],['sw',-1,1],['w',-1,0],['nw',-1,-1],['n',0,-1],['ne',1,-1]]){
 boot();
 const direction=(dx>0?BTN.RIGHT:dx<0?BTN.LEFT:0)|(dy>0?BTN.DOWN:dy<0?BTN.UP:0);
 for(let i=0;i<10;i++)step(direction);
 step();
 const seen=[];let previous=probe().hits;
 for(let i=0;i<32;i++){
  const p=step(i===0?BTN.A:0);
  if(p.tick<0)continue;
  seen.push(p);
  assert.equal(p.face,(dy+1)*3+dx+1,`Locked ${name} aim`);
  assert.equal(p.active,Number(p.tick>=6&&p.tick<11),'Damage only during bright cut');
  const base=dy>0?(dx?8:24):dy<0?(dx?40:48):32;
  const flash=dy>0?(dx?23:56):dy<0?(dx?58:59):57;
  const poses=[0,0,0,1,1,2,3,4,4,4,4,5,5,5,6,6,6,7,7,7];
  assert.ok(p.body_frame===base+poses[p.tick]||p.body_frame===flash,`${name}: body art matches locked direction`);
  if(p.hits>previous)assert.equal(p.active,1,'Hits cannot occur during fading trail');
  previous=p.hits;
  // OAM/tile updates reach the displayed framebuffer after the RAM observations.
  if(p.tick===10)saveScreenshot(emu,`build/combat-check/swipe-${name}.png`,3);
 }
 // A hardware-frame sample can fall inside the first four-part tile upload.
 // The coherent observation then holds tick4 for that sample instead of
 // exposing a half-written tick5. Every damaging/recovery tick must still
 // be present, in order, and the attack must finish in the same20 samples.
 assert.equal(seen.length,20,`${name}: full attack duration`);
 assert.deepEqual(seen.slice(0,5).map(p=>p.tick),[0,1,2,3,4],`${name}: windup`);
 assert.ok([4,5].includes(seen[5].tick),`${name}: initial upload sample`);
 assert.deepEqual(seen.filter(p=>p.tick>=6).map(p=>p.tick),Array.from({length:14},(_,i)=>i+6),`${name}: full active cut and recovery`);
 assert.deepEqual(seen.filter(p=>p.slash_frame===2).map(p=>p.tick),[7,8,9],'Bright peak holds');
 assert.ok(seen.filter(p=>p.tick>=5).every(p=>p.parts===4&&p.scale_x100===80),'Starting slash uses four compact quarters at Small scale');
 results.push({direction:name,frames:seen.length,hits:seen.at(-1).hits});
}
boot();for(let i=0;i<10;i++)step(BTN.UP);step(BTN.A);
for(let i=0;i<12;i++){
 const p=step(BTN.DOWN|BTN.RIGHT);
 assert.equal(p.face,1,'Aim remains north while movement input changes');
 assert.ok((p.body_frame>=48&&p.body_frame<56)||p.body_frame===59,'Body also remains north');
}
boot();
step(BTN.A);for(let i=0;i<8;i++)step();
const cancelled=step(BTN.B);
assert.equal(cancelled.tick,-1,'Dash cancels the swing');assert.equal(cancelled.parts,0);

boot();
const deaths=new Set();let held=0,lastFrame=0;
for(let i=0;i<5000;i++){
 const p=step();
 if(p.death_frame>=16){deaths.add(p.death_frame);if(p.death_frame===21)held++}
 if(held===20){saveScreenshot(emu,'build/combat-check/death.png',3);lastFrame=i;break}
}
assert.deepEqual([...deaths],[16,17,18,19,20,21],'All six death poses play and final pose holds');
boot();
const directions=[BTN.RIGHT,BTN.RIGHT|BTN.DOWN,BTN.DOWN,BTN.LEFT|BTN.DOWN,BTN.LEFT,BTN.LEFT|BTN.UP,BTN.UP,BTN.RIGHT|BTN.UP];
let actualHits=0,priorHits=0;
for(let frame=0;frame<1200&&actualHits<2;frame++){
 const p=step(frame%24===0?BTN.A:frame%24===23?directions[Math.floor(frame/24)%8]:0);
 if(p.hits>priorHits){assert.equal(p.active,1,'Actual enemy damage occurs during the cut');actualHits=p.hits}
 priorHits=p.hits;
}
assert.ok(actualHits>=2,'The grand swipe damages real enemies');
fs.writeFileSync('build/combat-check/results.json',JSON.stringify({directions:results,dashCancellation:true,deathFrames:[...deaths],deathReachedAt:lastFrame,actualEnemyHits:actualHits},null,2));
console.log('ROM combat: eight directions, 20-tick attacks, three-tick peak, active window, dash cancel, and six-pose death passed.');
