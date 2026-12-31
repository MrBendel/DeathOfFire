import assert from 'node:assert/strict';
import { BTN } from '../../harness/node.mjs';

export function readInts(emu,name,n) {
  const b=emu.readBytes(emu.symbols.addr('dof::'+name),n*4);
  const v=new DataView(b.buffer,b.byteOffset,b.byteLength);
  return Array.from({length:n},(_,i)=>v.getInt32(i*4,true));
}

export function selectCampHero(emu,id) {
  const step=b=>{emu.setButtons(b);emu.step();};
  const idle=n=>{for(let i=0;i<n;i++)step(0);};
  let roster=readInts(emu,'camp_roster_probe',23);
  if(roster[0]===id)return;
  const wx=roster[id===5?21:id===4?18:9+id]/4096,wy=roster[id===5?22:id===4?19:13+id]/4096;
  const target=[wx-wy,(wx+wy)/2+8];
  function position(){const p=readInts(emu,'motor_probe',2);return [(p[0]-p[1])/4096,(p[0]+p[1])/8192+8];}
  function move(x,y,approach=false) {
    for(let i=0;i<180;i++){
      if(approach&&readInts(emu,'camp_roster_probe',2)[1]===id){idle(3);return;}
      const p=position(),dx=x-p[0],dy=y-p[1];
      if(Math.hypot(dx,dy)<2.5){idle(4);return;}
      const b=(Math.abs(dx)>1.8?(dx>0?BTN.RIGHT:BTN.LEFT):0)|(Math.abs(dy)>1.8?(dy>0?BTN.DOWN:BTN.UP):0);
      step(b);
    }
    assert.fail(`Could not walk to camp waypoint ${x},${y}; at ${position()}`);
  }
  // Walk around the fire collider rather than cutting through the flames.
  move(position()[0],48);
  move(target[0]>0?52:-52,48);
  move(target[0]>0?52:-52,target[1]);
  move(target[0],target[1],true);
  assert.equal(readInts(emu,'camp_roster_probe',2)[1],id,'Approaching a seated hero offers that warrior');
  step(BTN.A);idle(15);
  assert.equal(readInts(emu,'camp_roster_probe',1)[0],id,'A transfers control');
  // The chosen warrior says a line in a portrait dialog: B skips it.
  step(BTN.B);idle(6);
}
