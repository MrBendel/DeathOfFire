// Both new movesets must damage real opponents, not just play their animations.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {loadRom,BTN} from '../../harness/node.mjs';
import {readInts,selectCampHero} from './camp_hero_helpers.mjs';
const results=[];
for(const hero of [2,3]){
  const emu=loadRom();const ints=(n,c)=>readInts(emu,n,c);
  const step=b=>{emu.setButtons(b||0);emu.step();};
  const idle=n=>{for(let i=0;i<n;i++)step();};
  emu.reset();idle(240);selectCampHero(emu,hero);
  // A legitimate maxed Ember Heart save gives the combat bot enough time to
  // observe all hits. Runtime RAM and enemies are never modified.
  const save=emu.sram().slice();new DataView(save.buffer,save.byteOffset).setInt32(28,4,true);
  emu.reset();emu.setSram(save);idle(240);
  step(BTN.START);for(let i=0;i<110;i++)step(i<60?BTN.L:0);
  step(BTN.R|BTN.B|BTN.SELECT);idle(170);
  let normalHits=0,spinHits=0;
  for(let i=0;i<1400;i++){
    const e=ints('enemy_probe',15),m=ints('motor_probe',2);
    const dx=(e[12]-m[0])/4096,dy=(e[13]-m[1])/4096,sx=dx-dy,sy=(dx+dy)/2;
    const dir=(Math.abs(sx)>Math.abs(sy)*.35?(sx>0?BTN.RIGHT:BTN.LEFT):0)|
              (Math.abs(sy)>Math.abs(sx)*.35?(sy>0?BTN.DOWN:BTN.UP):0);
    step((e[14]>=0&&(Math.hypot(sx,sy)>22||i%12===0)?dir:0)|(i%5===0?BTN.A:0));
    spinHits=ints('combo_probe',6)[5];normalHits=ints('combat_probe',4)[3]-spinHits;
    if(normalHits>0&&spinHits>0)break;
    if(ints('combat_probe',5)[4]<=0)break;
  }
  assert.ok(normalHits>0,`Hero ${hero}: normal strikes deal damage`);
  assert.ok(spinHits>0,`Hero ${hero}: spin deals damage; normal=${normalHits}, probe=${ints('combo_probe',10)}`);
  results.push({hero,normalHits,spinHits,hp:ints('combat_probe',5)[4]});
}
fs.mkdirSync('build/playable-damage',{recursive:true});
fs.writeFileSync('build/playable-damage/results.json',JSON.stringify(results,null,2));
console.log('New playable combat: Sai and Rose normal strikes and spin finishers damage real enemies.');
