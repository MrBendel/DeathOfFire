// Actual ROM and controls; supported SRAM upgrades only, no runtime RAM writes.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {loadRom,BTN,saveScreenshot} from '../../harness/node.mjs';
import {readInts,selectCampHero} from './camp_hero_helpers.mjs';
const emu=loadRom(),out='build/tor-rom';fs.mkdirSync(out,{recursive:true});
const ints=(n,c)=>readInts(emu,n,c),probe=()=>ints('tor_art::probe',30);
const step=b=>{emu.setButtons(b||0);emu.step();return probe();};
const idle=n=>{for(let i=0;i<n;i++)step();};
emu.reset();idle(240);assert.ok(ints('camp_roster_probe',23)[2]&(1<<5));
const seats=new Set();for(let i=0;i<120;i++){step();seats.add(ints('camp_roster_probe',23)[20]);}
assert.equal(seats.size,4,'Tor eats stew at his seat');saveScreenshot(emu,`${out}/camp.png`,2);
selectCampHero(emu,5);assert.equal(ints('camp_roster_probe',4)[3],4);
const breathing=new Set();for(let i=0;i<60;i++){step();breathing.add(probe()[1]);}
assert.equal(breathing.size,2);
const save=emu.sram().slice();new DataView(save.buffer,save.byteOffset).setInt32(28,4,true);
emu.reset();emu.setSram(save);idle(240);assert.equal(ints('camp_roster_probe',1)[0],5);
step(BTN.START);for(let i=0;i<110;i++)step(i<60?BTN.L:0);
assert.equal(probe()[0],5);step(BTN.R|BTN.SELECT);idle(80);
for(let i=0;i<6;i++){step(BTN.SELECT);idle(35);}
for(let i=0;i<5;i++)step(BTN.RIGHT);idle(25);
const before=probe(),bodyId=before[20];let trails=0,fx=0,orbit=0,catchSeen=false;
for(let i=0;i<95;i++){
 const p=step([0,3,15,27].includes(i)?BTN.A:0);
 assert.equal(p[20],bodyId,'Body uploads keep one VRAM allocation');
 trails=Math.max(trails,p[15]);fx=Math.max(fx,p[16]);orbit+=p[14]&&p[4]<28?1:0;
 if(p[9]>before[9]){catchSeen=true;assert.equal(p[15],0,'Trail clears on catch');}
 assert.ok(p[15]<=3&&p[16]<=2,'Bounded optional visuals');
 if(i<84)saveScreenshot(emu,`${out}/combo-${String(i).padStart(3,'0')}.png`,2);
}
let p=probe();assert.equal(p[6]-before[6],3);assert.equal(p[7]-before[7],1);
assert.equal(p[8]-before[8],1);assert.equal(p[9]-before[9],1);assert.equal(p[21]-before[21],1,'Queued fourth press releases from third swipe');
assert.equal(trails,3);assert.equal(fx,2);assert.ok(catchSeen&&orbit>0);
idle(35);const three=probe();const thirdFrames=new Set();
for(let i=0;i<65;i++){p=step([0,3,15].includes(i)?BTN.A:0);if(p[3]===3)thirdFrames.add(p[1]);}
assert.equal(probe()[8],three[8],'Three presses retain the held axe');
assert.ok(thirdFrames.has(48)||thirdFrames.has(49),'Nonfinishing third cut has held-axe recovery');
idle(25);for(let i=0;i<45;i++)step([0,3,15].includes(i)?BTN.A:0);
const late=probe()[22];step(BTN.A);idle(70);assert.equal(probe()[22],late+1,'A late fourth press gets a deliberate launching stroke');
idle(30);const held=probe()[6];for(let i=0;i<60;i++)step(BTN.A);idle(30);
assert.equal(probe()[6],held+1,'Held A does not auto-combo');
step(BTN.A);idle(3);step(BTN.B);idle(10);assert.ok(probe()[23]>0);assert.equal(probe()[14],0);assert.equal(probe()[15],0);
for(const [button,lo,hi] of [[BTN.UP,10,15],[BTN.DOWN,16,21],[BTN.RIGHT,4,9]]){
 let seen=false;for(let i=0;i<15;i++){p=step(button);seen||=p[2]===1&&p[1]>=lo&&p[1]<=hi;}
 assert.ok(seen,'Dedicated directional run art');idle(5);
}
// Rear attacks include a rear release and catch, without a front-facing idle.
step(BTN.UP);idle(20);const rearFrames=new Set();
for(let i=0;i<90;i++){p=step([0,3,15,27].includes(i)?BTN.A:0);if(p[2]===2||p[2]===3)rearFrames.add(p[1]);}
assert.ok([...rearFrames].some(f=>f>=56&&f<62));assert.ok([...rearFrames].some(f=>f>=88&&f<96));
for(const buttons of [BTN.RIGHT,BTN.UP|BTN.RIGHT,BTN.UP,BTN.UP|BTN.LEFT,BTN.LEFT,BTN.DOWN|BTN.LEFT,BTN.DOWN,BTN.DOWN|BTN.RIGHT]){
 for(let i=0;i<2;i++)step(buttons);idle(25);const first=probe();let caught=false;
 for(let i=0;i<90;i++){
  p=step([0,3,15,27].includes(i)?BTN.A:0);caught||=p[9]>first[9];
  assert.equal(p[20],bodyId);assert.ok(p[15]<=3&&p[16]<=2);
 }
 assert.equal(probe()[8]-first[8],1,'Every facing launches one physical axe');assert.ok(caught,'Every facing catches');
}
step(BTN.R|BTN.L|BTN.B|BTN.DOWN);idle(90);
let normal=false,spin=false,blocked=false;
for(let i=0;i<1500;i++){
 const k=ints('knight_probe',28),m=ints('motor_probe',2),dx=(k[10]-m[0])/4096,dy=(k[11]-m[1])/4096;
 const sx=dx-dy,sy=(dx+dy)/2,distance=Math.hypot(sx,sy);
 const dir=(Math.abs(sx)>Math.abs(sy)*.35?(sx>0?BTN.RIGHT:BTN.LEFT):0)|
           (Math.abs(sy)>Math.abs(sx)*.35?(sy>0?BTN.DOWN:BTN.UP):0);
 const last=probe();step((distance>18||i%15===0?dir:0)|(i%5===0?BTN.A:0));p=probe();
 normal||=p[10]>last[10];spin||=p[11]>last[11];blocked||=p[12]>0;
 if(normal&&spin&&blocked)break;
 assert.ok(ints('combat_probe',5)[4]>0,'Tor survives the real encounter');
}
assert.ok(normal&&spin&&blocked,'Both normal and physical-axe hits damage an exposed knight, while armor blocks');
assert.ok(probe()[19]>=96,'Crowded effects preserve gameplay tiles');saveScreenshot(emu,`${out}/combat.png`,2);
step(BTN.R|BTN.L|BTN.B|BTN.DOWN|BTN.LEFT);idle(90);
for(let i=0;i<200;i++){p=step(i%4===0?BTN.A:0);assert.equal(p[20],bodyId);assert.ok(p[15]<=3&&p[16]<=2);}
step(BTN.SELECT);idle(30);assert.equal(probe()[14],0);assert.equal(probe()[15],0);assert.equal(probe()[16],0);
const combatResult=probe();
const vulnerable=save.slice();new DataView(vulnerable.buffer,vulnerable.byteOffset).setInt32(28,0,true);
emu.reset();emu.setSram(vulnerable);idle(240);step(BTN.START);for(let i=0;i<110;i++)step(i<60?BTN.L:0);
step(BTN.R|BTN.SELECT);idle(80);for(let i=0;i<6;i++){step(BTN.SELECT);idle(35);}
step(BTN.R|BTN.L|BTN.B|BTN.DOWN);idle(90);let defeated=false;const deathFrames=new Set();
for(let i=0;i<3600;i++){
 const k=ints('knight_probe',28),m=ints('motor_probe',2),dx=(k[10]-m[0])/4096,dy=(k[11]-m[1])/4096,sx=dx-dy,sy=(dx+dy)/2;
 const dir=(Math.abs(sx)>Math.abs(sy)*.35?(sx>0?BTN.RIGHT:BTN.LEFT):0)|(Math.abs(sy)>Math.abs(sx)*.35?(sy>0?BTN.DOWN:BTN.UP):0);
 step(!defeated&&Math.hypot(sx,sy)>23?dir:0);defeated||=ints('combat_probe',5)[4]===0;
 if(defeated&&probe()[2]===5)deathFrames.add(probe()[1]);
 if(deathFrames.has(29)){saveScreenshot(emu,`${out}/defeat.png`,2);break;}
}
assert.ok(defeated);assert.deepEqual([...deathFrames].filter(f=>f>=26),[26,27,28,29]);
assert.equal(probe()[14],0);assert.equal(probe()[15],0);assert.equal(probe()[16],0);idle(400);
fs.writeFileSync(`${out}/results.json`,JSON.stringify({seats:[...seats],breathing:[...breathing],trails,fx,bodyId,rearFrames:[...rearFrames],probe:combatResult,deathFrames:[...deathFrames]},null,2));
console.log('Tor ROM: camp/save, directional movement, three swipes, deliberate early/late throw, physical orbit/catch, bounded trail, real armor/damage and streamed-memory cleanup passed.');
