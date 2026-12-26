// Exercise confirmed damage through actual controls. No runtime RAM writes.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {loadRom,BTN,saveScreenshot} from '../../harness/node.mjs';
import {readInts,selectCampHero} from './camp_hero_helpers.mjs';

const out='build/impact-rom';fs.mkdirSync(out,{recursive:true});
const results=[];
for(const hero of [0,2,3]){
  const emu=loadRom(), ints=(n,c)=>readInts(emu,n,c);
  const impact=()=>ints('impact_probe',18);
  const step=b=>{emu.setButtons(b||0);emu.step();const p=impact();
    assert.ok(p[6]<=6&&p[7]<=36&&p[8]<=1,'Shared impact pool stays within sprite/tile/large budgets');};
  const idle=n=>{for(let i=0;i<n;i++)step();};
  const tap=b=>{for(let i=0;i<4;i++)step(b);idle(4);};
  emu.reset();idle(240);selectCampHero(emu,hero);
  const save=emu.sram().slice();new DataView(save.buffer,save.byteOffset).setInt32(28,4,true);
  emu.reset();emu.setSram(save);idle(240);
  step(BTN.START);for(let i=0;i<110;i++)step(i<60?BTN.L:0);

  function aim(){
    const e=ints('enemy_probe',15),m=ints('motor_probe',2);
    const dx=(e[12]-m[0])/4096,dy=(e[13]-m[1])/4096,sx=dx-dy,sy=(dx+dy)/2;
    const dir=(Math.abs(sx)>Math.abs(sy)*.35?(sx>0?BTN.RIGHT:BTN.LEFT):0)|
      (Math.abs(sy)>Math.abs(sx)*.35?(sy>0?BTN.DOWN:BTN.UP):0);
    return {dir,distance:Math.hypot(sx,sy),kind:e[14]};
  }
  // R+L+B is the existing isolated Cairn Hurler playtest encounter.
  tap(BTN.R|BTN.L|BTN.B);idle(100);
  saveScreenshot(emu,`${out}/isolation-${hero}.png`,2);
  assert.equal(aim().kind,6,'The isolated encounter contains a stone Hurler');
  const captures=[];let captureUntil=-1,frameNo=0;
  for(let i=0;i<2200;i++){
    const a=aim();
    step((a.kind>=0&&(a.distance>23||i%12===0)?a.dir:0)|(i%5===0?BTN.A:0));
    const p=impact();
    if(hero===2&&p[3]>0&&captureUntil<0)captureUntil=i+130;
    if(hero===2&&i<=captureUntil&&i%2===0){
      const path=`${out}/sai-${String(frameNo++).padStart(3,'0')}.png`;
      saveScreenshot(emu,path,2);captures.push(path);
    }
    if(p[5]>0&&p[6]===0)break;
    assert.ok(ints('combat_probe',5)[4]>0,`Hero ${hero} remains alive during stone combat`);
  }
  let p=impact();
  assert.ok(p[3]>0,`Hero ${hero}: weapon contacts appear on confirmed melee hits`);
  assert.ok(p[4]>0,`Hero ${hero}: nonlethal stone strikes emit chips; impact=${p}, enemy=${ints('enemy_probe',69)}, palette=${ints('palette_probe',7)}`);
  assert.equal(p[5],1,`Hero ${hero}: exactly one canonical stone breakup`);
  assert.equal(p[12]&(1<<hero),1<<hero,'Profile matches the active warrior');
  assert.ok(p[14]&(1<<2),'Spin impacts use the same shared resolver');
  assert.equal(p[1],0,'Damage hit gates do not submit duplicate effects');
  const melee=p.slice();
  idle(30);
  assert.equal(impact()[5],1,'No repeated shatter while enemy death animation advances');

  // A fresh high-HP stone target lets the knife hit outward and on return.
  tap(BTN.R|BTN.L|BTN.B);idle(100);
  for(let i=0;i<1700;i++){
    const a=aim();
    const movement=a.distance>65||i%24===0?a.dir:0;
    step(movement|(i%70===0?BTN.R:0));
    p=impact();
    if((p[13]&6)===6)break;
    assert.ok(ints('combat_probe',5)[4]>0,`Hero ${hero} remains alive during knife combat`);
  }
  p=impact();
  assert.equal(p[13]&6,6,`Hero ${hero}: outward and return hits have distinct feedback`);
  assert.ok(p[14]&(1<<4),'Ranged beat uses the shared resolver');
  tap(BTN.R|BTN.SELECT);idle(90);
  const before=impact()[0];
  for(let i=0;i<70;i++)step(i%5===0?BTN.A:0);
  assert.equal(impact()[0],before,'Whiffing does not emit contact events');
  results.push({hero,melee,final:p,captures:captures.length});
}
fs.writeFileSync(`${out}/results.json`,JSON.stringify(results,null,2));
console.log('Impact ROM: all three playable warriors, whiffs, stone chips, one breakup per death, outward/return hits and bounded memory passed.');
