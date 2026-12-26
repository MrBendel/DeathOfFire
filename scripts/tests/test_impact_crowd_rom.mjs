// Fight the normal multi-wave room with each warrior, including their own
// swipes/spin, enemies, pickups, shadows and optional contacts together.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {loadRom,BTN} from '../../harness/node.mjs';
import {readInts,selectCampHero} from './camp_hero_helpers.mjs';
const results=[];
for(const hero of [0,2,3]){
  const emu=loadRom(),ints=(n,c)=>readInts(emu,n,c);
  const step=b=>{emu.setButtons(b||0);emu.step();};
  const idle=n=>{for(let i=0;i<n;i++)step();};
  emu.reset();idle(240);selectCampHero(emu,hero);
  const save=emu.sram().slice();new DataView(save.buffer,save.byteOffset).setInt32(28,4,true);
  emu.reset();emu.setSram(save);idle(240);
  step(BTN.START);for(let i=0;i<110;i++)step(i<60?BTN.L:0);
  idle(180); // allow the first wave to converge before attacking the group
  let observed=0,minimumTiles=1024;
  for(let i=0;i<1300;i++){
    const e=ints('enemy_probe',15),m=ints('motor_probe',2);
    const dx=(e[12]-m[0])/4096,dy=(e[13]-m[1])/4096,sx=dx-dy,sy=(dx+dy)/2;
    const dir=(Math.abs(sx)>Math.abs(sy)*.35?(sx>0?BTN.RIGHT:BTN.LEFT):0)|
      (Math.abs(sy)>Math.abs(sx)*.35?(sy>0?BTN.DOWN:BTN.UP):0);
    step((e[14]>=0&&(Math.hypot(sx,sy)>20||i%12===0)?dir:0)|(i%4===0?BTN.A:0));
    const p=ints('impact_probe',18),pal=ints('palette_probe',7);
    assert.ok(p[6]<=6&&p[7]<=36&&p[8]<=1,'Crowd cannot exceed contact budgets');
    assert.equal(pal[6],0,'No held animation frames due to tile exhaustion');
    minimumTiles=Math.min(minimumTiles,pal[3]);
    observed=Math.max(observed,p[6]);
    if(ints('combat_probe',5)[4]<=0)break;
  }
  const p=ints('impact_probe',18);
  assert.ok(p[3]>=8,`Hero ${hero}: crowded fight exercises repeated contacts (${p})`);
  assert.ok(observed>=2,`Hero ${hero}: overlapping multi-target effects are observed; peak=${observed}, probe=${p}`);
  results.push({hero,contacts:p[3],peakSprites:p[9],peakTiles:p[10],minimumFreeTiles:minimumTiles,skipped:p[2]});
}
fs.mkdirSync('build/impact-rom',{recursive:true});
assert.ok(results.some(r=>r.peakSprites>=3),'At least one crowded fight overlaps three or more contacts');
fs.writeFileSync('build/impact-rom/crowd.json',JSON.stringify(results,null,2));
console.log('Impact crowd ROM: three warriors, repeated overlapping impacts, own finishers and live enemies; pool bounds and frame allocations passed.',results);
