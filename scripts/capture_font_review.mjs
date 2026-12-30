// Comparable real-ROM screenshots, using buttons and supported save data only.
import fs from 'node:fs';
import {loadRom,BTN,saveScreenshot} from '../harness/node.mjs';
const phase=process.argv[2]||'after';
if(!['before','after'].includes(phase))throw new Error('Expected before or after');
const out=`build/font-review/${phase}`;fs.mkdirSync(out,{recursive:true});
const emu=loadRom();const step=b=>{emu.setButtons(b||0);emu.step();};
const idle=n=>{for(let i=0;i<n;i++)step();};
const press=(b,n=18)=>{step(b);step(b);idle(n);};
const shot=name=>{saveScreenshot(emu,`${out}/${name}.png`,1);saveScreenshot(emu,`${out}/${name}-3x.png`,3);};
emu.reset();idle(240);shot('camp');press(BTN.SELECT);shot('camp-menu');press(BTN.B);
press(BTN.START,1);for(let i=0;i<115;i++)step(i<60?BTN.L:0);shot('hud');
press(BTN.START);shot('pause');
// A small collection exercises the shared rarity recoloring and workshop.
emu.reset();idle(240);const save=emu.sram().slice(),view=new DataView(save.buffer,save.byteOffset);
save[512+8+4*5]=12;save[512+8+5*5+2]=5;view.setInt32(512+1292,17,true);
emu.reset();emu.setSram(save);idle(240);press(BTN.L,60);shot('workshop');
console.log(`Captured native ROM font review: ${out}`);
