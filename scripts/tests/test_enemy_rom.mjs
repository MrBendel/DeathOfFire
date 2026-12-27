// Observe every new enemy pose in the actual ROM, without modifying game RAM.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {loadRom,saveScreenshot} from '../../harness/node.mjs';
const emu=loadRom(),addr=emu.symbols.addr('dof::enemy_probe'),motor=emu.symbols.addr('dof::motor_probe');
const names=['hound_move','hound_attack','hound_death','wisp_move','wisp_attack','wisp_death','casts','deaths_started','deaths_finished','spawned','wisp_spawned','hound_damage_tick','target_x','target_y','target_kind','glob_move','glob_attack','glob_death','glob_spawned','glob_damage_tick','glob_landings'];
function probe(){const bytes=emu.readBytes(addr,names.length*4),v=new DataView(bytes.buffer,bytes.byteOffset,bytes.byteLength);return Object.fromEntries(names.map((name,i)=>[name,v.getInt32(i*4,true)]))}
function step(buttons=0){emu.setButtons(buttons);emu.step();return probe()}
function boot(wait=0){emu.reset();for(let i=0;i<300+wait;i++)step(i===210+wait?8:0)}
fs.mkdirSync('build/enemy-art/rom-check',{recursive:true});
// The first room varies: in some, the hound finishes the hero before the glob lands a hit.
let passive;
for(let go=0;go<10&&!(passive?.hound_attack===63&&passive.glob_attack===63&&passive.glob_damage_tick>=0);go++){
boot(go*7);
for(let i=0;i<1500;i++){
 passive=step();
 if(passive.hound_attack===63&&passive.glob_attack===63){for(let n=0;n<3;n++)step();saveScreenshot(emu,'build/enemy-art/rom-check/hound.png',3);break}
}
}
assert.equal(passive.hound_move,63,'All six hound movement poses appear');
assert.equal(passive.hound_attack,63,'All six hound attack poses appear');
assert.equal(passive.glob_move,63,'All six glob bounce poses appear');
assert.equal(passive.glob_attack,63,'All six glob slam poses appear');
assert.ok(probe().glob_damage_tick>=22&&probe().glob_damage_tick<26,'Glob damage occurs only on landing');
assert.ok(probe().glob_landings>0,'Glob completes a leap and lands');
// Isolate a hound through the playtest encounter controls so overlapping
// attacks from other enemy types cannot consume the player's invulnerability.
boot();step(256|512|32);step();
for(let i=0;i<1800&&probe().hound_damage_tick<0;i++)step();
assert.ok(probe().hound_damage_tick>=14&&probe().hound_damage_tick<18,'Paw damage occurs only on its active poses');
const combat={};
for(const [key,modifier] of [['hound',32],['glob',16],['wisp',1]]){
let castAt=-1,castShot=-1,p;
// A foe killed early may not have shown every pose: try another start.
for(let go=0;go<4&&!(p?.[key+'_move']===63&&p[key+'_death']===63);go++){
boot(go*7);step(256|512|modifier);step();castAt=castShot=-1;
for(let frame=300;frame<4000;frame++){
 p=probe();
 if(p.casts>0&&castAt<0){castAt=frame;castShot=frame+3}
 const bytes=emu.readBytes(motor,8),v=new DataView(bytes.buffer,bytes.byteOffset,8);
 let buttons=0;
 if(p.target_kind>=0){
  const dx=(p.target_x-v.getInt32(0,true))/4096,dy=(p.target_y-v.getInt32(4,true))/4096;
  const sx=dx-dy,sy=(dx+dy)/2;
  const ax=Math.abs(sx)>Math.abs(sy)*.4?Math.sign(sx):0,ay=Math.abs(sy)>Math.abs(sx)*.25?Math.sign(sy):0;
  const direction=(ax>0?16:ax<0?32:0)|(ay>0?128:ay<0?64:0);
  if(!(p.target_kind===1&&p.casts===0)&&!(castAt>=0&&frame-castAt<40)){
   buttons=(frame%24===0?1:0)|(Math.hypot(sx,sy)>30||frame%24===23?direction:0);
  }
 }
 p=step(buttons);
 assert.ok(p.deaths_finished<=p.deaths_started&&p.deaths_started<=p.spawned,'Death/reward bookkeeping stays once per enemy');
 if(frame===castShot)saveScreenshot(emu,'build/enemy-art/rom-check/wisp-cast.png',3);
 if(p[key+'_death']===63&&p.deaths_started===p.deaths_finished)break;
}
}
for(const field of [key+'_move',key+'_death'])assert.equal(p[field],63,field+' contains all six poses');
if(key==='wisp'){
 assert.equal(p.wisp_attack,63,'All cast poses render');
 assert.ok(p.casts>0,'Caster releases a real projectile');
}
assert.equal(p.deaths_started,p.deaths_finished,'Death animations finish before removal');
assert.equal(p.deaths_finished,1,'Exactly one isolated enemy completes death');
combat[key]=p;
}
fs.writeFileSync('build/enemy-art/rom-check/results.json',JSON.stringify({passiveHound:passive,combat},null,2));
console.log('ROM enemies: all three movement/attack/death sets, timed paw and landing damage, cast release, and once-per-enemy death/reward bookkeeping passed.');
