// Exercise the native boss through controls only; no RAM writes.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {loadRom,saveScreenshot,BTN, setOutToGlade } from '../../harness/node.mjs';
const e=loadRom(),out='build/boss-art/thornhide/rom-check';fs.mkdirSync(out,{recursive:true});
function ints(name,n){const b=e.readBytes(e.symbols.addr('dof::'+name),n*4),v=new DataView(b.buffer,b.byteOffset,b.byteLength);return Array.from({length:n},(_,i)=>v.getInt32(i*4,true))}
function probe(){return ints('boss_probe',31)}
function step(b=0){e.setButtons(b);e.step();return probe()}
function reward(){
 step(BTN.L);let c;
 for(let i=0;i<100;i++){c=ints('combat_probe',18);if(c[14]>0)break;step();}
 assert.ok(c[14]>0);const ids=c.slice(15,15+c[14]);
 const target=ids.includes(2)?ids.indexOf(2):ids.includes(0)?ids.indexOf(0):Math.floor(ids.length/2);
 let selected=Math.floor(ids.length/2);for(let i=0;i<20;i++)step();
 while(selected!==target){step(selected<target?BTN.RIGHT:BTN.LEFT);step();selected+=selected<target?1:-1;}
 step(BTN.A);for(let i=0;i<100;i++){step();if(ints('combat_probe',18)[14]===0)break;}step();
}
function boot(upgraded=false,wait=0){e.reset();for(let i=0;i<300;i++)step(setOutToGlade(i));for(let i=0;i<wait;i++)step();
 if(upgraded)for(let i=0;i<3;i++)reward();
 step(BTN.R|BTN.B|BTN.SELECT);step();for(let i=0;i<210;i++)step();saveScreenshot(e,`${out}/entrance.png`,3);assert.equal(ints('run_probe',2)[0],4);assert.equal(probe()[21],2);assert.equal(probe()[5],30)}
// The hero starts far across the arena, so Thornhide opens with a charge that
// stops short of a hero who stands still. While it brakes, the hero walks up
// and stands next to it, which draws a sweep.
boot();let p,locked;
for(let i=0;i<450;i++){
 p=step();
 if(p[1]===1){if(locked===undefined)locked=p[8];assert.equal(p[8],locked,'Wind-up does not home');}else if(p[1]!==1&&locked!==undefined&&p[1]!==2)locked=undefined;
 if(p[1]===3)break;
}
assert.equal(p[1],3,'The opening charge ends in a brake');
assert.equal(p[14],63,'The charge plays every pose');assert.equal(p[12],-1,'A charge that stops short does no damage');
for(let i=0;i<450;i++){
 const m=ints('motor_probe',2),dx=(p[6]-m[0])/4096,dy=(p[7]-m[1])/4096,sx=dx-dy,sy=(dx+dy)/2;
 let btn=0;
 if(p[11]===0&&Math.hypot(dx,dy)>26){
  btn|=Math.abs(sx)>Math.abs(sy)*.414?(sx>0?BTN.RIGHT:BTN.LEFT):0;
  btn|=Math.abs(sy)>Math.abs(sx)*.414?(sy>0?BTN.DOWN:BTN.UP):0;
 }
 p=step(btn);
 if(p[12]>=0&&p[12]!==4)break;
 if(p[15]===63&&p[12]===4)break;
}
assert.equal(p[13],63);assert.equal(p[15],63,'The sweep plays every pose');assert.equal(p[12],4,'Only the sweep damages a hero standing next to Thornhide');
const passive=p;
// This simple fighter wins about one time in five, in any arena, so it gets
// a few goes, each from another moment and so in another arena.
let combat,won,sawDebris=false,sawRing=false,sawThorns=false,chained=0,one=0,two=0,maxThorns=0,roarHp;
for(let go=0;go<24&&!(won&&chained&&one&&two&&maxThorns===3);go++){
boot(true,go*20);roarHp=-1;
for(let i=0;i<5000;i++){
 const b=probe(),m=ints('motor_probe',2),dx=(b[6]-m[0])/4096,dy=(b[7]-m[1])/4096,sx=dx-dy,sy=(dx+dy)/2,d=Math.hypot(sx,sy);
 let x=sx,y=sy,btn=0;
 if(b[1]===1||b[1]===2){x=-sy;y=sx;if(b[2]<14||b[1]===2)btn|=i%28===0?BTN.B:0;}
 else if((b[1]===3||b[1]===5)&&b[2]>16){x=-sy;y=sx;}
 else if(d<65){x=-sx;y=-sy;}
 const ax=Math.abs(x)>Math.abs(y)*.6?Math.sign(x):0,ay=Math.abs(y)>Math.abs(x)*.3?Math.sign(y):0;
 btn|=(ax>0?BTN.RIGHT:ax<0?BTN.LEFT:0)|(ay>0?BTN.DOWN:ay<0?BTN.UP:0);
 if(i%28===0)btn=(Math.abs(sx)>Math.abs(sy)*.414?(sx>0?BTN.RIGHT:BTN.LEFT):0)|(Math.abs(sy)>Math.abs(sx)*.414?(sy>0?BTN.DOWN:BTN.UP):0)|BTN.R;
 if(i%42===21)btn|=BTN.B;
 // The stomp ring opens a gap where the hero stands: hold still in it.
 if(b[1]===7&&b[2]<30)btn=0;
 if(b[4]<=0)btn=i%30===0?BTN.A:0;
 p=step(btn);
 if(p[26]>b[26]){
  assert.equal(b[1],2,'Debris is caused by a running impact');
  // The debris count is live, but the probe's state and timer are written
  // earlier in the frame: a charge that ends on its timer still reads as
  // charging (timer 1) for that frame. Look one frame on.
  const after=p[1]===2&&p[2]<=1?step(0)[1]:p[1];
  assert.ok([1,3,5].includes(after),'Crash ends the run or starts the second wind-up');
 }
 assert.ok(p[29]<=24,'Debris remains inside the shared projectile budget');
 if(p[29]>0&&!sawDebris){saveScreenshot(e,`${out}/crash-debris.png`,3);sawDebris=true;}
 {const x=ints('boss_probe',36);
  if(x[33]>maxThorns)maxThorns=x[33];
  if(p[1]===8&&roarHp<0)roarHp=p[4];
  if(p[1]===8)assert.equal(p[4],roarHp,'Thornhide cannot be hurt while it roars');
  if(p[1]===7&&p[2]===14&&!sawRing){saveScreenshot(e,`${out}/stomp-ring.png`,3);sawRing=true;}
  if(x[33]>0&&!sawThorns){saveScreenshot(e,`${out}/roar-thorns.png`,3);sawThorns=true;}}
 if(i===500)saveScreenshot(e,`${out}/fight.png`,3);
 chained=Math.max(chained,p[24]);one=Math.max(one,p[27]);two=Math.max(two,p[28]);          // which attacks it picks varies from go to go
 if(p[22]){if(!won){combat=p;won=e.saveState();}break;}
 if(ints('combat_probe',5)[4]<=0)break;
}
}
if(!combat){saveScreenshot(e,`${out}/failed.png`,3);console.log('Boss/player at failure',probe(),ints('combat_probe',5));}
assert.ok(combat,'Defeated through normal controls after three room-equivalent boon picks');
e.loadState(won);          // on from the first win; later goes only added attacks not seen in it
assert.equal(combat[3],2);assert.ok(chained>0,'Second phase chains charges');
assert.ok(combat[26]>0,'Charges end in debris crashes');
assert.ok(one>0&&two>0,'Both phases throw debris');
assert.equal(combat[27]%3,0,'Phase one releases three stones per crash');
assert.equal(combat[28]%5,0,'Phase two releases five stones per crash');
{const x=ints('boss_probe',36);
 assert.ok(x[31]>0,'Thornhide stomps out rings of thorns');
 assert.equal(x[32],1,'Thornhide roars once, at half health');
 assert.equal(maxThorns,3,'The roar grows three thorn patches');
 assert.ok(x[34]===0||x[34]===2,'The roar summons a pair of Bramblebeaks when there is room');}
assert.equal(combat[17],63,'All six death poses play before removal');assert.equal(combat[21],0);
for(let i=0;i<10&&probe()[23]===0;i++)step();
assert.equal(probe()[23],1,'Defeat drops one rare reward');
assert.ok(ints('combat_probe',5)[4]>0,'Normal controls can win without taking fatal damage');
for(let i=0;i<700&&ints('run_probe',2)[0]!==5;i++)step(i%24===0?BTN.A:0);
assert.equal(ints('run_probe',2)[0],5,'First boss continues into Act II');
assert.equal(probe()[29],0,'Defeat removes every debris projectile');
assert.equal(ints('boss_probe',36)[33],0,'Leaving the arena clears the thorns');
// Charges cover about 115 world units and the arena is wider than that, so
// the hero keeps their back to the east wall: they slide up it away from
// Thornhide and step aside on a wind-up, and the charge runs on into the wall.
boot(true);let wall;p=probe();
for(let i=0;i<1800;i++){
 const m=ints('motor_probe',2),d=Math.hypot((p[6]-m[0])/4096,(p[7]-m[1])/4096);
 let btn=BTN.RIGHT;
 if(i>=120){
  if((p[1]===1&&p[2]<8)||(p[1]===2&&d<70))btn=BTN.UP|(i%20===0?BTN.B:0);
  else if([0,3,4,5].includes(p[1])&&d<70)btn=BTN.UP;
 }
 p=step(btn);
 if(p[10]>0&&p[16]===63){wall=p;break;}
}
assert.ok(wall,'A charge into the arena boundary plays every wall stagger pose');
fs.writeFileSync(`${out}/results.json`,JSON.stringify({passive,combat,wall,nextRoom:5},null,2));
console.log('ROM Thornhide: stomp rings, half-health roar with thorns and adds, locked charges, crash-only three/five-stone debris fans, both phases, projectile budget and cleanup, complete poses, wall stagger, normal-control victory, reward and Act II continuation passed.');
