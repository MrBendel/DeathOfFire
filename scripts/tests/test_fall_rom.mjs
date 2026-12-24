// Trigger genuine pit landings through buttons; no debug fall or RAM writes.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {spawnSync} from 'node:child_process';
import {loadRom,saveScreenshot,BTN, setOutToGlade } from '../../harness/node.mjs';
const emu=loadRom(),out='build/fall-art/rom-check';fs.mkdirSync(out,{recursive:true});
const routeResult=spawnSync('python',['scripts/tests/fall_routes.py'],{encoding:'utf8'});assert.equal(routeResult.status,0,routeResult.stderr);
const routes=JSON.parse(routeResult.stdout);
function ints(name,n){const b=emu.readBytes(emu.symbols.addr('dof::'+name),n*4),v=new DataView(b.buffer,b.byteOffset,b.byteLength);return Array.from({length:n},(_,i)=>v.getInt32(i*4,true))}
function step(buttons=0){emu.setButtons(buttons);emu.step();return ints('fall_anim_probe',6)}
function tap(b){step(b);step();}
function pos(){const [x,y]=ints('motor_probe',2).map(v=>v/4096);return [x-y,(x+y)/2+8]}
function boot(){emu.reset();for(let i=0;i<330;i++)step(setOutToGlade(i));tap(BTN.SELECT);for(let i=0;i<120;i++)step();tap(BTN.R|BTN.SELECT);for(let i=0;i<100;i++)step();}
const results=[];
for(const [name,view,buttons]of[['e',0,BTN.RIGHT],['s',1,BTN.DOWN],['ne',2,BTN.UP|BTN.RIGHT],['n',3,BTN.UP]]){
 boot();let node=1;
 for(let i=0;i<3000&&node<routes[name].length;i++){
  const [x,y]=pos(),[tx,ty]=routes[name][node],dx=tx-x,dy=ty-y;
  if(Math.hypot(dx,dy)<3){node++;continue;}
  step((Math.abs(dx)>1.5?(dx>0?BTN.RIGHT:BTN.LEFT):0)|(Math.abs(dy)>1.5?(dy>0?BTN.DOWN:BTN.UP):0));
 }
 assert.equal(node,routes[name].length,`${name}: reached the pit approach`);
 for(let i=0;i<6;i++)step();
 // A live chain should disappear cleanly when a dash ends over the pit.
 tap(BTN.R);for(let i=0;i<10;i++)step();
 assert.ok(ints('throw_probe',4)[3]>0,'A real knife throw is active before the fall');
 const hp=ints('combat_probe',5)[4],before=pos();
 for(let i=0;i<3;i++)step(buttons|BTN.B);
 let seen=[];
 for(let i=0;i<100;i++){
  const p=step();
  if(p[0]>=0){seen.push(p);if([4,12,20].includes(p[0]))saveScreenshot(emu,`${out}/${name}-${p[0]}.png`,3);}
  if(seen.length&&p[0]<0)break;
 }
 if(!seen.length){saveScreenshot(emu,`${out}/failed-${name}.png`,3);console.log({name,before,after:pos(),falls:ints('fall_probe',1),motor:ints('motor_probe',6),hp});}
 assert.ok(seen.length,`${name}: real pit landing starts a fall`);
 assert.deepEqual(seen.map(p=>p[0]),Array.from({length:30},(_,i)=>i),'All thirty fall ticks play once');
 assert.ok(seen.every(p=>p[1]===view),`${name}: correct drawn direction`);
 assert.deepEqual([...new Set(seen.map(p=>p[2]))],[0,1,2,3,4,5],'All six authored poses play');
 assert.ok(seen.every(p=>p[4]===Number(p[0]<24)),'Single disappearance; no flicker');
 assert.ok(seen.every(p=>p[5]===0),'No floating ground shadow');
 for(let i=0;i<6;i++)step();
 saveScreenshot(emu,`${out}/recovered-${name}.png`,3);
 assert.equal(ints('combat_probe',5)[4],hp-1,'Exactly one HP lost on recovery');
 assert.equal(ints('fall_probe',1)[0],1,'Fall completes exactly once');
 assert.equal(ints('throw_probe',22)[0],0,'Returning knife is cancelled');
 const recovered=pos();assert.ok(Math.hypot(recovered[0]-before[0],recovered[1]-before[1])<10,'Returns to last safe ground');
 assert.equal(ints('fall_anim_probe',6)[5],1,'Ground shadow is restored');
 for(let i=0;i<60;i++)assert.equal(step()[0],-1,'Recovery does not start another fall');
 assert.equal(ints('fall_probe',1)[0],1,'No repeated pit damage after recovery');
 results.push({name,view,ticks:seen.map(p=>p[0]),hpBefore:hp,hpAfter:hp-1});
}
fs.writeFileSync(`${out}/results.json`,JSON.stringify(results,null,2));
console.log('ROM fall: four genuine pit approaches, six poses, single disappearance, shadow and chain cleanup, one damage, safe recovery passed.');
