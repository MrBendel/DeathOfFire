// Experimental card-fed progression; no XP wallet, ROM or SRAM access.
export const TIERS=['Common','Uncommon','Rare','Epic','Ultra-rare'];
export const COLORS=['#b8b8b0','#90c878','#70b8e0','#c088d8','#f0c858'];
export const MAX_LEVEL=12;
export const FEED_VALUE=[20,40,75,120,200];
export const CARDS=[
 ['Swift Feet','Swift','run speed',3,1.5],['Quick Dash','Dash','dash speed',5,2],
 ['Long Dash','Reach','dash length',8,2],['Quick Breath','Breath','recharge',8,2],
 ['Sharp Edge','Edge','damage',5,2],['Keen Eye','Eye','critical',3,1.5],
 ['Thick Hide','Hide','max health',10,3],['Iron Skin','Iron','defense',4,1.5],
 ['Sure Throw','Knife','knife damage',25,5],['Ember Sense','Ember','Embers',5,2],
];
const MILESTONES=[
 [[5,'Dash recharge +5%','recharge'],[9,'Dodge +3%','dodge']],
 [[5,'Afterimage','image'],[9,'Dash guard','guard']],
 [[5,'Pierce 1 enemy','pierce'],[9,'Dash guard','guard']],
 [[5,'Extra dash charge','charge'],[9,'Kill: recharge +5%','recharge']],
 [[5,'Critical +3%','critical'],[9,'Cleave arc +10%','cleave']],
 [[5,'Crit damage +10%','critical'],[9,'Low-health crits','execute']],
 [[5,'Room heal: 1 HP','heal'],[9,'Defense +3%','defense']],
 [[5,'Dodge +3%','dodge'],[9,'Dodge +6%','dodge']],
 [[5,'Return hit +10%','return'],[9,'Pierce 1 enemy','pierce']],
 [[5,'Pickup reach +20%','reach'],[9,'Heal on collection','heal']],
];
const RARITY_TRAITS=[
 ['Dash cooldown -5%','On kill: haste','Dash trail'],['Dash distance +5%','Brief decoy','Dash guard'],
 ['Dash damage +5%','Piercing dash','Longer trail'],['Recharge on pickup','On kill: recharge','Reserve charge'],
 ['Crit damage +5%','Bleed on hit','Finisher reach +5%'],['Crit damage +8%','Mark on critical','Execute window'],
 ['Healing received +5%','Thorns: 2','First-hit guard'],['Max health +5%','Thorns: 2','First-hit guard'],
 ['Knife reach +5%','Recall speed +10%','Ricochet: 1'],['Pickup reach +10%','Drop luck +5%','Ember magnet'],
];
const clone=value=>structuredClone(value);
export const name=c=>c.fusion==='bladesong'?'Bladesong':CARDS[c.kind][0];
export const short=c=>c.fusion?'Blade':CARDS[c.kind][1];
export const cost=level=>20+level*10;
export const effect=c=>Number((CARDS[c.kind][3]+CARDS[c.kind][4]*(c.level-1)).toFixed(1));
export function initialState(){
 const rows=[[4,0,6,15,6],[4,2,1,0,2],[7,0,4,50,4],[7,2,1,0,2],[5,1,5,0,3],[0,0,2,5,4],[1,1,2,0,3],[2,2,2,0,2],[3,0,1,0,3],[6,0,3,0,3],[8,3,1,0,2],[9,0,2,0,4]];
 return {version:3,gems:0,runs:0,crafted:0,cards:rows.map(([kind,tier,level,growth,count],i)=>({id:'sample-'+i,kind,tier,level,growth,count,awakened:level>=5?5:0}))};
}
export function validState(s){
 return s?.version===3&&Number.isSafeInteger(s.gems)&&s.gems>=0&&Number.isInteger(s.runs)&&s.runs>=0&&Number.isInteger(s.crafted)&&s.crafted>=0&&Array.isArray(s.cards)&&s.cards.length>0&&new Set(s.cards.map(c=>c?.id)).size===s.cards.length&&s.cards.every(c=>c&&typeof c.id==='string'&&Number.isInteger(c.kind)&&c.kind>=0&&c.kind<CARDS.length&&Number.isInteger(c.tier)&&c.tier>=0&&c.tier<5&&[0,5,9].includes(c.awakened)&&c.awakened<=c.level&&Number.isInteger(c.level)&&c.level>=1&&c.level<=MAX_LEVEL&&Number.isInteger(c.count)&&c.count>=0&&Number.isFinite(c.growth)&&c.growth>=0&&(c.level===MAX_LEVEL?c.growth===0:c.growth<cost(c.level))&&(!c.fusion||c.fusion==='bladesong'&&c.kind===4&&c.tier===4));
}
export function milestones(c){return MILESTONES[c.kind].map(([level,text,slot])=>({level,text,slot,unlocked:c.awakened>=level}));}
export function attributes(c){
 const rarity=c.fusion?['Critical hits echo','Knife recall +10%']:RARITY_TRAITS[c.kind].slice(0,Math.min(c.tier,3));
 const active=new Map();for(const m of milestones(c))if(m.unlocked)active.set(m.slot,m);
 return [...rarity.map(text=>({text,source:'Rarity'})),...[...active.values()].map(m=>({text:m.text,source:'Lv'+m.level}))];
}
export const gemCost=(card,level)=>(card.tier+1)*(level===9?2:1);
export function awakeningInfo(state,index){
 const card=state.cards[index],next=card?milestones(card).find(m=>!m.unlocked):null;
 const price=next?gemCost(card,next.level):0;
 const ready=!!card&&card.count>0&&!!next&&card.level>=next.level&&state.gems>=price;
 const reason=!card||card.count<1?'Choose an owned card.':!next?'All attributes awakened.':card.level<next.level?`Reach level ${next.level}; then spend ${price} gem${price===1?'':'s'}.`:state.gems<price?`Need ${price} gem${price===1?'':'s'}; you have ${state.gems}. Hunt elites or bosses.`:`Awaken ${next.text} for ${price} gem${price===1?'':'s'}.`;
 return {next,price,ready,reason};
}
export function awaken(state,index){
 const info=awakeningInfo(state,index);if(!info.ready)return {ok:false,reason:info.reason};
 const next=clone(state);next.gems-=info.price;next.cards[index].awakened=info.next.level;
 return {ok:true,state:next,message:`Awakened ${info.next.text}! Spent ${info.price} gem${info.price===1?'':'s'}.`};
}
export function spare(state,index){const c=state.cards[index];return c&&!c.fusion?Math.max(0,c.count-1):0;}
export function donors(state){return state.cards.map((c,index)=>({index,card:c,available:spare(state,index)})).filter(d=>d.available>0);}
export function details(state,index){
 const card=state.cards[index],capped=card.level===MAX_LEVEL;
 return {card,tier:card.tier,cap:MAX_LEVEL,capped,total:cost(card.level),progress:capped?1:card.growth/cost(card.level),needed:capped?0:cost(card.level)-card.growth,effect:effect(card),traits:attributes(card),next:milestones(card).find(m=>!m.unlocked),spares:donors(state).reduce((n,d)=>n+d.available,0)};
}
export function feed(state,target,donor,amount=1){
 const recipient=state.cards[target],material=state.cards[donor];
 if(!recipient||recipient.count<1||!material)return {ok:false,reason:'Choose owned cards.'};
 if(recipient.level===MAX_LEVEL)return {ok:false,reason:'This card is fully trained.'};
 if(!Number.isInteger(amount)||amount<1||amount>spare(state,donor))return {ok:false,reason:'Choose spare copies. Your last trained copy is kept.'};
 const next=clone(state),card=next.cards[target],before=attributes(recipient).map(a=>a.text),value=FEED_VALUE[material.tier];
 let used=0,unused=0;
 while(used<amount&&card.level<MAX_LEVEL){
  next.cards[donor].count--;used++;card.growth+=value;
  while(card.level<MAX_LEVEL&&card.growth>=cost(card.level)){card.growth-=cost(card.level);card.level++;}
  if(card.level===MAX_LEVEL){unused=card.growth;card.growth=0;}
 }
 const gained=attributes(card).filter(a=>!before.includes(a.text)).map(a=>a.text);
 return {ok:true,state:next,used,unused,material:clone(material),levelled:card.level>recipient.level,gained,message:`Fed ${used} ${TIERS[material.tier]} ${name(material)}. ${card.level>recipient.level?'Level '+card.level+'! ':''}${gained.length?'Unlocked '+gained.join(', '):'Training progress kept. Milestone attributes require gems.'}`};
}
export function fusionInfo(state,index,partner){
 const card=state.cards[index],otherKind=card?.kind===4?5:card?.kind===5?4:null;
 const options=otherKind===null?[]:state.cards.map((c,i)=>({index:i,card:c})).filter(o=>o.card.count>0&&!o.card.fusion&&o.card.kind===otherKind);
 const chosen=options.find(o=>o.index===partner)??options.toSorted((a,b)=>b.card.level-a.card.level)[0];
 const ready=!!card&&card.count>0&&!card.fusion&&card.level>=5&&!!chosen&&chosen.card.level>=5;
 return {options,partner:chosen?.index??-1,ready,required:5,name:'Bladesong',reason:otherKind===null||card?.fusion?'No experimental recipe for this card.':!chosen?'Find a Keen Eye and a Sharp Edge.':!ready?'Both trained cards must reach level 5.':'Consumes the two trained copies. Spare copies remain at level 1.'};
}
export function fuse(state,index,partner){
 const info=fusionInfo(state,index,partner);if(!info.ready)return {ok:false,reason:info.reason};
 const next=clone(state),sources=[clone(state.cards[index]),clone(state.cards[info.partner])],stronger=sources.toSorted((a,b)=>b.level-a.level||b.growth-a.growth)[0];
 for(const i of [index,info.partner]){next.cards[i].count--;next.cards[i].level=1;next.cards[i].growth=0;next.cards[i].awakened=0;}
 next.crafted++;
 const card={id:'bladesong-'+next.crafted,kind:4,tier:4,level:stronger.level,growth:stronger.growth,count:1,awakened:stronger.awakened,fusion:'bladesong'};
 next.cards.push(card);
 return {ok:true,state:next,index:next.cards.length-1,card,sources,message:`Created Bladesong at level ${card.level}. This card is fusion-only; trained source copies were consumed.`};
}
export function reward(state,index,type){
 const next=clone(state),kind=state.cards[index]?.kind??4;next.runs++;const gems=type==='boss'?3:type==='elite'?1:0;next.gems+=gems;
 const drops=type==='boss'?[[2,1],[3,1]]:type==='elite'?[[1,2]]:[[0,3]];
 for(const [tier,count]of drops){const existing=next.cards.find(c=>c.kind===kind&&c.tier===tier&&!c.fusion);if(existing){if(existing.count===0){existing.level=1;existing.growth=0;existing.awakened=0;}existing.count+=count;}else next.cards.push({id:'drop-'+next.runs+'-'+tier,kind,tier,level:1,growth:0,awakened:0,count});}
 return {ok:true,state:next,message:`Run brought home ${drops.map(([tier,count])=>count+' '+TIERS[tier]).join(' + ')} ${CARDS[kind][0]} copies${gems?' and '+gems+' gem'+(gems===1?'':'s'):''}. Fusion cards never drop.`};
}
