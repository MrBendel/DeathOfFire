// Earn both upgrades through the live reward UI, without editing game RAM.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {loadRom,saveScreenshot,BTN, setOutToGlade } from '../../harness/node.mjs';
const emu=loadRom(),address=emu.symbols.addr('dof::combat_probe');
function probe(){const b=emu.readBytes(address,72),v=new DataView(b.buffer,b.byteOffset,b.byteLength);return Array.from({length:18},(_,i)=>v.getInt32(i*4,true))}
function step(buttons=0){emu.setButtons(buttons);emu.step();return probe()}
function boot(){emu.reset();for(let i=0;i<300;i++)step(setOutToGlade(i))}
const out='build/combat-check/tiers';fs.mkdirSync(out,{recursive:true});
function swing(tier){
 for(let i=0;i<28;i++)step();
 for(let i=0;i<3;i++)step(BTN.RIGHT);step();
 let peak;
 for(let i=0;i<28;i++){const p=step(i===0?BTN.A:0);if(p[0]===9){peak=p;saveScreenshot(emu,`${out}/${tier}.png`,3)}}
 assert.ok(peak,'Full swing reached its peak');
 assert.equal(peak[11],tier);assert.equal(peak[8],[80,120,165][tier]);
 assert.equal(peak[12],[38,58,79][tier]);assert.equal(peak[13],[26,38,53][tier]);
 return {tier,scale:peak[8],reach:peak[12],halfWidth:peak[13]};
}
function reward(cap=false){
 step(BTN.L);let p;
 for(let i=0;i<100;i++){p=step();if(p[14]>0)break;}
 assert.ok(p[14]>0,'Reward menu opens');
 const ids=p.slice(15,15+p[14]);
 if(cap)assert.ok(!ids.includes(4),'Maxed Wide Arc is excluded from rewards and Stoke');
 const wanted=ids.indexOf(4),selected=Math.floor(ids.length/2);
 const safety=ids.includes(2)?ids.indexOf(2):ids.includes(5)?ids.indexOf(5):selected;
 const target=wanted<0?safety:wanted;
 for(let i=0;i<20;i++)step();
 for(let i=selected;i!==target;i+=i<target?1:-1){step(i<target?BTN.RIGHT:BTN.LEFT);step();}
 for(let i=0;i<3;i++)step();
 if(wanted>=0)saveScreenshot(emu,`${out}/upgrade-${p[11]+1}.png`,3);
 step(BTN.A);
 for(let i=0;i<100;i++){p=step();if(p[14]===0)break;}
 assert.equal(p[14],0,'Selected reward is acquired');
 step();return wanted>=0;
}
boot();assert.equal(probe()[11],0);const results=[swing(0)];
let prior=0;
for(let pick=0;pick<50&&prior<2;pick++){
 const tookWideArc=reward(),level=probe()[11];
 assert.equal(level,prior+(tookWideArc?1:0),'Each Wide Arc pick advances exactly one tier');
 if(level!==prior){results.push(swing(level));prior=level;}
}
assert.equal(prior,2,'Both size upgrades can be earned');
for(let i=0;i<8;i++)reward(true);
assert.equal(probe()[11],2);assert.equal(probe()[8],165,'Large is the hard size cap');
boot();assert.equal(probe()[11],0);assert.equal(probe()[8],80,'New runs start Small');
fs.writeFileSync(`${out}/results.json`,JSON.stringify(results,null,2));
console.log('ROM slash tiers: Small start, two earned Wide Arc picks, matched visual/hit dimensions, Large cap, and fresh-run reset passed.');
