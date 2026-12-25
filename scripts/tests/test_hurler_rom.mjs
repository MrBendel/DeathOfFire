// Test the stone relative through button input; never modify game RAM.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {loadRom,saveScreenshot,BTN, setOutToGlade } from '../../harness/node.mjs';
const emu=loadRom(),enemy=emu.symbols.addr('dof::enemy_probe'),motor=emu.symbols.addr('dof::motor_probe');
const names=['move','attack','death','spawned','back_move','back_attack','thrown','landed','damage_age','attack_tick','target_x','target_y','stone_age','lift','stone_x','stone_y','active'];
function ints(addr,n){const b=emu.readBytes(addr,n*4),v=new DataView(b.buffer,b.byteOffset,b.byteLength);return Array.from({length:n},(_,i)=>v.getInt32(i*4,true))}
function probe(){return Object.fromEntries(ints(enemy+45*4,names.length).map((v,i)=>[names[i],v]))}
function step(buttons=0){emu.setButtons(buttons);emu.step();return probe()}
function boot(){emu.reset();for(let i=0;i<300;i++)step(setOutToGlade(i));step(BTN.R|BTN.L|BTN.B);step();}
const out='build/enemy-art/hurler-rom-check';fs.mkdirSync(out,{recursive:true});
boot();let p,peak=0,sawRelease=false,prior=-1,locked;
for(let i=0;i<1800;i++){
 p=step();peak=Math.max(peak,p.lift);
 if(p.attack_tick>=0){
  const target=[p.target_x,p.target_y];
  if(prior<0||p.attack_tick<prior)locked=target;else assert.deepEqual(target,locked,'Wind-up target remains fixed');
 }
 prior=p.attack_tick;
 if(p.attack_tick===32&&p.thrown===1){assert.equal(p.stone_age,1);sawRelease=true;}
 if(p.stone_age>0&&p.stone_age<40){
  assert.ok(p.lift>0,'Boulder stays above floor before landing');
  assert.deepEqual([p.stone_x,p.stone_y],locked,'Flight does not home toward a moving target');
 }
 if(p.stone_age===18){for(let n=0;n<3;n++)step();saveScreenshot(emu,`${out}/lob.png`,3);}
 if(p.move===255&&p.attack===255&&p.damage_age>=0)break;
}
assert.equal(p.move,255);assert.equal(p.attack,255);assert.ok(sawRelease);
assert.ok(peak>=40,'Lob reaches a high visible arc');
assert.equal(p.damage_age,40,'Only the landing deals damage');assert.ok(p.landed>0);
const passive=p;
// Sidestep during wind-up: the old ground point must stay fixed and miss.
boot();let target;for(let i=0;i<1800;i++){p=probe();if(p.attack_tick===8){target=[p.target_x,p.target_y];break;}step();}
assert.ok(target);
for(let i=0;i<22;i++){p=step(BTN.RIGHT);assert.deepEqual([p.target_x,p.target_y],target);}
for(let i=0;i<200&&p.landed===0;i++)p=step();
assert.equal(p.landed,1);assert.equal(p.damage_age,-1,'A sidestep escapes the committed landing spot');
for(let i=0;i<60&&p.active;i++)p=step();assert.equal(p.active,0,'Finished rocks remove their marker and shadow');
// Observe the actual back-view strips after moving above the enemy.
boot();for(let i=0;i<150;i++)step(BTN.UP);
for(let i=0;i<1600;i++){p=step();if(p.back_move===255&&p.back_attack===255)break;}
assert.equal(p.back_move,255);assert.equal(p.back_attack,255);
const back=p;
// Kill the enemy normally and wait for every rubble pose before removal.
boot();
for(let i=0;i<2400;i++){
 const e=ints(enemy,15),m=ints(motor,2),dx=(e[12]-m[0])/4096,dy=(e[13]-m[1])/4096;
 const sx=dx-dy,sy=(dx+dy)/2;
 const ax=Math.abs(sx)>Math.abs(sy)*.4?Math.sign(sx):0,ay=Math.abs(sy)>Math.abs(sx)*.25?Math.sign(sy):0;
 const direction=(ax>0?BTN.RIGHT:ax<0?BTN.LEFT:0)|(ay>0?BTN.DOWN:ay<0?BTN.UP:0);
 p=step((i%24===0?BTN.A:0)|(Math.hypot(sx,sy)>30||i%24===23?direction:0));
 if(p.death===255&&ints(enemy,9)[8]===1)break;
}
assert.equal(p.death,255);assert.equal(ints(enemy,9)[7],1);assert.equal(ints(enemy,9)[8],1);
fs.writeFileSync(`${out}/results.json`,JSON.stringify({passive,back,combat:p,peakLift:peak},null,2));
console.log('ROM Cairn Hurler: front/back poses, timed release, arcing flight, fixed target, dodgeable landing-only damage, cleanup and full death passed.');
