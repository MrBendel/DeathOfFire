// Real ROM, controls and supported SRAM upgrades; no runtime memory writes.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {loadRom,BTN,saveScreenshot} from '../../harness/node.mjs';
import {readInts,selectCampHero} from './camp_hero_helpers.mjs';
const emu=loadRom(),out='build/wren-rom';fs.mkdirSync(out,{recursive:true});
const ints=(name,n)=>readInts(emu,name,n),p=()=>ints('wren_art::probe',21);
const step=b=>{emu.setButtons(b||0);emu.step();return p();};
const idle=n=>{for(let i=0;i<n;i++)step();};
emu.reset();idle(240);
assert.equal(ints('camp_roster_probe',20)[2],(1<<2)|(1<<3)|(1<<4)|(1<<5));
const campFrames=new Set();for(let i=0;i<130;i++){step();campFrames.add(ints('camp_roster_probe',20)[17]);}
assert.equal(campFrames.size,6,'Wren braids cord at the campfire');
saveScreenshot(emu,`${out}/camp.png`,2);
selectCampHero(emu,4);
assert.equal(ints('camp_roster_probe',4)[3],4,'Four inactive warriors remain seated');
const idleFrames=new Set();for(let i=0;i<60;i++){step();idleFrames.add(p()[1]);}
assert.equal(idleFrames.size,2,'Standing idle breathes');
const save=emu.sram().slice();new DataView(save.buffer,save.byteOffset).setInt32(28,4,true);
emu.reset();emu.setSram(save);idle(240);
assert.equal(ints('camp_roster_probe',1)[0],4,'Selection survives boot');
step(BTN.START);for(let i=0;i<110;i++)step(i<60?BTN.L:0);
assert.equal(p()[0],4);
step(BTN.R|BTN.SELECT);idle(80);
for(let i=0;i<6;i++){step(BTN.SELECT);idle(35);}
for(let i=0;i<6;i++)step(BTN.RIGHT);idle(20);
const before=p();let maxLift=0,parts=0;
for(let i=0;i<85;i++){
 const v=step([0,3,15,27].includes(i)?BTN.A:0);
 maxLift=Math.max(maxLift,v[3]);parts=Math.max(parts,v[15]);
 assert.ok(v[6]<=12&&v[15]<=2,'Bounded arrow and decorative sprite pools');
 if(i<65)saveScreenshot(emu,`${out}/combo-${String(i).padStart(3,'0')}.png`,2);
}
assert.equal(p()[8]-before[8],3,'Three singles');
assert.equal(p()[9]-before[9],1,'Fourth buffered press fans');
assert.equal(p()[10]-before[10],8,'Exactly 1+1+1+5 physical arrows');
assert.equal(maxLift,8,'Fan jumps at its release apex');assert.equal(parts,2,'Green flashes render');
idle(25);const held=p()[8];for(let i=0;i<50;i++)step(BTN.A);idle(30);
assert.equal(p()[8]-held,1,'Holding A does not auto-combo');
const start=ints('motor_probe',2);step(BTN.A);
for(let i=0;i<8;i++)step(BTN.LEFT);
assert.notDeepEqual(ints('motor_probe',2),start,'Movement stays available while shooting');
step(BTN.B);idle(4);assert.ok(p()[19]>0,'Dash cancels the draw');idle(30);
for(const [button,lo,hi] of [[BTN.UP,8,13],[BTN.DOWN,16,21],[BTN.RIGHT,2,7]]){
 let seen=false;for(let i=0;i<14;i++){const v=step(button);seen||=v[2]===1&&v[1]>=lo&&v[1]<=hi;}
 assert.ok(seen,'Directional running uses Wren artwork');idle(5);
}
// Put a live opponent on the clear test floor and fight using only controls.
step(BTN.R|BTN.L|BTN.B|BTN.DOWN);idle(90);
let blocked=false,damaged=false;
for(let i=0;i<1300;i++){
 const k=ints('knight_probe',28),m=ints('motor_probe',2),dx=(k[10]-m[0])/4096,dy=(k[11]-m[1])/4096;
 const sx=dx-dy,sy=(dx+dy)/2,distance=Math.hypot(sx,sy);
 const dir=(Math.abs(sx)>Math.abs(sy)*.35?(sx>0?BTN.RIGHT:BTN.LEFT):0)|
           (Math.abs(sy)>Math.abs(sx)*.35?(sy>0?BTN.DOWN:BTN.UP):0);
 step((distance>24||i%16===0?dir:0)|(i%5===0?BTN.A:0));
 blocked||=p()[14]>0;damaged||=p()[11]>0;
 if(blocked&&damaged)break;
 assert.ok(ints('combat_probe',5)[4]>0,'Wren survives the test encounter');
}
assert.ok(blocked,'Knight armor blocks real arrows');assert.ok(damaged,'Exposed knight takes arrow damage');
assert.equal(p()[20],1,'Unupgraded arrow deals half the baseline melee damage');
assert.ok(p()[12]>0,'Sibling fan arrows are consumed without repeating victim damage or armor reactions');
assert.ok(p()[18]>=96,'Sprite memory reserve remains available');
saveScreenshot(emu,`${out}/combat.png`,2);
// Stress live arrows and decorative frame changes beside two large enemies.
step(BTN.R|BTN.L|BTN.B|BTN.DOWN|BTN.LEFT);idle(90);
for(let i=0;i<240;i++){
 const v=step(i%4===0?BTN.A:0);
 assert.ok(v[6]<=12&&v[15]<=2);
 assert.ok(v[17]>=96,'Crowd keeps the gameplay reserve');
}
step(BTN.R|BTN.SELECT);idle(80);
for(let i=0;i<130;i++)step(BTN.LEFT);
idle(20);const wallHits=p()[13];step(BTN.A);idle(30);
assert.ok(p()[13]>wallHits,'Wall stops arrows');
for(let i=0;i<3;i++)step(BTN.RIGHT);idle(20);step(BTN.A);idle(8);
step(BTN.SELECT);idle(25);
assert.equal(p()[6],0,'Room change clears airborne arrows');
assert.equal(p()[15],0,'Room change clears green flashes');
const combatResult=p();
// A real defeat exercises the new body poses and releases every bow handle.
const vulnerable=save.slice();new DataView(vulnerable.buffer,vulnerable.byteOffset).setInt32(28,0,true);
emu.reset();emu.setSram(vulnerable);idle(240);
step(BTN.START);for(let i=0;i<110;i++)step(i<60?BTN.L:0);
step(BTN.R|BTN.SELECT);idle(80);
for(let i=0;i<6;i++){step(BTN.SELECT);idle(35);}
step(BTN.R|BTN.L|BTN.B|BTN.DOWN);idle(90);
const deathFrames=new Set();let defeated=false;
for(let i=0;i<1900;i++){
 const k=ints('knight_probe',28),m=ints('motor_probe',2),dx=(k[10]-m[0])/4096,dy=(k[11]-m[1])/4096;
 const sx=dx-dy,sy=(dx+dy)/2;
 const dir=(Math.abs(sx)>Math.abs(sy)*.35?(sx>0?BTN.RIGHT:BTN.LEFT):0)|
           (Math.abs(sy)>Math.abs(sx)*.35?(sy>0?BTN.DOWN:BTN.UP):0);
 step(!defeated&&Math.hypot(sx,sy)>23?dir:0);
 defeated||=ints('combat_probe',5)[4]===0;
 if(defeated&&p()[2]===5)deathFrames.add(p()[1]);
 if(deathFrames.has(27)){saveScreenshot(emu,`${out}/defeat.png`,2);break;}
}
assert.ok(defeated,'An ordinary enemy can defeat Wren');
assert.deepEqual([...deathFrames].filter(f=>f>=24),[24,25,26,27],'All four original defeat drawings render');
assert.equal(p()[6],0);assert.equal(p()[15],0);
idle(400);
fs.writeFileSync(`${out}/results.json`,JSON.stringify({campFrames:[...campFrames],idleFrames:[...idleFrames],maxLift,parts,probe:combatResult,deathFrames:[...deathFrames]},null,2));
console.log('Wren ROM: camp/save, idle/run, buffered 3+fan jump, movement/dash cancel, armor/damage/dedup, walls/crowd memory, room cleanup and all defeat poses passed.');
