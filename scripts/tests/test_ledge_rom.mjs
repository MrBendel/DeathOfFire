// Ledge help on real pit approaches, through buttons only: a dash that ends
// just over the near lip is carried back onto it, a dash that ends over the
// gap hangs for a moment, and a second dash in that moment carries the hero
// across instead of falling.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {spawnSync} from 'node:child_process';
import {loadRom,saveScreenshot,BTN, setOutToGlade } from '../../harness/node.mjs';
const emu=loadRom(),out='build/ledge-check';fs.mkdirSync(out,{recursive:true});
const routeResult=spawnSync('python',['scripts/tests/fall_routes.py'],{encoding:'utf8'});assert.equal(routeResult.status,0,routeResult.stderr);
const routes=JSON.parse(routeResult.stdout);
function ints(name,n){const b=emu.readBytes(emu.symbols.addr('dof::'+name),n*4),v=new DataView(b.buffer,b.byteOffset,b.byteLength);return Array.from({length:n},(_,i)=>v.getInt32(i*4,true))}
function step(buttons=0){emu.setButtons(buttons);emu.step();}
function tap(b){step(b);step();}
function pos(){const [x,y]=ints('motor_probe',2).map(v=>v/4096);return [x-y,(x+y)/2+8]}
const ledge=()=>{const [nudges,hangs,saves,state]=ints('ledge_probe',4);return {nudges,hangs,saves,state}};
const falls=()=>ints('fall_probe',1)[0];
function boot(){emu.reset();for(let i=0;i<330;i++)step(setOutToGlade(i));tap(BTN.SELECT);for(let i=0;i<120;i++)step();tap(BTN.R|BTN.SELECT);for(let i=0;i<100;i++)step();}
const OPPOSITE={[BTN.RIGHT]:BTN.LEFT,[BTN.DOWN]:BTN.UP,[BTN.UP|BTN.RIGHT]:BTN.DOWN|BTN.LEFT,[BTN.UP]:BTN.DOWN};
// Walk to a route's pit approach, then back off `back` frames.
function approach(name,dir,back){
 boot();let node=1;
 for(let i=0;i<3000&&node<routes[name].length;i++){
  const [x,y]=pos(),[tx,ty]=routes[name][node],dx=tx-x,dy=ty-y;
  if(Math.hypot(dx,dy)<3){node++;continue;}
  step((Math.abs(dx)>1.5?(dx>0?BTN.RIGHT:BTN.LEFT):0)|(Math.abs(dy)>1.5?(dy>0?BTN.DOWN:BTN.UP):0));
 }
 assert.equal(node,routes[name].length,`${name}: reached the pit approach`);
 for(let i=0;i<6;i++)step();
 for(let i=0;i<back;i++)step(OPPOSITE[dir]);
 for(let i=0;i<12;i++)step();
}
const results=[];
let sawHang=false,sawSave=false,sawNudge=false;
for(const [name,dir]of[['e',BTN.RIGHT],['s',BTN.DOWN],['n',BTN.UP],['ne',BTN.UP|BTN.RIGHT]]){
 // 1. One dash into the gap, then a second dash while hanging: across, no fall.
 approach(name,dir,0);
 for(let i=0;i<3;i++)step(dir|BTN.B);
 let hung=-1;
 for(let i=0;i<30&&hung<0;i++){step(dir);if(ledge().state===2)hung=i;}
 if(hung>=0){
  sawHang=true;
  assert.equal(falls(),0,`${name}: hanging is not falling`);
  if(!fs.existsSync(`${out}/hang.png`))saveScreenshot(emu,`${out}/hang.png`,3);
  for(let i=0;i<3;i++)step(dir|BTN.B);
  for(let i=0;i<60;i++)step(dir);
  const l=ledge();
  results.push({name,case:'second dash',hung,falls:falls(),...l});
  if(l.saves>0&&falls()===0)sawSave=true;
 }
 // 2. Start the dash further back so it only just clips the near lip:
 //    carried back onto the edge, no fall.
 for(const back of [4,6,8,10,12]){
  approach(name,dir,back);
  for(let i=0;i<3;i++)step(dir|BTN.B);
  for(let i=0;i<40;i++)step();
  const l=ledge();
  results.push({name,case:`back ${back}`,falls:falls(),...l});
  if(l.nudges>0&&l.hangs===0){
   assert.equal(falls(),0,`${name}: a nudged dash does not fall`);
   sawNudge=true;
   if(!fs.existsSync(`${out}/nudge.png`))saveScreenshot(emu,`${out}/nudge.png`,3);
   break;
  }
 }
}
fs.writeFileSync(`${out}/results.json`,JSON.stringify(results,null,2));
console.log(results.map(r=>JSON.stringify(r)).join('\n'));
assert.ok(sawHang,'A dash that ends over a gap hangs instead of falling at once');
assert.ok(sawSave,'A second dash while hanging carries the hero across');
assert.ok(sawNudge,'A dash that just clips the lip is carried back onto it');
console.log('ROM ledge: hang over a gap, second-dash save, and lip nudge passed on real pit approaches.');
