// Exercise the cosmetic streak through real kills, without changing game RAM.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {loadRom,saveScreenshot,BTN, setOutToGlade } from '../../harness/node.mjs';
const emu=loadRom();
const out='build/streak-check';fs.mkdirSync(out,{recursive:true});
function ints(name,n){const b=emu.readBytes(emu.symbols.addr('dof::'+name),n*4),v=new DataView(b.buffer,b.byteOffset,b.byteLength);return Array.from({length:n},(_,i)=>v.getInt32(i*4,true));}
const streak=()=>ints('kill_streak',4);
function step(buttons=0){emu.setButtons(buttons);emu.step();return streak();}
function toward(dx,dy){const sx=dx-dy,sy=(dx+dy)/2;return (Math.abs(sx)>Math.abs(sy)*.414?(sx>0?BTN.RIGHT:BTN.LEFT):0)|(Math.abs(sy)>Math.abs(sx)*.414?(sy>0?BTN.DOWN:BTN.UP):0);}
function fight(frame){
 const e=ints('enemy_probe',15),m=ints('motor_probe',2),p=ints('pressure_probe',15);
 if(e[14]<0)return p[12]>0?toward((p[13]-m[0])/4096,(p[14]-m[1])/4096):0;
 const dx=(e[12]-m[0])/4096,dy=(e[13]-m[1])/4096,d=Math.hypot(dx-dy,(dx+dy)/2);
 const b=toward(dx,dy),away=toward(-dx,-dy),phase=frame%40;
 if(d>60)return b|(frame%12===0?BTN.R:0);
 if(phase<4)return b|(phase===0?BTN.B:0);
 if(phase<16)return b|(phase%4===0?BTN.A:0);
 if(phase<20)return away|(phase===16?BTN.B:0);
 return away|(frame%12===0?BTN.R:0);
}
let kills,peak,first,pop,expired,hidden,old;
const hearts=()=>ints('combat_probe',5)[4];
// This simple fighter dodges badly, so it keeps save states: when it's hit, it
// goes back about a second and tries stepping or dashing each way until one works.
const WAYS=[BTN.UP,BTN.DOWN,BTN.LEFT,BTN.RIGHT,BTN.UP|BTN.LEFT,BTN.UP|BTN.RIGHT,BTN.DOWN|BTN.LEFT,BTN.DOWN|BTN.RIGHT];
const keep=()=>({state:emu.saveState(),vars:[kills,peak,first,pop,expired,hidden,old]});
const back=m=>{emu.loadState(m.state);[kills,peak,first,pop,expired,hidden,old]=m.vars;};
for(let go=0;go<6&&!(first&&pop&&hidden);go++){
emu.reset();for(let i=0;i<go*7;i++)step();for(let i=0;i<300;i++)step(setOutToGlade(i));
assert.deepEqual(streak(),[0,0,38,0]);
kills=peak=0;first=pop=expired=hidden=false;old=streak();
const tick=buttons=>{
 const s=step(buttons),deaths=ints('enemy_probe',8)[7];
 const newKills=deaths-kills;
 if(newKills>0){
  assert.equal(s[0],(old[1]>1?old[0]:0)+newKills,'Each actual enemy death increments exactly once');
  assert.ok(s[1]>=179&&s[1]<=180,'A kill refreshes the three-second window (one display-frame latency)');
  assert.ok(s[2]<=1,'A kill restarts the pop');
  if(s[0]===1){assert.equal(s[3],0,'A lone kill stays quiet');first=true;}
 }
 if(s[0]>=2&&s[2]>=2&&s[2]<38){
  assert.equal(s[3],String(s[0]).length+2,'Only the streak digits and X! are allocated');
  if(!pop&&s[2]===5){saveScreenshot(emu,`${out}/streak.png`,3);pop=true;}
 }else if((old[2]===38&&s[2]===38)||s[0]<2)assert.equal(s[3],0,'Expired pops release their sprites');
 if(old[2]===38&&s[2]===38&&newKills===0&&old[3]>0){assert.equal(s[3],0);hidden=true;}
 if(old[1]===1&&newKills===0){assert.equal(s[0],0);expired=true;}
 peak=Math.max(peak,s[0]);kills=deaths;old=s;
};
let marks=[],last=hearts();
for(let frame=0;frame<9000&&!(first&&pop&&hidden);frame++){
 if(frame%15===0||!marks.length){marks.push({frame,...keep()});if(marks.length>5)marks.shift();}
 tick(fight(frame));
 if(hearts()<last){
  const mark=marks[0],frames=frame-mark.frame+13;let safe=false;
  for(const wait of [0,15,28])for(const dash of [true,false])for(const way of WAYS){
   if(safe)break;
   back(mark);safe=true;
   for(let n=0;n<frames&&safe;n++){tick(n<wait?0:way|(dash&&(n-wait)%22===0?BTN.B:0));safe=hearts()>=last;}
  }
  frame=mark.frame+frames;marks=[];
 }
 last=hearts();
 if(last<=0)break;
}
}
assert.ok(hearts()>0,'Fighter stays alive');
assert.ok(first&&pop&&hidden,'Single kills, multi-kill lettering, and brief lifetime are exercised');
// Clear remaining foes with the existing playtest chord, then observe idle expiry.
step(BTN.R|BTN.SELECT);step();
for(let i=0;i<181;i++)step();
assert.deepEqual(streak(),[0,0,38,0],'The streak expires and leaves no UI behind');
step(BTN.SELECT);step();assert.deepEqual(streak(),[0,0,38,0],'Changing rooms resets the streak');
fs.writeFileSync(`${out}/results.json`,JSON.stringify({kills,peak,first,pop,hidden,expired},null,2));
console.log(`ROM kill streak: ${kills} real kills, peak ${peak}X!, quiet first kill, bounce/pop, expiry and room reset passed.`);
