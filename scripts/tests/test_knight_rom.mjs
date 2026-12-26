// Real buttons, real damage and native VRAM allocations; no game RAM writes.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {spawnSync} from 'node:child_process';
import {loadRom,BTN,saveScreenshot} from '../../harness/node.mjs';
import {readInts,selectCampHero} from './camp_hero_helpers.mjs';
const out='build/knight-rom';fs.mkdirSync(out,{recursive:true});
const results=[];
function boot(hero=0,duo=false){
  const emu=loadRom(),ints=(n,c)=>readInts(emu,n,c),p=()=>ints('knight_probe',28);
  const step=b=>{emu.setButtons(b||0);emu.step();};
  const idle=n=>{for(let i=0;i<n;i++)step();};
  emu.reset();idle(240);selectCampHero(emu,hero);
  const save=emu.sram().slice(),v=new DataView(save.buffer,save.byteOffset);
  v.setInt32(28,4,true);v.setInt32(32,3,true); // valid max Hearth upgrades
  emu.reset();emu.setSram(save);idle(240);
  step(BTN.START);for(let i=0;i<110;i++)step(i<60?BTN.L:0);
  for(let i=0;i<6;i++){step(BTN.SELECT);idle(35);} // uncluttered existing floor
  step(BTN.R|BTN.L|BTN.B|BTN.DOWN|(duo?BTN.LEFT:0));idle(100);
  saveScreenshot(emu,`${out}/spawn-${hero}-${duo}.png`,2);
  assert.equal(p()[0],duo?2:1,`The knight test encounter spawned: knight=${p()}, palettes=${ints('palette_probe',7)}, enemy=${ints('enemy_probe',15)}`);
  function aim(){
    const k=p(),m=ints('motor_probe',2),dx=(k[10]-m[0])/4096,dy=(k[11]-m[1])/4096;
    const sx=dx-dy,sy=(dx+dy)/2;
    const dir=(Math.abs(sx)>Math.abs(sy)*.35?(sx>0?BTN.RIGHT:BTN.LEFT):0)|
      (Math.abs(sy)>Math.abs(sx)*.35?(sy>0?BTN.DOWN:BTN.UP):0);
    return {dir,distance:Math.hypot(sx,sy)};
  }
  return {emu,ints,p,step,idle,aim};
}

for(const hero of [0,2,3]){
  const {emu,ints,p,step,idle,aim}=boot(hero);
  let last=p(),locked,priorTick=-1,tileId=last[24],capturing=false,n=0;
  for(let i=0;i<2600;i++){
    const a=aim(),before=p();
    step((a.distance>19||i%12===0?a.dir:0)|(i%5===0?BTN.A:0));
    const k=p();
    if(k[8]<last[8]&&k[8]>0)assert.ok(k[7]>=48&&k[7]<84,'HP loss occurs only in committed/exposed window');
    if(k[1]>last[1])assert.equal(k[8],last[8],'Armored collisions do not reduce health');
    if(k[7]>=28&&k[7]<=50){
      const target=k.slice(12,14);
      if(priorTick<28)locked=target;
      if(locked)assert.deepEqual(target,locked,'Reticle is fixed after lock, including while struck');
    }
    if(k[3]>last[3])assert.equal(k[27],50,'Each heavy thunk happens at its single impact tick');
    assert.equal(k[24],tileId,'Knight frame uploads keep the same VRAM allocation');
    if(hero===2&&k[7]>=0)capturing=true;
    if(hero===2&&capturing&&i%2===0&&n<170)saveScreenshot(emu,`${out}/fight-${String(n++).padStart(3,'0')}.png`,2);
    priorTick=k[7];last=k;
    if(k[4]>0&&k[17]===255)break;
    assert.ok(ints('combat_probe',5)[4]>0,`Hero ${hero} stays alive through the punish-window fight`);
  }
  const k=p();
  assert.ok(k[1]>0&&k[2]>0&&k[3]>0,`Hero ${hero}: blocks, real damage and single slams occur; ${k}`);
  assert.ok(k[20]>0,'Armored hits push the dragging knight');
  assert.equal(k[18]&(1<<hero),1<<hero,'Warrior can hit the armor');
  assert.equal(k[19]&(1<<hero),1<<hero,'Warrior can punish exposure');
  assert.equal(k[4],1,'One canonical death');assert.equal(k[17],255,'Every head-pop death drawing renders');
  idle(70);assert.equal(p()[4],1,'Death is not restarted');
  results.push({hero,probe:p(),captures:n});
}

// A knife striking armor also blocks before damage/strike effects.
{
  const {p,step,idle,aim}=boot();
  for(let i=0;i<600;i++){
    const a=aim();
    if(a.distance<42){
      step(a.dir);step(BTN.R);let last=p();
      for(let f=0;f<70;f++){
        step();const k=p();
        if(k[26]>last[26])assert.equal(k[8],last[8],'Each blocked knife collision leaves HP unchanged');
        if(k[8]<last[8])assert.ok(k[7]>=48&&k[7]<84,'A returning knife may damage the later exposure window');
        last=k;
      }
      break;
    }
    step(a.dir);
  }
  assert.ok(p()[26]>0,'The returning projectile can collide with armor');
  results.push({ranged:p()});
}

// Walk out after lock: the target must not chase the dodge.
{
  const {ints,p,step,idle,aim}=boot();
  for(let i=0;i<700&&p()[7]<28;i++){const a=aim();step(a.distance>23?a.dir:0);}
  assert.ok(p()[7]>=28&&p()[7]<48,'A locked wind-up was reached');
  const target=p().slice(12,14),hp=ints('combat_probe',5)[4];
  for(let i=0;i<24;i++){step(BTN.RIGHT);if(p()[7]<=50)assert.deepEqual(p().slice(12,14),target);}
  idle(8);
  assert.equal(ints('combat_probe',5)[4],hp,'A normal sidestep escapes the fixed impact');
  assert.ok(p()[3]>=1);results.push({dodge:p()});
}

// The camera jolts up and down when the blade lands, and only then.
{
  const {p,ints,step,aim}=boot(),quake=()=>ints('knight_probe',29)[28];
  for(let i=0;i<900&&p()[3]===0;i++){
    const a=aim();step(a.distance>23?a.dir:0);
    if(p()[3]===0)assert.equal(quake(),0,'The camera is calm before the blade lands');
  }
  assert.equal(p()[3],1,'A slam was reached');
  const jolts=[quake()];
  for(let i=0;i<30;i++){step(0);jolts.push(quake());}
  assert.ok(Math.max(...jolts)>=4&&Math.min(...jolts)<=-4,`The slam jolts the camera both ways: ${jolts}`);
  assert.ok(jolts.slice(20).every(y=>y===0),`The jolt settles: ${jolts}`);
  results.push({quake:jolts});
}

// No body contact damage: standing still can only be hurt at the actual thunk.
{
  const {ints,p,step,aim}=boot();let cycles=0,old=-1;
  for(let i=0;i<1600&&cycles<3;i++){
    const k=p(),a=aim();step(a.distance>23?a.dir:0);
    const next=p();
    if(next[3]>cycles){cycles=next[3];assert.equal(next[27],50);}
    if(next[23]>=0)assert.equal(next[23],50,'Resting blade and body have no damage pulse');
    if(next[7]>=0&&old>=0)assert.ok(next[7]>=old,'No restart within a committed attack');
    old=next[7];assert.ok(ints('combat_probe',5)[4]>0);
  }
  assert.equal(cycles,3,'Three complete single-thunk cycles execute');
  results.push({passive:p()});
}

// Two independently streamed knights plus an ordinary enemy and hero effects.
{
  const {ints,p,step,aim}=boot(2,true);let peak=0;
  const ids=p().slice(24,26);assert.notEqual(ids[0],ids[1],'Knights have independent tile buffers');
  for(let i=0;i<600;i++){
    const a=aim();step((a.distance>21?a.dir:0)|(i%5===0?BTN.A:0));
    const k=p(),pal=ints('palette_probe',7);peak=Math.max(peak,k[5]);
    assert.equal(pal[6],0,'No animation frame stalls for lack of tiles');
    assert.equal(k[22],0,'No requested knight is skipped');
    assert.deepEqual(k.slice(24,26),ids,'Concurrent knight buffers stay allocated');
    if(ints('combat_probe',5)[4]<=0)break;
  }
  assert.equal(peak,2,'Both knights are live in the crowd');
  results.push({crowd:p()});
}
// The same encounter is reachable through the ordinary pause-menu Debug list.
{
  const {emu,p,step,idle}=boot();
  const press=b=>{step(b);step(b);idle(12);};
  press(BTN.START);for(let i=0;i<3;i++)press(BTN.DOWN);
  press(BTN.A);for(let i=0;i<5;i++)press(BTN.DOWN);
  const menu=readInts(emu,'menu_probe',11);
  assert.deepEqual(menu.slice(0,4),[2,3,1,5],'Fight Sir Scrape is selected in the pause Debug list');
  assert.equal(menu[4],1,'The encounter action is available outside boss rooms');
  saveScreenshot(emu,`${out}/debug-menu.png`,2);
  press(BTN.A);idle(90);assert.equal(p()[0],2,'Menu action replaces the fight with a fresh knight');
}

// The EWRAM-owned run state must release all resources on defeat and construct
// a fresh expedition when the player sets out again.
{
  const {emu,ints,p,step,idle,aim}=boot();
  for(let i=0;i<2300&&ints('combat_probe',5)[4]>0;i++){
    const a=aim();step(a.distance>23?a.dir:0);
  }
  assert.equal(ints('combat_probe',5)[4],0,'The passive player reaches a real defeat');
  idle(240);step(BTN.A);step(BTN.A);idle(240);
  step(BTN.SELECT);idle(20);
  assert.equal(ints('menu_probe',1)[0],1,'Returning from the result screen reaches camp');
  step(BTN.B);idle(20);step(BTN.START);
  for(let i=0;i<120;i++)step(i<60?BTN.L:0);
  assert.ok(ints('combat_probe',5)[4]>0,'A fresh run starts after the previous state was destroyed');
  assert.equal(p()[0],0,'Knight counters reset for the new expedition');
  step(BTN.R|BTN.L|BTN.B|BTN.DOWN);idle(100);
  assert.equal(p()[0],1,'Streaming buffers can be reused by the new expedition');
  results.push({scene_lifetime:'defeat -> result -> camp -> new run -> knight passed'});
}
fs.writeFileSync(`${out}/results.json`,JSON.stringify(results,null,2));
const captureCount=results.find(r=>r.hero===2).captures;
const gif=spawnSync('python',['-c',
  "from PIL import Image;from pathlib import Path;import sys;p=Path(sys.argv[1]);n=int(sys.argv[2]);f=[Image.open(p/('fight-'+str(i).zfill(3)+'.png')).convert('RGB') for i in range(n)];f[0].save(p/'sir-scrape-in-game.gif',save_all=True,append_images=f[1:]+[f[-1]],duration=([30,30,40]*((n+2)//3))[:n]+[600],loop=0,disposal=2)",out,String(captureCount)],{encoding:'utf8'});
assert.equal(gif.status,0,gif.stderr||'Portable knight GIF assembled');
console.log('Knight ROM: three warriors, armor shove/no HP loss, locked aim, single slam, exposed damage, full head-pop death, repeated cycles and two-knight memory passed.');
