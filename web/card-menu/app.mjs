import {TIERS,COLORS,CARDS,initialState,validState,name,short,effect,attributes,milestones,details,donors,spare,feed,awakeningInfo,awaken,gemCost,fusionInfo,fuse,reward} from './model.mjs';
const $=id=>document.getElementById(id),canvas=$('game'),ctx=canvas.getContext('2d');
const KEY='dof.card-menu-prototype.v3',history=[];
let state=initialState();try{const saved=JSON.parse(localStorage.getItem(KEY));if(validState(saved))state=saved;}catch{}
let selected=2,screen='collection',focus=0,donor=2,partner=-1,hits=[],animation=null,feedHold=null,skipCanvasClick=false;
const reducedMotion=matchMedia('(prefers-reduced-motion: reduce)').matches;
const assets={},tints=new Map(),data=await fetch('/card-menu/data.json').then(r=>r.json());
await Promise.all(['card_face','card_back','card_icons','font','font_mask','background'].map(key=>new Promise((resolve,reject)=>{const im=new Image;im.onload=()=>{assets[key]=im;resolve()};im.onerror=reject;im.src='/card-menu/'+key+'.png';})));
ctx.imageSmoothingEnabled=false;
const owned=()=>state.cards.map((c,index)=>({c,index})).filter(o=>o.c.count>0);
function save(){try{localStorage.setItem(KEY,JSON.stringify(state));}catch{}}
function tell(message){$('message').textContent=message;}
function commit(result){if(!result.ok){tell(result.reason);return false;}history.push(structuredClone(state));if(history.length>20)history.shift();state=result.state;save();tell(result.message);return true;}
function width(value){return [...value].reduce((n,c)=>n+(data.widths[c.charCodeAt(0)-32]??7),0);}
function tinted(color){if(!tints.has(color)){const c=document.createElement('canvas');c.width=assets.font.width;c.height=assets.font.height;const g=c.getContext('2d');g.drawImage(assets.font_mask,0,0);g.globalCompositeOperation='source-in';g.fillStyle=color;g.fillRect(0,0,c.width,c.height);tints.set(color,c);}return tints.get(color);}
function text(value,x,y,color='#f0e8d0',align='left'){
 value=String(value);if(align==='center')x-=width(value)/2;if(align==='right')x-=width(value);
 for(const c of value){const code=c.charCodeAt(0);if(code>=33&&code<=126){ctx.drawImage(assets.font,0,(code-33)*16+3,8,12,Math.round(x),Math.round(y),8,12);ctx.drawImage(tinted(color),0,(code-33)*16+3,8,12,Math.round(x),Math.round(y),8,12);}x+=data.widths[code-32]??7;}
}
function box(x,y,w,h,color='#303c60',edge='#56678d'){
 ctx.fillStyle='#10182c';ctx.beginPath();ctx.roundRect(x,y+1,w,h,Math.min(3,h/3));ctx.fill();
 ctx.fillStyle=color;ctx.beginPath();ctx.roundRect(x+.5,y+.5,w-1,h-2,Math.min(3,h/3));ctx.fill();
 ctx.strokeStyle=edge;ctx.lineWidth=1;ctx.stroke();
}
function diamond(x,y,color='#cab47c'){ctx.fillStyle=color;ctx.fillRect(x,y-1,1,3);ctx.fillRect(x-1,y,3,1);}

function line(y){ctx.fillStyle='#67535f';ctx.fillRect(5,y,230,1);}
function wrap(value,x,y,max,limit=2,color='#f0e8d0'){let row='',lines=0;for(const word of value.split(' ')){const next=row?row+' '+word:word;if(width(next)>max&&row){text(row,x,y+lines*12,color);lines++;row=word;if(lines>=limit)return;}else row=next;}if(lines<limit)text(row,x,y+lines*12,color);}
function button(label,x,y,w,action,active=false,enabled=true){
 box(x,y,w,18,enabled?(active?'#92dbc4':'#354568'):'#242e48',active?'#d0ffe4':'#5d719c');if(active&&enabled)diamond(x+4,y+8);
 text(label,x+w/2,y+3,enabled?(active?'#24485a':'#e8edff'):'#6e80a3','center');if(enabled)hits.push({x,y,w,h:18,action});
}
function bar(x,y,w,progress,color){box(x,y,w,6,'#1b2441','#6b81a5');ctx.fillStyle='#8ae6d1';ctx.fillRect(x+1,y+1,Math.round((w-2)*Math.max(0,Math.min(1,progress))),4);}

function card(c,x,y,scale=1,back=false,squeeze=1){
 const tile=document.createElement('canvas');tile.width=tile.height=32;const g=tile.getContext('2d');g.imageSmoothingEnabled=false;
 const phase=Math.floor((performance.now()*.06)%64/3),index=c.tier>=2&&phase<8?5+(c.tier-2)*8+phase:c.tier;
 g.drawImage(back?assets.card_back:assets.card_face,0,index*32,32,32,0,0,32,32);
 if(!back){if(c.fusion){g.drawImage(assets.card_icons,0,64,16,16,8,7,10,16);g.drawImage(assets.card_icons,0,80,16,16,18,7,8,16);}else g.drawImage(assets.card_icons,0,c.kind*16,16,16,8,7,16,16);}
 const w=Math.max(2,Math.round(32*scale*squeeze));ctx.drawImage(tile,0,0,32,32,Math.round(x+16*scale-w/2),Math.round(y),w,32*scale);
}
function header(title){
 text(title,12,9,'#f1edff');box(184,6,46,17,'#35466a','#647ca9');diamond(191,14,'#a6e9dd');text('G '+state.gems,224,9,'#d9f7e9','right');
}
function footer(label){text(label,9,146,'#a5badd');}
function base(title){
 const gradient=ctx.createLinearGradient(0,0,240,160);gradient.addColorStop(0,'#33395b');gradient.addColorStop(1,'#1a2943');ctx.fillStyle=gradient;ctx.fillRect(0,0,240,160);
 ctx.fillStyle='#8ebce30b';ctx.beginPath();ctx.arc(210,65,70,0,Math.PI*2);ctx.fill();ctx.fillStyle='#ae95e810';ctx.beginPath();ctx.arc(15,130,65,0,Math.PI*2);ctx.fill();
 ctx.fillStyle='#a9b8ec25';ctx.fillRect(10,25,220,1);header(title);
}
function collection(){
 base('Collection');const list=owned(),pos=list.findIndex(o=>o.index===selected),page=Math.floor(pos/6);
 list.slice(page*6,page*6+6).forEach(({c,index},i)=>{const x=7+i%3*47,y=26+Math.floor(i/3)*57;box(x,y,44,56,index===selected?'#555586':'#2b3b5d',index===selected?'#d0bcff':'#4d6085');card(c,x+6,y);text(short(c),x+22,y+32,'#f0e8d0','center');text('L'+c.level+' x'+c.count,x+22,y+44,COLORS[c.tier],'center');hits.push({x,y,w:44,h:56,action:()=>{selected=index;go('detail');}});});
 const d=details(state,selected);wrap(name(d.card),155,29,80,2);text(TIERS[d.tier],155,57,COLORS[d.tier]);text('Level '+d.card.level,153,71);text('+'+d.effect+'%',153,87,'#a7efdb');text(d.spares+' spare',153,103);button('Inspect',151,121,82,()=>go('detail'),true);footer('A: inspect  Q/E: page');text((page+1)+'/'+Math.ceil(list.length/6),232,146,'#c7baa4','right');
}
function detail(){
 const d=details(state,selected),c=d.card;base('Card view');card(c,7,27,2);text(name(c),83,28);text(TIERS[c.tier]+'  Lv'+c.level,83,42,COLORS[c.tier]);text('+'+d.effect+'% '+CARDS[c.kind][2],83,58,'#a7efdb');
 wrap(c.fusion?'Also +'+effect({...c,kind:5})+'% critical':d.traits[0]?.text??'Use spare cards to grow',83,75,150,1);
 text(d.next?'Lv'+d.next.level+': '+d.next.text:'All milestones unlocked',7,100,'#d2b9fb');text(d.next?'Awaken: '+awakeningInfo(state,selected).price+'G':'',7,112,'#9eb6d6');bar(7,126,226,d.progress,COLORS[c.tier]);
 [['Enhance',()=>go('feed'),!d.capped],['Traits',()=>go('traits'),true],['Fuse',()=>go('fusion'),!c.fusion&&[4,5].includes(c.kind)],['Back',()=>go('collection'),true]].forEach(([n,a,e],i)=>button(n,7+i*57,137,53,a,focus===i,e));
}
function traits(){
 const c=state.cards[selected];base('Attributes');text(name(c)+' / Lv'+c.level,9,28,COLORS[c.tier]);
 const active=attributes(c),rows=[...active.map(a=>a.source+': '+a.text),...milestones(c).filter(m=>!m.unlocked).map(m=>'Lv'+m.level+': '+m.text+' / '+gemCost(c,m.level)+'G')];
 if(!active.length)rows.unshift('No extra traits yet');rows.slice(0,6).forEach((s,i)=>text(s,9,44+i*15,i<active.length?'#a7efdb':'#9eb6d6'));button('Awaken',7,137,110,doAwaken,focus===0,awakeningInfo(state,selected).ready);button('Back',123,137,110,()=>go('detail'),focus===1);
}
function feeding(){
 const d=details(state,selected),material=state.cards[donor],preview=feed(state,selected,donor),next=preview.ok?preview.state.cards[selected]:d.card;
 base(animation?.levelled?'LEVEL UP!':feedHold?'Enhancing':'Enhance card');
 const pulse=animation?.type==='feed'?Math.sin(Math.min(1,(performance.now()-animation.start)/animation.duration)*Math.PI):0;
 if(pulse>0){ctx.globalAlpha=pulse*.55;box(10,31,57,64,'#c9cc8e','#eee0a6');ctx.globalAlpha=1;}
 card(d.card,7-(reducedMotion?0:pulse*2),31-(reducedMotion?0:pulse*2),2+(reducedMotion?0:pulse*.12));text('Lv'+d.card.level,39,98,COLORS[d.tier],'center');text('+'+d.effect+'%',39,114,'#a7efdb','center');
 text(name(d.card),84,28);text('Lv'+d.card.level+' -> Lv'+next.level,84,43);text('+'+d.effect+'% -> +'+effect(next)+'%',84,59,'#a7efdb');
 if(material){card(material,185,74);text('x'+spare(state,donor),201,106,COLORS[material.tier],'center');text('spares',201,119,'#9eb6d6','center');}text('<-',163,84,'#e0c890');
 wrap(d.next?'Lv'+d.next.level+': '+d.next.text:'Milestones complete',84,77,97,2,'#d2b9fb');text(d.next?'Awaken: '+awakeningInfo(state,selected).price+'G':'Awakened',84,104,'#9eb6d6');const a=animation?.type==='feed'?animation:null;
 const progress=a?Math.min(1,(performance.now()-a.start)/a.duration):1;
 bar(84,121,90,a?(a.levelled?progress:d.progress*progress+a.before*(1-progress)):d.progress,COLORS[d.tier]);
 button(feedHold?'Enhancing...':'Enhance',7,137,110,()=>doFeed(),focus===0,preview.ok);button('Awaken',121,137,55,doAwaken,focus===1,awakeningInfo(state,selected).ready);button('Back',180,137,53,()=>go('detail'),focus===2);
 if(a&&!reducedMotion){const t=Math.min(1,(performance.now()-a.start)/a.duration),ease=1-(1-t)**3;
 card(a.material,185-164*ease,74-30*Math.sin(t*Math.PI)-15*ease,1-t*.45);
 for(let i=0;i<5;i++){const x=40+Math.cos(i*2.4+t*3)*t*30,y=62+Math.sin(i*2.4+t*3)*t*27;ctx.globalAlpha=1-t;diamond(Math.round(x),Math.round(y),a.levelled?'#f5df9e':'#c5d9b1');}ctx.globalAlpha=1;
 }
}
function fusion(){
 const c=state.cards[selected],info=fusionInfo(state,selected,partner),p=state.cards[info.partner],result={...c,kind:4,tier:4,level:Math.max(c.level,p?.level??1),fusion:'bladesong'};base('Fusion ritual');
 text('Sharp Edge + Keen Eye',120,27,'#d2b9fb','center');card(c,8,49);if(p)card(p,200,49);card(result,88,40,2);text('+',65,65);text('=',179,65);text('Lv'+c.level,24,85,COLORS[c.tier],'center');if(p)text('Lv'+p.level,216,85,COLORS[p.tier],'center');
 text('Bladesong',120,106,COLORS[4],'center');text('Fusion only / keeps Lv'+result.level,120,121,'#c7baa4','center');button('Back',7,138,55,()=>go('detail'),focus===1);button('Fuse',69,138,164,doFuse,focus===0,info.ready);
}
function ceremony(){const a=animation,t=Math.min(1,(performance.now()-a.start)/950);base('BLADESONG');if(t<.45){a.sources.forEach((c,i)=>card(c,25+i*155+(i? -1:1)*t/.45*77,54));text('Two trained cards',120,108,'#d2b9fb','center');}else{const p=(t-.45)/.55;card(a.card,88,37,2,p<.5,Math.max(.05,Math.abs(1-p*2)));text('Fusion-only card',120,112,COLORS[4],'center');}}
function render(){
 hits=[];if(animation?.type==='fusion')ceremony();else ({collection,detail,traits,feed:feeding,fusion}[screen])();
 if(animation&&performance.now()-animation.start>(animation.type==='fusion'?950:animation.duration)){
  const was=animation;animation=null;
  if(was.type==='fusion'){selected=was.index;screen='detail';}
  if(feedHold){const milestone=milestones(state.cards[selected]).find(m=>m.level>feedHold.startLevel&&state.cards[selected].level>=m.level);if(milestone){stopFeeding('Milestone reached. Awaken when ready.');}else if(spare(state,feedHold.donor)<1||details(state,selected).capped){stopFeeding('Offering complete. Your last trained copy is kept.');}else doFeed();}
  sync();
 }
 requestAnimationFrame(render);
}
function go(next){if(animation)return;stopFeeding();screen=next;focus=0;sync();canvas.focus({preventScroll:true});}
function startFeeding(source){
 if(animation||feedHold||screen!=='feed'||!feed(state,selected,donor).ok)return;
 feedHold={source,donor,startLevel:state.cards[selected].level,used:0,start:performance.now()};doFeed();
}
function stopFeeding(message){if(!feedHold)return;const used=feedHold.used;feedHold=null;if(message)tell(message+' Used '+used+' card'+(used===1?'':'s')+'.');sync();}
function doFeed(){
 if(animation)return;const before=details(state,selected).progress,r=feed(state,selected,feedHold?.donor??donor);
 if(!r.ok){stopFeeding(r.reason);return;}
 // One hold is one undo transaction, including every offering in the stream.
 if(feedHold?.used){state=r.state;save();tell(r.message);}else if(!commit(r))return;
 if(feedHold)feedHold.used++;
 animation={type:'feed',start:performance.now(),duration:Math.max(260,540-(feedHold?.used??1)*55)+(r.levelled?160:0),material:r.material,levelled:r.levelled,before};sync();
}
function doAwaken(){if(!animation&&commit(awaken(state,selected)))sync();}
function doFuse(){if(animation)return;const r=fuse(state,selected,partner);if(commit(r)){animation={type:'fusion',start:performance.now(),...r};sync();}}
function actions(){const d=details(state,selected);if(screen==='collection')return [['Inspect card',()=>go('detail'),true]];if(screen==='detail')return [['Enhance card',()=>go('feed'),!d.capped],['View attributes',()=>go('traits'),true],['Preview fusion',()=>go('fusion'),!d.card.fusion&&[4,5].includes(d.card.kind)],['Collection',()=>go('collection'),true]];if(screen==='feed')return [['Enhance',()=>doFeed(),feed(state,selected,donor).ok],['Awaken attribute',doAwaken,awakeningInfo(state,selected).ready],['Back to card',()=>go('detail'),true]];if(screen==='fusion')return [['Craft Bladesong',doFuse,fusionInfo(state,selected,partner).ready],['Back to card',()=>go('detail'),true]];return [['Awaken attribute',doAwaken,awakeningInfo(state,selected).ready],['Back to card',()=>go('detail'),true]];}
function sync(){
 if(!state.cards[selected]?.count)selected=owned()[0].index;
 const available=donors(state);if(!state.cards[donor])donor=available[0]?.index??-1;
 $('feed-help').hidden=screen!=='feed';const d=details(state,selected),c=d.card;partner=fusionInfo(state,selected,partner).partner;
 $('picker').replaceChildren(...owned().map(({c,index})=>new Option(TIERS[c.tier]+' '+name(c)+' - Lv'+c.level,index)));$('picker').value=selected;
 $('actions').replaceChildren(...actions().map(([label,action,enabled],i)=>{const b=document.createElement('button');b.textContent=label;b.className=i===0?'primary':'';b.disabled=!enabled||!!animation;if(screen==='feed'&&i===0){
 b.disabled=!enabled;b.textContent=feedHold?'Enhancing...':label;b.dataset.feeding=String(!!feedHold);b.setAttribute('aria-label','Enhance');b.setAttribute('aria-describedby','feed-help');b.style.touchAction='none';
 b.onpointerdown=e=>{if(e.button!==0)return;e.preventDefault();startFeeding('pointer');};
 b.onkeydown=e=>{if(['Enter',' '].includes(e.key)){e.preventDefault();if(!e.repeat)startFeeding('button-key');}};
 b.onkeyup=e=>{if(['Enter',' '].includes(e.key)){e.preventDefault();stopFeeding();}};
 b.onclick=e=>{if(e.detail===0&&!feedHold&&!animation)action();};
 }else b.onclick=action;return b;}));
 if(screen==='feed'||screen==='fusion'){const sel=document.createElement('select');sel.setAttribute('aria-label',screen==='feed'?'Feeder card':'Fusion partner');const rows=screen==='feed'?(spare(state,donor)>0?available:state.cards[donor]?[...available,{index:donor,card:state.cards[donor],available:0}]:available):fusionInfo(state,selected,partner).options;rows.forEach(o=>sel.add(new Option(TIERS[o.card.tier]+' '+name(o.card)+(screen==='feed'?' - '+o.available+' spares':' - Lv'+o.card.level),o.index)));sel.value=screen==='feed'?donor:partner;sel.disabled=!!animation;sel.onchange=()=>{if(screen==='feed')donor=+sel.value;else partner=+sel.value;sync();};$('actions').append(sel);}
 $('gems').textContent=state.gems+' gem'+(state.gems===1?'':'s');$('spares').textContent=available.reduce((n,o)=>n+o.available,0)+' spare cards to feed';
 $('comparison').textContent='Common Sharp Edge Lv6: +15% damage. Rare Sharp Edge Lv1: +5% damage, plus crit damage and bleed. Numbers are illustrative.';
 $('context').textContent=screen==='fusion'?fusionInfo(state,selected,partner).reason+' Bladesong combines damage + critical chance, with an echo trait. Recipe is provisional.':screen==='feed'?awakeningInfo(state,selected).reason+' Hold Enhance to use spare cards; release to stop. Only the selected spare stack is used.':d.traits.map(a=>a.text+' ('+a.source+')').join(' / ')||awakeningInfo(state,selected).reason;
 $('undo').disabled=!history.length||!!animation;$('reset').disabled=!!animation;$('picker').disabled=!!animation;document.querySelectorAll('[data-reward],#compare,#fusion-demo').forEach(b=>b.disabled=!!animation);
 canvas.setAttribute('aria-label',`${screen} screen. ${state.gems} gem${state.gems===1?'':'s'}. ${TIERS[c.tier]} ${name(c)}, level ${c.level}. +${d.effect}% ${CARDS[c.kind][2]}. ${d.traits.map(a=>a.text).join('. ')}. ${d.next?'Next: level '+d.next.level+' '+d.next.text:''}`);
}
canvas.addEventListener('pointerdown',e=>{
 if(e.button!==0||screen!=='feed')return;const r=canvas.getBoundingClientRect(),x=(e.clientX-r.left)*240/r.width,y=(e.clientY-r.top)*160/r.height;
 if(x>=7&&x<117&&y>=137&&y<155){e.preventDefault();skipCanvasClick=true;canvas.setPointerCapture(e.pointerId);canvas.focus({preventScroll:true});startFeeding('pointer');}
});
window.addEventListener('pointerup',()=>{if(feedHold?.source==='pointer')stopFeeding();});
window.addEventListener('pointercancel',()=>stopFeeding());window.addEventListener('blur',()=>stopFeeding());
document.addEventListener('visibilitychange',()=>{if(document.hidden)stopFeeding();});
window.addEventListener('keyup',e=>{if(['Enter',' '].includes(e.key))stopFeeding();});
canvas.addEventListener('click',e=>{if(skipCanvasClick){skipCanvasClick=false;return;}if(animation)return;const r=canvas.getBoundingClientRect(),x=(e.clientX-r.left)*240/r.width,y=(e.clientY-r.top)*160/r.height;hits.find(h=>x>=h.x&&x<h.x+h.w&&y>=h.y&&y<h.y+h.h)?.action();canvas.focus({preventScroll:true});});
canvas.addEventListener('keydown',e=>{
 if(screen==='feed'&&focus===0&&['Enter',' '].includes(e.key)){e.preventDefault();if(!e.repeat)startFeeding('canvas-key');return;}
 if(e.key==='Escape'&&feedHold){e.preventDefault();stopFeeding('Offering stopped.');return;}if(animation)return;const k=e.key;if(!['ArrowLeft','ArrowRight','ArrowUp','ArrowDown','Enter',' ','Escape','Backspace','q','Q','e','E'].includes(k))return;e.preventDefault();if(['Escape','Backspace'].includes(k)){go(screen==='detail'?'collection':'detail');return;}if(screen==='collection'){if(['Enter',' '].includes(k)){go('detail');return;}const list=owned(),pos=list.findIndex(o=>o.index===selected),delta=k.toLowerCase()==='q'?-6:k.toLowerCase()==='e'?6:({ArrowLeft:-1,ArrowRight:1,ArrowUp:-3,ArrowDown:3}[k]??0);selected=list[(pos+delta+list.length)%list.length].index;}else if(['q','Q','e','E'].includes(k)&&screen==='feed'){const list=donors(state),pos=list.findIndex(o=>o.index===donor);if(list.length)donor=list[(pos+(k.toLowerCase()==='q'?-1:1)+list.length)%list.length].index;}else if(['Enter',' '].includes(k)){const a=actions()[focus];if(a?.[2])a[1]();return;}else if(k.startsWith('Arrow'))focus=(focus+(['ArrowLeft','ArrowUp'].includes(k)?-1:1)+actions().length)%actions().length;sync();});
$('picker').onchange=()=>{selected=+$('picker').value;focus=0;partner=-1;sync();};
document.querySelectorAll('[data-reward]').forEach(b=>b.onclick=()=>{if(!animation&&commit(reward(state,selected,b.dataset.reward)))sync();});
$('undo').onclick=()=>{if(animation||!history.length)return;state=history.pop();animation=null;save();tell('Last demo action undone.');sync();};
$('reset').onclick=()=>{if(animation)return;state=initialState();history.length=0;selected=2;donor=2;partner=-1;screen='collection';focus=0;save();tell('Demo reset. Enhance Iron Skin to level 5, earn a gem from an elite, then awaken dodge.');sync();};
$('compare').onclick=()=>{selected=0;go('detail');tell('A trained Common can beat a fresh Rare on its main stat. Compare the two Sharp Edge cards in the selector.');};
$('fusion-demo').onclick=()=>{selected=0;partner=4;go('fusion');};
sync();requestAnimationFrame(render);
