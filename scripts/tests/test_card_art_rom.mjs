// A real pickup reveals a rarity back, then the correct illustrated front.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {loadRom,BTN,saveScreenshot, setOutToGlade } from '../../harness/node.mjs';
const e=loadRom(),out='build/card-art/rom-check';fs.mkdirSync(out,{recursive:true});
const address=e.symbols.addr('dof::card_reveal_probe');
function probe(){const b=e.readBytes(address,20),v=new DataView(b.buffer,b.byteOffset,b.byteLength);return Array.from({length:5},(_,i)=>v.getInt32(i*4,true));}
function step(b=0){e.setButtons(b);e.step();return probe();}
e.reset();for(let i=0;i<300;i++)step(setOutToGlade(i));
step(BTN.R|BTN.SELECT);for(let i=0;i<80;i++)step();
step(BTN.R|BTN.START);
let back=false,front=false,edge=false,tier;
for(let i=0;i<210;i++){
 const p=step(),[age,side,icon,scale]=p;
 if(age>=3&&age<=6){assert.equal(side,1);assert.equal(icon,0);assert.equal(scale,100);tier=p[4];if(!back)saveScreenshot(e,`${out}/back.png`,3);back=true;}
 if(age>=17&&age<=20){assert.equal(side,2);assert.equal(icon,1);assert.ok(scale<60);edge=true;}
 if(age>=27&&age<=32){assert.equal(side,2);assert.equal(icon,1);assert.equal(scale,100);assert.equal(p[4],tier);if(!front)saveScreenshot(e,`${out}/front.png`,3);front=true;}
}
assert.ok(back&&edge&&front,'All stages appear through normal controls');
assert.equal(probe()[0],-1,'The reveal releases its sprites');
// Find a Rare+ through normal drops and observe its moving shine in-place.
let shineFrames=new Set(),tileIds=new Set(),shinyTier=-1;
for(let drop=0;drop<40&&shineFrames.size<4;drop++){
 step(BTN.R|BTN.START);shineFrames=new Set();tileIds=new Set();
 for(let tick=0;tick<60;tick++){
  step();const b=e.readBytes(address,32),v=new DataView(b.buffer,b.byteOffset,b.byteLength);
  const p=Array.from({length:8},(_,i)=>v.getInt32(i*4,true));
  if(p[4]>=2&&p[0]>=27&&p[0]<=42){
   shinyTier=p[4];shineFrames.add(p[5]);tileIds.add(p[6]);
   assert.equal(p[7],16,'Shine keeps the same 512-byte card tile block');
   if(p[0]===31)saveScreenshot(e,`${out}/shine.png`,3);
  }
 }
}
assert.ok(shineFrames.size>=4,'Rare+ shine advances through distinct frames');
assert.equal(tileIds.size,1,'Animation reuses its existing VRAM allocation');
fs.writeFileSync(`${out}/results.json`,JSON.stringify({back,edge,front,tier,expired:true},null,2));
console.log(`ROM card art: back/front reveal and cleanup; tier ${shinyTier} shine plays ${shineFrames.size} frames in one tile block.`);
