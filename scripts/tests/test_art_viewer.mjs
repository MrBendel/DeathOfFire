// Exercise exported playback logic without a browser or third-party packages.
// This checks timeline behavior, not browser layout or visual rendering.
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import vm from 'node:vm';

const html = readFileSync(process.argv[2] || 'build/hero-art/review.html', 'utf8');
const script = html.match(/<script>([\s\S]*?)<\/script>/)[1];
const elements = new Map();
const draws = [];
const ctx = {fillRect(){},beginPath(){},moveTo(){},lineTo(){},stroke(){},drawImage(...args){draws.push(args)}};
function element(id) {
  if (!elements.has(id)) elements.set(id, {value:id === 'zoom'?'4':id === 'bg'?'#36303c':'0',
    style:{},checked:false,add(option){if(this.value==='0')this.value=option.value},getContext(){return ctx}});
  return elements.get(id);
}
const sandbox = {document:{getElementById:element},Image:class {
  set src(value){assert.equal(typeof this.onload,'function','Install load handler before image source');this.source=value}
},Option:class {constructor(text,value){this.text=text;this.value=value}},requestAnimationFrame(fn){sandbox.nextFrame=fn}};
vm.createContext(sandbox);
vm.runInContext(script, sandbox);
const report=vm.runInContext('report',sandbox);
const moveName=Object.keys(report.clips).find(name=>name.startsWith('run')||name.startsWith('move'));
assert.equal(element('clip').value,moveName,'Start with a visibly animated clip');
vm.runInContext('img.onload()', sandbox);
let time=1;
function advance(ms) {for(let n=0;n<ms;n+=10){time+=10;sandbox.nextFrame(time)}}
element('clip').value='death_se';element('clip').onchange();advance(2000);
const finalDeath=report.clips.death_se.count-1;
assert.equal(element('frame').value,finalDeath,'Death holds its final pose');
assert.equal(element('play').textContent,'Play','Nonlooping clip stops');
assert.equal(draws.at(-1)[2],(report.clips.death_se.start+finalDeath)*report.frame_size[1],'Final death frame remains selected');
element('clip').value=moveName;element('clip').onchange();advance(1400);
assert.ok(element('frame').value>=0&&element('frame').value<report.clips[moveName].count);
assert.equal(element('play').textContent,'Pause','Running loops');
element('frame').value='2';element('frame').oninput();advance(1000);
assert.equal(element('frame').value,2,'Scrubbing pauses on the selected frame');
assert.equal(element('view').style.width,'960px');
console.log('Art viewer: final-pose hold, run loop, scrubbing, and zoom checks passed (logic only).');
