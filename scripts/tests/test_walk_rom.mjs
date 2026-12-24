// Compare gait cadence in the actual ROM without changing movement or RAM.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {loadRom,saveScreenshot,BTN, setOutToGlade } from '../../harness/node.mjs';
const e=loadRom(),out='build/walk-check';fs.mkdirSync(out,{recursive:true});
function read(name,n){const b=e.readBytes(e.symbols.addr('dof::'+name),n*4),v=new DataView(b.buffer,b.byteOffset,b.byteLength);return Array.from({length:n},(_,i)=>v.getInt32(i*4,true))}
function step(b=0){e.setButtons(b);e.step();return {motor:read('motor_probe',6),frame:read('combat_probe',11)[10],gait:read('gait_probe',6)}}
function boot(){e.reset();for(let i=0;i<300;i++)step(setOutToGlade(i))}
const verticalHeads=fs.readFileSync('include/dof_vertical_run_art.h','utf8').match(/head_rows\[\] = \{ ([^}]+) \}/)[1].split(',').map(Number);
const results=[];
for(const [name,dx,dy] of [['e',1,0],['w',-1,0],['n',0,-1],['s',0,1],['ne',1,-1],['nw',-1,-1],['se',1,1],['sw',-1,1]]){
 boot();step(BTN.R|BTN.B|BTN.SELECT);for(let i=0;i<170;i++)step();
 const buttons=(dx>0?BTN.RIGHT:dx<0?BTN.LEFT:0)|(dy>0?BTN.DOWN:dy<0?BTN.UP:0),samples=[];
 for(let i=0;i<32;i++){const p=step(buttons);if(i>=8)samples.push(p);}
 const frames=samples.map(s=>s.gait[0]);assert.ok(frames.every(f=>f>=0&&f<6),`${name}: native run poses`);
 const expectedView=dx===0?(dy<0?2:1):0;
 assert.ok(samples.every(s=>s.gait[4]===expectedView),`${name}: correct directional run atlas`);
 assert.ok(samples.every(s=>s.gait[5]===(expectedView?(expectedView-1)*6+s.gait[0]:2+s.gait[0])),`${name}: actual body frame matches stride phase`);
 let advances=0;for(let i=1;i<frames.length;i++)advances+=(frames[i]-frames[i-1]+6)%6;
 assert.ok(advances>=5&&advances<=7,`${name}: equal-speed cadence (saw ${advances})`);
 const speed=samples.at(-1).motor[2]/4096;
 const headRows=expectedView?verticalHeads.slice((expectedView-1)*6,expectedView*6):[5,7,3,5,7,3];
 const headHeights=samples.filter(s=>s.gait[0]>=0).map(s=>{
  const [pose,lift,spriteY,groundY]=s.gait;
  assert.equal(spriteY-groundY,-13-lift,'Only the displayed pose is adjusted; floor pivot stays fixed');
  return headRows[pose]-lift;
 });
 assert.ok(Math.max(...headHeights)-Math.min(...headHeights)<=1,'Run head bob is at most one native pixel');
 results.push({direction:name,advances,speed,frames,headHeights});saveScreenshot(e,`${out}/${name}.png`,3);
}
const horizontal=results.find(r=>r.direction==='e'),verticalMovement=results.find(r=>r.direction==='n');
assert.ok(verticalMovement.speed/horizontal.speed>1.35,'Vertical movement compensation remains intact');
assert.ok(Math.abs(verticalMovement.advances-horizontal.advances)<=1,'Up/down no longer accelerate the gait');
boot();step(BTN.R|BTN.SELECT);for(let i=0;i<120;i++)step();
let tail=[];for(let i=0;i<320;i++){let p=step(BTN.RIGHT);if(i>=290)tail.push(p);}
assert.ok(tail.every(p=>p.frame<2||p.frame>=8),'Blocked movement uses a ready pose');
assert.ok(tail.every(p=>Math.abs(p.motor[0]-tail[0].motor[0])<4096&&Math.abs(p.motor[1]-tail[0].motor[1])<4096),'Wall test remains stationary');
fs.writeFileSync(`${out}/results.json`,JSON.stringify(results,null,2));
console.log('ROM walk: dedicated north/south cycles, one-pixel head bob and matched gentler cadence across eight directions, unchanged vertical movement compensation, and idle feet against collision passed.');
