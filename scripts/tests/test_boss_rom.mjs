// Exercise the native boss through controls only; no RAM writes.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {loadRom,saveScreenshot,BTN} from '../../harness/node.mjs';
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
function boot(upgraded=false){e.reset();for(let i=0;i<300;i++)step(i===210?BTN.START:0);
 if(upgraded)for(let i=0;i<3;i++)reward();
 step(BTN.R|BTN.B|BTN.SELECT);step();for(let i=0;i<170;i++)step();saveScreenshot(e,`${out}/entrance.png`,3);assert.equal(ints('run_probe',2)[0],4);assert.equal(probe()[21],2);assert.equal(probe()[5],30)}
boot();let p,locked;
for(let i=0;i<450;i++){
 p=step();
 if(p[1]===1){if(p[2]===30)locked=p[8];assert.equal(p[8],locked,'Wind-up does not home');}
 if(p[15]===63&&p[12]===4)break;
}
assert.equal(p[13],63);assert.equal(p[14],63);assert.equal(p[15],63);assert.equal(p[12],4,'Only the active sweep damages a stationary hero');
const passive=p;
boot(true);let combat,sawDebris=false;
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
 if(b[4]<=0)btn=i%30===0?BTN.A:0;
 p=step(btn);
 if(p[26]>b[26]){
  assert.equal(b[1],2,'Debris is caused by a running impact');
  assert.ok([1,3,5].includes(p[1]),'Crash ends the run or starts the second wind-up');
 }
 assert.ok(p[29]<=24,'Debris remains inside the shared projectile budget');
 if(p[29]>0&&!sawDebris){saveScreenshot(e,`${out}/crash-debris.png`,3);sawDebris=true;}
 if(i===500)saveScreenshot(e,`${out}/fight.png`,3);
 if(p[22]){combat=p;break;}
}
if(!combat){saveScreenshot(e,`${out}/failed.png`,3);console.log('Boss/player at failure',probe(),ints('combat_probe',5));}
assert.ok(combat,'Defeated through normal controls after three room-equivalent boon picks');
assert.equal(combat[3],2);assert.ok(combat[24]>0,'Second phase chains charges');
assert.ok(combat[26]>0,'Charges end in debris crashes');
assert.ok(combat[27]>0&&combat[28]>0,'Both phases throw debris');
assert.equal(combat[27]%3,0,'Phase one releases three stones per crash');
assert.equal(combat[28]%5,0,'Phase two releases five stones per crash');
assert.equal(combat[17],63,'All six death poses play before removal');assert.equal(combat[21],0);
for(let i=0;i<10&&probe()[23]===0;i++)step();
assert.equal(probe()[23],1,'Defeat drops one rare reward');
assert.ok(ints('combat_probe',5)[4]>0,'Normal controls can win without taking fatal damage');
for(let i=0;i<700&&ints('run_probe',2)[0]!==5;i++)step(i%24===0?BTN.A:0);
assert.equal(ints('run_probe',2)[0],5,'First boss continues into Act II');
assert.equal(probe()[29],0,'Defeat removes every debris projectile');
boot(true);let wall;
for(let i=0;i<1800;i++){p=step(i<120?BTN.RIGHT:0);if(p[10]>0&&p[16]===63){wall=p;break;}}
assert.ok(wall,'A charge into the arena boundary plays every wall stagger pose');
fs.writeFileSync(`${out}/results.json`,JSON.stringify({passive,combat,wall,nextRoom:5},null,2));
console.log('ROM Thornhide: locked charges, crash-only three/five-stone debris fans, both phases, projectile budget and cleanup, complete poses, wall stagger, normal-control victory, reward and Act II continuation passed.');
