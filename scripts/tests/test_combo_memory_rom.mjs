// Cycle every decorated arena and repeat finishers to catch VRAM exhaustion
// and animation-frame allocation churn. Controls only; no RAM modifications.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {loadRom,BTN,saveScreenshot, setOutToGlade } from '../../harness/node.mjs';
const emu=loadRom(),out='build/combo-memory-check';fs.mkdirSync(out,{recursive:true});
function ints(name,n){const b=emu.readBytes(emu.symbols.addr('dof::'+name),n*4),v=new DataView(b.buffer,b.byteOffset,b.byteLength);return Array.from({length:n},(_,i)=>v.getInt32(i*4,true));}
function step(b=0){emu.setButtons(b);emu.step();return ints('combo_probe',18);}
function boot(){emu.reset();for(let i=0;i<300;i++)step(setOutToGlade(i));}
boot();step(BTN.R|BTN.SELECT);for(let i=0;i<80;i++)step();
// The clearing's prize may land in reach: open it first, as that swallows a press.
for(let f=0;f<420;f++)step([0,5,17,29].includes(f%105)?BTN.A:0);
const scenes=[];
for(let room=0;room<10;room++){
 if(room){step(BTN.SELECT);for(let i=0;i<30;i++)step();}
 let peak=0,visible=0,ids;
 const before=ints('combo_probe',18)[2];
 for(let frame=0;frame<420;frame++){
  const phase=frame%105,p=step([0,5,17,29].includes(phase)?BTN.A:0);
  peak=Math.max(peak,p[10]);
  if(phase===0)ids=undefined;
  if(p[3]>=0&&p[9]===4){
   assert.equal(p[13],128,'Only 4 KiB of effect tiles are live');
   if(ids)assert.deepEqual(p.slice(14,18),ids,'No effect reallocation between frames');
   else ids=p.slice(14,18);
   visible++;
  }
  assert.ok(ints('combat_probe',5)[4]>0,'Test remains in a live gameplay scene');
 }
 const p=ints('combo_probe',18);
 assert.ok(p[2]-before>=4,`Arena ${room}: four finishers expected, got ${p[2]-before}; probe ${p}`);
 assert.ok(peak<=1024,'Sprite tile use stays inside GBA VRAM');
 scenes.push({room,peak,visibleFrames:visible,skipped:p[12]});
 if(room===5)saveScreenshot(emu,`${out}/causeway.png`,3);
}
// A real boss encounter also loads its two large body sprites.
boot();step(BTN.R|BTN.B|BTN.SELECT);for(let i=0;i<170;i++)step();
let observed=false;
for(let i=0;i<78;i++){const p=step([0,5,17,29].includes(i)?BTN.A:0);if(p[3]>=0)observed=true;}
assert.ok(observed,'The combo runs in the real Thornhide encounter');
assert.equal(ints('run_probe',2)[0],20);
fs.writeFileSync(`${out}/results.json`,JSON.stringify({scenes,boss:ints('combo_probe',18)},null,2));
console.log(`ROM combo VRAM: 40 finishers across 10 arenas plus Thornhide; max ${Math.max(...scenes.map(s=>s.peak))}/1024 tiles; stable cropped effect blocks.`);
