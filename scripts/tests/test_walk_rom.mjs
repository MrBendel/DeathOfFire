// Compare gait cadence in the actual ROM without changing movement or RAM.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {loadRom,saveScreenshot,BTN} from '../../harness/node.mjs';
const e=loadRom(),out='build/walk-check';fs.mkdirSync(out,{recursive:true});
function read(name,n){const b=e.readBytes(e.symbols.addr('dof::'+name),n*4),v=new DataView(b.buffer,b.byteOffset,b.byteLength);return Array.from({length:n},(_,i)=>v.getInt32(i*4,true))}
function step(b=0){e.setButtons(b);e.step();return {motor:read('motor_probe',6),frame:read('combat_probe',11)[10]}}
function boot(){e.reset();for(let i=0;i<300;i++)step(i===210?BTN.START:0)}
const results=[];
for(const [name,dx,dy] of [['e',1,0],['w',-1,0],['n',0,-1],['s',0,1],['ne',1,-1],['nw',-1,-1],['se',1,1],['sw',-1,1]]){
 boot();step(BTN.R|BTN.B|BTN.SELECT);for(let i=0;i<170;i++)step();
 const buttons=(dx>0?BTN.RIGHT:dx<0?BTN.LEFT:0)|(dy>0?BTN.DOWN:dy<0?BTN.UP:0),samples=[];
 for(let i=0;i<32;i++){const p=step(buttons);if(i>=8)samples.push(p);}
 const frames=samples.map(s=>s.frame);assert.ok(frames.every(f=>f>=2&&f<8),`${name}: native run poses`);
 let advances=0;for(let i=1;i<frames.length;i++)advances+=(frames[i]-frames[i-1]+6)%6;
 assert.ok(advances>=6&&advances<=8,`${name}: equal-speed cadence (saw ${advances})`);
 const speed=samples.at(-1).motor[2]/4096;
 results.push({direction:name,advances,speed,frames});saveScreenshot(e,`${out}/${name}.png`,3);
}
const horizontal=results.find(r=>r.direction==='e'),vertical=results.find(r=>r.direction==='n');
assert.ok(vertical.speed/horizontal.speed>1.35,'Vertical movement compensation remains intact');
assert.ok(Math.abs(vertical.advances-horizontal.advances)<=1,'Up/down no longer accelerate the gait');
boot();step(BTN.R|BTN.SELECT);for(let i=0;i<120;i++)step();
let tail=[];for(let i=0;i<320;i++){let p=step(BTN.RIGHT);if(i>=290)tail.push(p);}
assert.ok(tail.every(p=>p.frame<2||p.frame>=8),'Blocked movement uses a ready pose');
assert.ok(tail.every(p=>Math.abs(p.motor[0]-tail[0].motor[0])<4096&&Math.abs(p.motor[1]-tail[0].motor[1])<4096),'Wall test remains stationary');
fs.writeFileSync(`${out}/results.json`,JSON.stringify(results,null,2));
console.log('ROM walk: matched cadence across eight directions, unchanged vertical movement compensation, and idle feet against collision passed.');
