#!/usr/bin/env node
// Play harness: bots play whole runs headless and hunt for crashes.
//
// Each bot departs from the camp, fights (steers to the nearest enemy and
// slashes, dashes and throws), opens chests, takes boons and gear, walks to
// open doors and goes through them, opens the inventory, and starts a new run
// after dying. "Chaos" bots also use the playtest chords (gear drops, boon
// screens, room switches) to reach more of the game faster.
//
// It stops a bot when the game shows Butano's error screen or the picture
// freezes, and saves what is needed to look at it again:
//   build/playbot/<seed>.png         the screen
//   build/playbot/<seed>.input.json  every button press, to replay exactly
// It also reports the peak sprite palette use (the GBA has 16).
//
//   node scripts/playbot.mjs [--seeds 8] [--from 1] [--frames 20000] [--chaos] [--rom file.gba]
//   node scripts/playbot.mjs --replay build/playbot/5.input.json [--shot-every 60]
import fs from 'node:fs';
import path from 'node:path';
import { loadRom, readTyped, saveScreenshot, ROOT } from '../harness/node.mjs';

const args = process.argv.slice(2);
const opt = (name, def) => { const i = args.indexOf(`--${name}`); return i >= 0 ? args[i + 1] : def; };
const flag = (name) => args.includes(`--${name}`);
const OUT = path.join(ROOT, 'build', 'playbot');
fs.mkdirSync(OUT, { recursive: true });

const BTN = { A: 1, B: 2, SELECT: 4, START: 8, RIGHT: 16, LEFT: 32, UP: 64, DOWN: 128, R: 256, L: 512 };
const FX = 4096;

// ------------------------------------------------------------------ helpers

function probes(emu) {
  const s = emu.symbols;
  const has = (n) => { try { s.addr(n); return true; } catch { return false; } };
  const at = (n) => (has(n) ? s.addr(n) : null);
  return { motor: at('dof::motor_probe'), enemy: at('dof::enemy_probe'), combat: at('dof::combat_probe'),
           run: at('dof::run_probe'), palette: at('dof::palette_probe'), gear: at('dof::gear_probe') };
}

const i32 = (emu, addr, index = 0) => (addr === null ? 0 : readTyped(emu, addr + index * 4, 'i32'));

// Enemy probe: target_x/target_y/target_kind are ints 12..14.
const ENEMY_TARGET = 12;
// Combat probe: hp is int 4, reward_count is int 14.
const COMBAT_HP = 4, COMBAT_REWARDS = 14;

// Butano's error screen is mostly black with a red "ERROR in ..." heading
// (the game-over screen is black too, but its text is cream).
function isErrorScreen(emu) {
  const fb = emu.frameBuffer();
  let dark = 0, red = 0;
  for (let i = 0; i < fb.length; i += 4) {
    const r = fb[i], g = fb[i + 1], b = fb[i + 2];
    if (r + g + b < 30) dark++;
    else if (r > 180 && g < 100 && b < 100) red++;
  }
  return dark / (fb.length / 4) > 0.8 && red > 40;
}

function frameHash(emu) {
  const fb = emu.frameBuffer();
  let h = 2166136261 >>> 0;
  for (let i = 0; i < fb.length; i += 37) h = Math.imul(h ^ fb[i], 16777619) >>> 0;
  return h;
}

// A world-space offset as the d-pad direction that walks along it on screen.
function dpadToward(dx, dy) {
  const sx = dx - dy, sy = (dx + dy) / 2;
  let m = 0;
  if (sx > 3) m |= BTN.RIGHT; else if (sx < -3) m |= BTN.LEFT;
  if (sy > 2) m |= BTN.DOWN; else if (sy < -2) m |= BTN.UP;
  return m;
}

// Run-length input log, the same "a-b:BUTTONS" form the other harness scripts use.
function toScript(log) {
  const names = Object.entries(BTN);
  const out = [];
  let start = 0;
  for (let f = 1; f <= log.length; f++) {
    if (f === log.length || log[f] !== log[start]) {
      if (log[start]) out.push(`${start}-${f}:${names.filter(([, b]) => log[start] & b).map(([n]) => n).join('+')}`);
      start = f;
    }
  }
  return out.join(' ');
}

function fromScript(script, frames) {
  const log = new Array(frames).fill(0);
  for (const ev of script.split(/\s+/).filter(Boolean)) {
    const [range, btns] = ev.split(':');
    const [a, b] = range.split('-').map(Number);
    const m = btns.split('+').reduce((acc, n) => acc | BTN[n], 0);
    for (let f = a; f < b && f < frames; f++) log[f] = m;
  }
  return log;
}

// ---------------------------------------------------------------------- bot

class Bot {
  constructor(seed, chaos) {
    this.s = (seed * 2654435761) >>> 0 || 1;
    this.chaos = chaos;
    this.wander = BTN.UP;
    this.lastPress = {};
    this.mode = 'camp';
    this.stuck = 0;
    this.lastPos = [0, 0];
  }

  rnd() { this.s = (Math.imul(this.s, 1103515245) + 12345) >>> 0; return this.s / 2 ** 32; }

  // A held button doesn't press again: release it on alternate frames.
  tap(f, b) { if (this.lastPress[b] === f - 1) return 0; this.lastPress[b] = f; return b; }

  decide(f, emu, p) {
    const hx = i32(emu, p.motor, 0) / FX, hy = i32(emu, p.motor, 1) / FX;
    const kind = i32(emu, p.enemy, ENEMY_TARGET + 2);
    const tx = i32(emu, p.enemy, ENEMY_TARGET) / FX, ty = i32(emu, p.enemy, ENEMY_TARGET + 1) / FX;
    const hp = i32(emu, p.combat, COMBAT_HP);
    const rewards = i32(emu, p.combat, COMBAT_REWARDS);
    const room = i32(emu, p.run, 0);
    const doors = i32(emu, p.run, 2);
    const chest = i32(emu, p.run, 7);
    let m = 0;

    // Camp, or the game-over screen: leave it and depart.
    if (room === 0 || hp <= 0) {
      return f % 40 === 10 ? BTN.A : (f % 40 === 30 ? BTN.START : 0);
    }

    // Boon choice screen: look around, then take one.
    if (rewards > 0) {
      const r = this.rnd();
      return r < 0.05 ? this.tap(f, BTN.LEFT) : r < 0.1 ? this.tap(f, BTN.RIGHT) : r < 0.16 ? this.tap(f, BTN.A) : 0;
    }

    // Stuck against something: pick a new way.
    const moved = Math.abs(hx - this.lastPos[0]) + Math.abs(hy - this.lastPos[1]);
    this.lastPos = [hx, hy];
    this.stuck = moved < 0.05 ? this.stuck + 1 : 0;
    if (this.stuck > 40 || f % 150 === 0) {
      this.wander = [BTN.UP, BTN.DOWN, BTN.LEFT, BTN.RIGHT, BTN.UP | BTN.LEFT, BTN.UP | BTN.RIGHT,
                     BTN.DOWN | BTN.LEFT, BTN.DOWN | BTN.RIGHT][Math.floor(this.rnd() * 8)];
      this.stuck = 0;
    }

    if (kind >= 0) {
      // Fight: close in, slash when near, dash and throw now and then.
      const dx = tx - hx, dy = ty - hy, d = Math.hypot(dx, dy);
      m |= this.stuck > 20 ? this.wander : dpadToward(dx, dy);
      if (d < 40 && this.rnd() < 0.5) m |= this.tap(f, BTN.A);
      if (this.rnd() < 0.04) m |= this.tap(f, BTN.B);
      if (d > 50 && this.rnd() < 0.03) m |= this.tap(f, BTN.R);
    } else if (chest === 1) {
      // Room cleared: open the chest.
      const cx = i32(emu, p.run, 8) / FX, cy = i32(emu, p.run, 9) / FX;
      m |= this.stuck > 20 ? this.wander : dpadToward(cx - hx, cy - hy);
      if (Math.hypot(cx - hx, cy - hy) < 30) m |= this.tap(f, BTN.A);
    } else if (doors > 0) {
      // Doors open: walk to one and press A (wander if loot is in the way).
      const i = Math.floor(f / 1200) % doors;
      const dx = i32(emu, p.run, 3 + i) / FX - hx, dy = i32(emu, p.run, 5 + i) / FX - hy;
      m |= this.stuck > 20 ? this.wander : dpadToward(dx, dy);
      if (Math.hypot(dx, dy) < 40) m |= this.tap(f, BTN.A);
    } else {
      m |= this.wander;
      if (this.rnd() < 0.03) m |= this.tap(f, BTN.A);
    }

    // Answer any gear popup (A equips, B salvages) and look at the inventory.
    if (this.rnd() < 0.01) m |= this.tap(f, this.rnd() < 0.5 ? BTN.A : BTN.B);
    if (f % 1500 === 700) m = BTN.START;
    if (f % 1500 === 730) m = BTN.B;

    if (this.chaos) {
      const r = this.rnd();
      if (r < 0.0012) m = BTN.R | BTN.START;            // drop gear
      else if (r < 0.0020) m = BTN.L;                   // a boon screen
      else if (r < 0.0024) m = BTN.SELECT;              // switch room
      else if (r < 0.0026) m = BTN.R | BTN.SELECT;      // clear the room
    }
    return m;
  }
}

// --------------------------------------------------------------------- play

function play({ seed, frames, chaos, rom, replay, shotEvery, progress }) {
  const emu = loadRom(rom);
  const p = probes(emu);
  const bot = new Bot(seed, chaos);
  const log = replay ? fromScript(replay.script, frames) : [];
  let blackFor = 0, frozenSince = -1, hash = 0;
  let peak = 0, rooms = 0, result = 'ok', at = frames;
  const started = Date.now();
  const tag = rom ? `${path.basename(rom, '.gba')}-` : '';

  for (let f = 0; f < frames; f++) {
    let m;
    if (replay) m = log[f];
    else {
      m = f < 200 ? 0 : (f === 210 ? BTN.START : bot.decide(f, emu, p));
      log.push(m);
    }
    emu.setButtons(m);
    try {
      emu.step();
    } catch (e) {
      result = `emulator exception: ${e.message}`;
      at = f;
      break;
    }
    if (emu.gba.stalled?.()) {
      result = `emulator stalled: ${emu.gba.stall_event()}`;
      at = f;
      break;
    }

    // Inputs so far, saved often: if the emulator itself stalls, nothing after runs.
    if (!replay && f % 1000 === 999) {
      fs.writeFileSync(path.join(OUT, `${tag}${chaos ? 'chaos-' : ''}${seed}.partial.json`),
        JSON.stringify({ seed, chaos, frames: f + 1, result: 'in progress', script: toScript(log) }));
    }
    if (progress && f % 1000 === 0) {
      console.log(`  frame ${f}  ${((Date.now() - started) / 1000).toFixed(1)} s  room ${i32(emu, p.run, 0)}  hp ${i32(emu, p.combat, COMBAT_HP)}  rewards ${i32(emu, p.combat, COMBAT_REWARDS)}`);
    }
    if (shotEvery && f % shotEvery === 0) saveScreenshot(emu, path.join(OUT, `replay-${String(f).padStart(6, '0')}.png`));
    if (f % 30 !== 0 || f < 300) continue;

    peak = Math.max(peak, i32(emu, p.palette, 1));
    rooms = i32(emu, p.run, 1);
    blackFor = isErrorScreen(emu) ? blackFor + 1 : 0;
    if (blackFor >= 4) { result = 'error screen'; at = f; break; }

    const h = frameHash(emu);
    if (h !== hash) { hash = h; frozenSince = f; }
    else if (f - frozenSince > 1200) { result = 'frozen picture (20 s)'; at = f; break; }
  }

  const name = replay ? 'replay' : `${tag}${chaos ? 'chaos-' : ''}${seed}`;
  if (result !== 'ok' || replay) saveScreenshot(emu, path.join(OUT, `${name}.png`), 3);
  if (result !== 'ok' && !replay) {
    fs.writeFileSync(path.join(OUT, `${name}.input.json`),
      JSON.stringify({ seed, chaos, frames: at + 1, result, script: toScript(log.slice(0, at + 1)) }, null, 1));
  }
  return { name, result, at, rooms, palettes: (peak / 16).toFixed(1), skipped: i32(emu, p.palette, 2) };
}

// ---------------------------------------------------------------------- main

const rom = opt('rom', undefined);
if (opt('replay')) {
  const rep = JSON.parse(fs.readFileSync(opt('replay'), 'utf8'));
  const r = play({ seed: rep.seed, frames: rep.frames + 120, chaos: rep.chaos, rom, replay: rep, shotEvery: +opt('shot-every', 0) });
  console.log(`replay: ${r.result} at frame ${r.at}; screen in build/playbot/replay.png`);
  process.exit(r.result === 'ok' ? 0 : 1);
}

const seeds = +opt('seeds', 8), from = +opt('from', 1), frames = +opt('frames', 20000), chaos = flag('chaos');
let failed = 0;
console.log(`seed      result                     frame   rooms  peak palettes (of 16)  effects skipped`);
for (let seed = from; seed < from + seeds; seed++) {
  const r = play({ seed, frames, chaos, rom, progress: flag('progress') });
  if (r.result !== 'ok') failed++;
  console.log(`${r.name.padEnd(9)} ${r.result.padEnd(26)} ${String(r.at).padStart(6)}  ${String(r.rooms).padStart(5)}  ${r.palettes.padStart(21)}  ${String(r.skipped).padStart(15)}`);
}
console.log(failed ? `${failed} of ${seeds} bots crashed; inputs to replay are in build/playbot/` : `all ${seeds} bots ok`);
process.exit(failed ? 1 : 0);
