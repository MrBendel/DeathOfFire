// Browse the field guide through native buttons; never write emulator RAM.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {loadRom,saveScreenshot,BTN} from '../../harness/node.mjs';
const emu=loadRom(),out='build/bestiary-check';fs.mkdirSync(out,{recursive:true});
function read(name,n){const b=emu.readBytes(emu.symbols.addr('dof::'+name),n*4),v=new DataView(b.buffer,b.byteOffset,b.byteLength);return Array.from({length:n},(_,i)=>v.getInt32(i*4,true))}
function p(){return read('bestiary_probe',7)}
function step(b=0){emu.setButtons(b);emu.step();return p()}
function tap(b){for(let i=0;i<4;i++)step(b);for(let i=0;i<8;i++)step();}
for(let i=0;i<220;i++)step();saveScreenshot(emu,`${out}/camp.png`,3);
// SELECT opens the camp menu, whose fourth row is the bestiary. The menu keeps
// its place only while you stay in camp, so it is the same walk every time.
function open(){tap(BTN.SELECT);for(let i=0;i<3;i++)tap(BTN.DOWN);tap(BTN.A);for(let i=0;i<70;i++)step();}
open();assert.equal(p()[0],1);assert.equal(p()[6],8);
const results=[];
for(let entry=0;entry<8;entry++){
 assert.equal(p()[1],entry);assert.equal(p()[5],entry===6?2:1);
 const motions=entry===6?5:entry===7?2:3;
 const counts=entry===4||entry===5?[8,8,8]:entry===6?[6,6,6,6,6]:entry===7?[2,2]:[6,6,6];
 const starts=entry===4||entry===5?[0,8,16]:entry===6?[0,6,12,18,24]:entry===7?[0,2]:[0,6,12];
 const poses=[];
 for(let motion=0;motion<motions;motion++){
  assert.equal(p()[2],motion);const seen=new Set();
  for(let i=0;i<180;i++){const q=step();seen.add(q[4]);assert.equal(q[0],1);}
  assert.deepEqual([...seen].sort((a,b)=>a-b),Array.from({length:counts[motion]},(_,i)=>starts[motion]+i),`Entry ${entry} motion ${motion}: complete poses without flash frames`);
  poses.push([...seen]);
  if(motion===1)saveScreenshot(emu,`${out}/enemy-${entry}.png`,3);
  tap(BTN.A);
 }
 assert.equal(p()[2],0,'Motion list wraps');
 tap(BTN.DOWN);assert.equal(p()[3],1);
 if(entry>=3&&entry<=6){tap(BTN.DOWN);assert.equal(p()[3],2);for(let i=0;i<8;i++)step();assert.ok(p()[4]>=(entry===6?30:entry===3?18:24),'Real back art is selected');}
 results.push({entry,poses});tap(BTN.RIGHT);
}
assert.equal(p()[1],0,'Entry list wraps forwards');tap(BTN.LEFT);assert.equal(p()[1],7,'Entry list wraps backwards');
for(let n=0;n<3;n++){tap(BTN.B);for(let i=0;i<70;i++)step();assert.equal(p()[0],0);open();assert.equal(p()[0],1);}
tap(BTN.B);for(let i=0;i<70;i++)step();tap(BTN.START);for(let i=0;i<220;i++)step();assert.equal(read('run_probe',1)[0],1,'Camp departure still starts room one');
fs.writeFileSync(`${out}/results.json`,JSON.stringify(results,null,2));
console.log('ROM bestiary: camp shortcut, all eight entries, every motion pose, real back views, native boss composite, wrapping, repeated exit/re-entry, and normal departure passed.');
