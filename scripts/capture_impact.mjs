// Capture an actual Sai/stone fight on an uncluttered existing arena floor.
import fs from 'node:fs';
import {spawnSync} from 'node:child_process';
import {loadRom,BTN,saveScreenshot} from '../harness/node.mjs';
import {readInts,selectCampHero} from './tests/camp_hero_helpers.mjs';
const emu=loadRom(),out='build/impact-preview';fs.mkdirSync(out,{recursive:true});
const ints=(n,c)=>readInts(emu,n,c),step=b=>{emu.setButtons(b||0);emu.step();};
const idle=n=>{for(let i=0;i<n;i++)step();};
emu.reset();idle(240);selectCampHero(emu,2);
const save=emu.sram().slice();new DataView(save.buffer,save.byteOffset).setInt32(28,4,true);
emu.reset();emu.setSram(save);idle(240);
step(BTN.START);for(let i=0;i<110;i++)step(i<60?BTN.L:0);
for(let i=0;i<6;i++){step(BTN.SELECT);idle(35);}
step(BTN.R|BTN.L|BTN.B);idle(100);
let capture=-1,n=0;
for(let i=0;i<1600;i++){
  const e=ints('enemy_probe',15),m=ints('motor_probe',2);
  const dx=(e[12]-m[0])/4096,dy=(e[13]-m[1])/4096,sx=dx-dy,sy=(dx+dy)/2;
  const dir=(Math.abs(sx)>Math.abs(sy)*.35?(sx>0?BTN.RIGHT:BTN.LEFT):0)|
    (Math.abs(sy)>Math.abs(sx)*.35?(sy>0?BTN.DOWN:BTN.UP):0);
  step((e[14]>=0&&(Math.hypot(sx,sy)>23||i%12===0)?dir:0)|(i%5===0?BTN.A:0));
  const p=ints('impact_probe',18);
  if(capture<0&&p[3]>0)capture=i;
  if(capture>=0&&i%2===0)saveScreenshot(emu,`${out}/frame-${String(n++).padStart(3,'0')}.png`,2);
  if(capture>=0&&i-capture>=160)break;
}
console.log('Captured native ROM impact fight:',n,'frames, probe',ints('impact_probe',18));
if(!n)throw new Error('No impact frames were captured');
const result=spawnSync('python',['-c',
  "from PIL import Image;from pathlib import Path;import sys;p=Path(sys.argv[1]);n=int(sys.argv[2]);f=[Image.open(p/('frame-'+str(i).zfill(3)+'.png')).convert('RGB') for i in range(n)];f[0].save(p/'sai-stone.gif',save_all=True,append_images=f[1:],duration=([30,30,40]*((n+2)//3))[:n],loop=0,disposal=2)",out,String(n)],{encoding:'utf8'});
if(result.status!==0)throw new Error(result.stderr||'Could not assemble impact GIF');
console.log('Portable phone preview:',out+'/sai-stone.gif');
