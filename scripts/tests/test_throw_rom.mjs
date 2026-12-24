// Fresh ROM boots and button input only; no game RAM is modified.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {loadRom,saveScreenshot,setOutToGlade} from '../../harness/node.mjs';
const emu=loadRom(),addr=emu.symbols.addr('dof::throw_probe'),motor=emu.symbols.addr('dof::motor_probe'),enemy=emu.symbols.addr('dof::enemy_probe');
const names=['stage','tick','body_pose','launches','catches','outward_hits','return_hits','x','y','face_x','face_y','max_distance','obstacle_returns','cancels','chain_segments','chain_length','chain_bend','chain_peak_length','aimed','aim_facing_error','aim_target_error'];
function ints(addr,n){const b=emu.readBytes(addr,n*4),v=new DataView(b.buffer,b.byteOffset,b.byteLength);return Array.from({length:n},(_,i)=>v.getInt32(i*4,true))}
function probe(){return Object.fromEntries(ints(addr,names.length).map((v,i)=>[names[i],v]))}
function step(buttons=0){emu.setButtons(buttons);emu.step();return probe()}
function boot(){emu.reset();for(let i=0;i<300;i++)step(setOutToGlade(i))}
fs.mkdirSync('build/throw-art/rom-check',{recursive:true});
const results=[];
for(const [label,buttons,x,y] of [['S',128,0,1],['SE',144,1,1],['E',16,1,0],['NE',80,1,-1],['N',64,0,-1],['NW',96,-1,-1],['W',32,-1,0],['SW',160,-1,1]]){
 boot();for(let i=0;i<8;i++)step(buttons);step();
 const poses=new Set(),stages=new Set();let p,sawChain=false,sawCurve=false,peak=0,retracted=false;
 for(let t=0;t<125;t++){
  p=step(t===0?256:0);poses.add(p.body_pose);stages.add(p.stage);
  assert.ok(p.chain_segments<=16,'Chain stays within its sprite budget');
  if(p.chain_segments>0){sawChain=true;peak=Math.max(peak,p.chain_length);}
  if(p.stage===3&&p.chain_bend>0)sawCurve=true;
  if(p.stage===3&&p.chain_length<peak-8)retracted=true;
  if(p.stage===0||p.stage===1||p.stage===4)assert.equal(p.chain_segments,0,'No chain without an airborne knife');
  if(t<8)assert.equal(p.launches,0,'No knife appears before release');
  if(t===8)assert.equal(p.launches,1,'Release occurs on the designed frame');
  assert.equal(p.face_x,x);assert.equal(p.face_y,y);
  if(label==='E'&&[2,6,10,20,36,54,65].includes(t))saveScreenshot(emu,`build/throw-art/rom-check/e-${t}.png`,3);
 }
 for(let pose=0;pose<6;pose++)assert.ok(poses.has(pose),label+' shows pose '+pose);
 for(const stage of [1,3,4])assert.ok(stages.has(stage),label+' shows flight stage '+stage);
 assert.ok(stages.has(2)||p.obstacle_returns>0,label+' flies outward or immediately recalls from a wall');
 assert.equal(p.launches,1);assert.equal(p.catches,1);assert.equal(p.stage,0);
 assert.ok(sawChain,label+' displays the chain');
 if(peak>12)assert.ok(sawCurve,label+' chain curves on recall');
 if(peak>40)assert.ok(retracted,label+' chain visibly reels in');
 results.push({label,...p});
}
assert.ok(results.some(p=>p.max_distance>80),'Knife reaches beyond the normal melee range');
// Holding R cannot create another knife. A dash during wind-up cancels release.
boot();for(let i=0;i<120;i++)step(256);assert.equal(probe().launches,1);
boot();step(256);step();step(2);for(let i=0;i<100;i++)step();
assert.equal(probe().launches,0);assert.equal(probe().cancels,1);
assert.equal(probe().chain_segments,0,'Canceled wind-up leaves no chain');
// An airborne knife returns to a moving/dashing player rather than its origin.
boot();step(16);step(256);for(let i=0;i<100;i++)step(i===12?34:i<45?32:0);
assert.equal(probe().launches,1);assert.equal(probe().catches,1);
assert.equal(probe().chain_segments,0,'Dash recall cleans up the chain');
// Fight using only the R throw to observe both real outgoing and return hits.
// Aim assist: every locked throw flies straight at its enemy and never more
// than the cone (40 screen degrees) off the hero's facing.
boot();let hitResult,aimedSeen=0;
for(let f=0;f<2800;f++){
 const e=ints(enemy,15),m=ints(motor,2),p=probe();
 const dx=(e[12]-m[0])/4096,dy=(e[13]-m[1])/4096,sx=dx-dy,sy=(dx+dy)/2;
 const ax=Math.abs(sx)>Math.abs(sy)*.4?Math.sign(sx):0,ay=Math.abs(sy)>Math.abs(sx)*.25?Math.sign(sy):0;
 const direction=(ax>0?16:ax<0?32:0)|(ay>0?128:ay<0?64:0);
 let buttons=0;
 if(e[14]>=0){
  if(p.stage===0){buttons=direction;if(f%3===0)buttons|=256;}
  else if(Math.hypot(sx,sy)>130)buttons=direction;
 }
 hitResult=step(buttons);
 if(hitResult.aimed>aimedSeen){
  aimedSeen=hitResult.aimed;
  assert.ok(hitResult.aim_facing_error<=40,`Aimed throw stays within the cone (${hitResult.aim_facing_error} degrees off facing)`);
  assert.ok(hitResult.aim_target_error<=4,`Aimed throw flies at its enemy (${hitResult.aim_target_error} degrees off)`);
 }
 if(hitResult.outward_hits>0&&hitResult.return_hits>0&&aimedSeen>0)break;
}
assert.ok(aimedSeen>0,'Throws toward a nearby enemy lock onto it');
assert.ok(hitResult.outward_hits>0,'Outgoing knife damages real enemies');
assert.ok(hitResult.return_hits>0,'Returning knife damages real enemies');
fs.writeFileSync('build/throw-art/rom-check/results.json',JSON.stringify({directions:results,combat:hitResult},null,2));
console.log('ROM throw: eight facings, six poses, release, recall, dash cancel, both damage legs, aim assist, and extending/curved/retracting chain within sprite budget passed.');
