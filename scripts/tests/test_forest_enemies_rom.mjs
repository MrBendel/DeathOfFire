// Live-ROM checks using normal controls and the documented encounter shortcut.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {loadRom,saveScreenshot,BTN, setOutToGlade } from '../../harness/node.mjs';
const emu=loadRom(),addr=emu.symbols.addr('dof::enemy_probe'),motor=emu.symbols.addr('dof::motor_probe');
const fields=['hound_move','hound_attack','hound_death','wisp_move','wisp_attack','wisp_death','casts','deaths_started','deaths_finished','spawned','wisp_spawned','hound_damage_tick','target_x','target_y','target_kind','glob_move','glob_attack','glob_death','glob_spawned','glob_damage_tick','glob_landings','bramble_move','bramble_attack','bramble_death','bramble_spawned','bramble_damage_tick','bramble_rushes','mauler_move','mauler_attack','mauler_death','mauler_spawned','mauler_damage_tick','mauler_slams','bramble_back_move','bramble_back_attack','mauler_back_move','mauler_back_attack','mauler_warning_frames','mauler_target_x','mauler_target_y','mauler_marker','mauler_attack_tick','bramble_attack_tick','bramble_attack_angle','mauler_attack_angle'];
function ints(addr,count){const b=emu.readBytes(addr,count*4),v=new DataView(b.buffer,b.byteOffset,b.byteLength);return Array.from({length:count},(_,i)=>v.getInt32(i*4,true))}
function probe(){return Object.fromEntries(ints(addr,fields.length).map((v,i)=>[fields[i],v]))}
function step(buttons=0){emu.setButtons(buttons);emu.step();return probe()}
function boot(key){emu.reset();for(let i=0;i<300;i++)step(setOutToGlade(i));step(BTN.R|BTN.L|(key==='mauler'?BTN.UP:BTN.DOWN));step();}
const out='build/enemy-art/forest-rom-check';fs.mkdirSync(out,{recursive:true});
const results={};
for(const [key,mask,first,last] of [['bramble',63,18,30],['mauler',255,39,45]]){
 boot(key);let p;
 for(let i=0;i<1800;i++){
  p=step();
  if(key==='mauler'&&p.mauler_attack_tick===30){for(let n=0;n<3;n++)step();saveScreenshot(emu,`${out}/mauler-warning.png`,3);}
  if(p[key+'_attack']===mask&&p[key+'_damage_tick']>=0){for(let n=0;n<3;n++)step();saveScreenshot(emu,`${out}/${key}.png`,3);break;}
 }
 assert.equal(p[key+'_move'],mask,key+' shows all movement poses');
 assert.equal(p[key+'_attack'],mask,key+' shows every attack pose');
 assert.ok(p[key+'_damage_tick']>=first&&p[key+'_damage_tick']<last,key+' damage happens only in the active window');
 if(key==='mauler'){assert.ok(p.mauler_warning_frames>=39);assert.ok(p.mauler_slams>0);}
 else assert.ok(p.bramble_rushes>0);
 results[key]={passive:p};
 boot(key);let lastAttack=-1,locked;
 for(let i=0;i<2400;i++){
  p=probe();const m=ints(motor,2);
  const dx=(p.target_x-m[0])/4096,dy=(p.target_y-m[1])/4096,sx=dx-dy,sy=(dx+dy)/2;
  const ax=Math.abs(sx)>Math.abs(sy)*.4?Math.sign(sx):0,ay=Math.abs(sy)>Math.abs(sx)*.25?Math.sign(sy):0;
  const direction=(ax>0?BTN.RIGHT:ax<0?BTN.LEFT:0)|(ay>0?BTN.DOWN:ay<0?BTN.UP:0);
  const tick=p[key+'_attack_tick'];
  if(tick>=0){
   const target=key==='mauler'?[p.mauler_target_x,p.mauler_target_y,p.mauler_attack_angle]:[p.bramble_attack_angle];
   if(lastAttack<0||tick<lastAttack)locked=target;
   else assert.deepEqual(target,locked,key+' keeps attack heading/target locked');
  }
  lastAttack=tick;
  // Back off while the Mauler winds up a slam: with impact pauses the swing
  // rhythm no longer lines up, and standing in the slam costs the fight.
  const away=(ax>0?BTN.LEFT:ax<0?BTN.RIGHT:0)|(ay>0?BTN.UP:ay<0?BTN.DOWN:0);
  if(key==='mauler'&&tick>=0&&tick<45)step(away);
  else step((i%24===0?BTN.A:0)|(Math.hypot(sx,sy)>30||i%24===23?direction:0));
  p=probe();
  assert.ok(p.deaths_finished<=p.deaths_started&&p.deaths_started<=p.spawned);
  if(p[key+'_death']===mask&&p.deaths_finished===1)break;
 }
 assert.equal(p[key+'_death'],mask,key+' completes every death pose');
 assert.equal(p.deaths_started,1);assert.equal(p.deaths_finished,1);
 assert.equal(p.mauler_marker,0,'Telegraph is cleared with its owner');
 results[key].combat=p;
 boot(key);
 for(let i=0;i<120;i++)step(BTN.UP);
 let lockedBack,lastBack=-1,observedLock=false;
 for(let i=0;i<1800;i++){
  p=probe();const tick=p[key+'_attack_tick'];
  if(tick>=0){
   const target=key==='mauler'?[p.mauler_target_x,p.mauler_target_y,p.mauler_attack_angle]:[p.bramble_attack_angle];
   if(lastBack<0||tick<lastBack)lockedBack=target;
   else{assert.deepEqual(target,lockedBack,'Moving the hero does not redirect a committed attack');observedLock=true;}
  }
  lastBack=tick;
  step(tick>=5&&tick<12?BTN.RIGHT:0);
  p=probe();
  if(p[key+'_back_attack']===mask&&p[key+'_back_move']===mask){for(let n=0;n<3;n++)step();saveScreenshot(emu,`${out}/${key}-back.png`,3);break;}
 }
 assert.equal(p[key+'_back_move'],mask,key+' uses the real back-view movement strip');
 assert.equal(p[key+'_back_attack'],mask,key+' uses every back-view attack pose');
 assert.ok(observedLock);results[key].back=p;
}
fs.writeFileSync(`${out}/results.json`,JSON.stringify(results,null,2));
console.log('ROM forest enemies: complete movement/attack/death poses, rush/slam damage windows, locked heading/target, floor warning and once-only death bookkeeping passed.');
