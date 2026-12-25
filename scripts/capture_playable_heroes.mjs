// Capture actual ROM frames for camp activities and Rose's playable combo.
import fs from 'node:fs';
import {loadRom,BTN,saveScreenshot} from '../harness/node.mjs';
import {selectCampHero} from './tests/camp_hero_helpers.mjs';
const emu=loadRom(),out='build/playable-heroes';fs.mkdirSync(out,{recursive:true});
const step=b=>{emu.setButtons(b||0);emu.step();};
const idle=n=>{for(let i=0;i<n;i++)step();};
emu.reset();idle(240);
let n=0;
for(const hero of [2,3]){
  selectCampHero(emu,hero);idle(25);
  for(let i=0;i<150;i++){step();if(i%6===0)saveScreenshot(emu,`${out}/camp-${String(n++).padStart(3,'0')}.png`,2);}
}
step(BTN.START);for(let i=0;i<110;i++)step(i<60?BTN.L:0);
step(BTN.R|BTN.SELECT);idle(80);
for(let i=0;i<8;i++)step(BTN.RIGHT);idle(4);
n=0;
for(let i=0;i<85;i++){
  step([0,3,15,27].includes(i)?BTN.A:0);
  if(i%2===0)saveScreenshot(emu,`${out}/rose-${String(n++).padStart(3,'0')}.png`,2);
}
console.log('Captured live camp activities and playable sword combo:',out);
