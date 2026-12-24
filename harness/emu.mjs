// Death of Fire test harness: emulator wrapper shared by the browser playtest
// page and the headless Node runner. Both use the same Rust/wasm GBA core
// (RustBoyAdvance-NG, see harness/core), so a replay recorded in the browser
// plays back frame-for-frame in Node.
//
// This file has no Node or DOM dependencies. Pass in the initialized core
// module (see node.mjs for Node, web/app.js for the browser).

// Button bits match the GBA KEYINPUT register (1 = pressed here).
export const BTN = {
  A: 0x001, B: 0x002, SELECT: 0x004, START: 0x008,
  RIGHT: 0x010, LEFT: 0x020, UP: 0x040, DOWN: 0x080,
  R: 0x100, L: 0x200,
};
// Buttons for a run that starts in Sunlit Glade, by frame: START at 210, then
// L held until the room has loaded. Other runs start in a generated room.
export const setOutToGlade = (frame) => (frame === 210 ? BTN.START : frame > 210 && frame < 260 ? BTN.L : 0);
export const BTN_NAMES = Object.keys(BTN);

export const SCREEN_W = 240;
export const SCREEN_H = 160;
export const FPS = 59.7275;
export const SAMPLE_RATE = 48000;

// Memory regions, for reading variables and battery saves.
export const EWRAM = 0x02000000;
export const IWRAM = 0x03000000;
export const SRAM = 0x0e000000;
export const SRAM_SIZE = 0x8000;

export function maskFromNames(names) {
  let m = 0;
  for (const n of names) {
    const k = String(n).trim().toUpperCase();
    if (!k) continue;
    if (!(k in BTN)) throw new Error(`Unknown button "${n}" (use ${BTN_NAMES.join(', ')})`);
    m |= BTN[k];
  }
  return m;
}

export function namesFromMask(mask) {
  return BTN_NAMES.filter((n) => mask & BTN[n]);
}

// CRC32, used to fingerprint ROMs and frame buffers without async crypto.
const CRC_TABLE = (() => {
  const t = new Uint32Array(256);
  for (let n = 0; n < 256; n++) {
    let c = n;
    for (let k = 0; k < 8; k++) c = c & 1 ? 0xedb88320 ^ (c >>> 1) : c >>> 1;
    t[n] = c >>> 0;
  }
  return t;
})();
export function crc32(bytes) {
  let c = 0xffffffff;
  for (let i = 0; i < bytes.length; i++) c = CRC_TABLE[(c ^ bytes[i]) & 0xff] ^ (c >>> 8);
  return ((c ^ 0xffffffff) >>> 0).toString(16).padStart(8, '0');
}

export function romInfo(rom) {
  const ascii = (a, b) => new TextDecoder().decode(rom.slice(a, b)).replace(/\0.*$/s, '').trim();
  return {
    title: ascii(0xa0, 0xac),
    code: ascii(0xac, 0xb0),
    romSize: rom.length,
    crc32: crc32(rom),
  };
}

export class Emu {
  /**
   * core: the initialized wasm module (exports Gba), rom/bios: Uint8Array.
   * bootBios: run the BIOS intro instead of jumping straight to the game.
   */
  constructor(core, rom, bios, { bootBios = false, audio = false } = {}) {
    this.core = core;
    this.rom = rom;
    this.bios = bios;
    this.bootBios = bootBios;
    this.keepAudio = audio;
    this.info = romInfo(rom);
    this.mode = 'gba';
    this.symbols = new Symbols('');
    this.reset();
  }

  reset() {
    this.gba?.free();
    this.gba = new this.core.Gba(this.bios, this.rom, SAMPLE_RATE);
    if (!this.bootBios) this.gba.skip_bios();
    this.gba.set_keep_audio(this.keepAudio);
    this.frame = 0;
    this.mask = 0;
    this.bootSram = null; // set by setSram() before the first frame
  }

  setButtons(mask) {
    this.mask = mask & 0x3ff;
  }

  step() {
    this.gba.set_keys(this.mask);
    this.gba.frame();
    this.frame++;
  }

  run(frames) {
    for (let i = 0; i < frames; i++) this.step();
  }

  /** RGBA bytes, 240 x 160 x 4. */
  frameBuffer() {
    return this.gba.frame_buffer();
  }

  frameHash() {
    return crc32(this.frameBuffer());
  }

  setAudio(on) {
    this.keepAudio = on;
    this.gba.set_keep_audio(on);
  }

  /** Interleaved stereo 16-bit samples since the last call. */
  audio() {
    return { samples: this.gba.audio(), rate: SAMPLE_RATE, channels: 2 };
  }

  saveState() {
    return this.gba.save_state();
  }

  loadState(bytes) {
    this.gba.load_state(bytes);
  }

  readBytes(addr, len) {
    return this.gba.read(addr >>> 0, len);
  }

  writeBytes(addr, bytes) {
    this.gba.write(addr >>> 0, bytes);
  }

  /** The cartridge's battery-backed SRAM (32 KiB). */
  sram() {
    return this.readBytes(SRAM, SRAM_SIZE);
  }

  setSram(bytes) {
    if (bytes.length !== SRAM_SIZE) throw new Error(`SRAM is ${SRAM_SIZE} bytes, got ${bytes.length}`);
    this.writeBytes(SRAM, bytes);
    if (this.frame === 0) this.bootSram = bytes.slice();
  }
}

// --- symbols --------------------------------------------------------------------
// Built from `arm-none-eabi-nm -C` output (tools/build.mjs writes build/DeathOfFire.sym):
// "02000abc d dof_hero_x". Only RAM variables (EWRAM/IWRAM) are kept.
export function parseSymbols(text) {
  const map = new Map();
  for (const line of String(text).split(/\r?\n/)) {
    const m = line.match(/^([0-9a-fA-F]{8})\s+(?:[0-9a-fA-F]{8}\s+)?([bBdDsSgG])\s+(.+)$/);
    if (!m) continue;
    const addr = parseInt(m[1], 16);
    if (addr < EWRAM || addr >= 0x03008000) continue;
    map.set(m[3].trim(), addr);
  }
  return map;
}

export class Symbols {
  constructor(text = '') {
    this.map = parseSymbols(text);
  }
  get(name) {
    const addr = this.map.get(name);
    return addr === undefined ? null : { name, addr };
  }
  addr(name) {
    const addr = this.map.get(name);
    if (addr === undefined) throw new Error(`Unknown variable "${name}" (see "npm run vars")`);
    return addr;
  }
  variables() {
    return [...this.map.entries()].map(([name, addr]) => ({ name, addr })).sort((a, b) => a.addr - b.addr);
  }
}

// Types: u8 i8 u16 i16 u32 i32 bool, and fx = bn::fixed (20.12 fixed point).
export function readTyped(emu, addr, type = 'i32') {
  const size = { u8: 1, i8: 1, bool: 1, u16: 2, i16: 2, u32: 4, i32: 4, fx: 4 }[type];
  if (!size) throw new Error(`Unknown type ${type}`);
  const b = emu.readBytes(addr, size);
  const dv = new DataView(b.buffer, b.byteOffset, b.byteLength);
  switch (type) {
    case 'u8': return dv.getUint8(0);
    case 'i8': return dv.getInt8(0);
    case 'bool': return dv.getUint8(0) !== 0;
    case 'u16': return dv.getUint16(0, true);
    case 'i16': return dv.getInt16(0, true);
    case 'u32': return dv.getUint32(0, true);
    case 'i32': return dv.getInt32(0, true);
    default: return +(dv.getInt32(0, true) / 4096).toFixed(3);
  }
}

// --- replays ------------------------------------------------------------------
// A replay is the input timeline for a run. `events` lists [frame, mask] pairs
// where the button state changes. If `start_state` is present (base64 save
// state) the run starts from that state instead of power-on. A power-on replay
// may carry `start_sram` (base64): the battery save the game booted with.
export const REPLAY_VERSION = 1;

export class Recorder {
  constructor(emu, { fromState = true, note = '' } = {}) {
    this.emu = emu;
    this.startFrame = emu.frame;
    this.startState = fromState && emu.frame > 0 ? emu.saveState() : null;
    this.startSram = this.startState ? null : emu.bootSram;
    this.events = [];
    this.last = -1;
    this.note = note;
  }
  /** Call once per frame, before emu.step(), with the mask being applied. */
  sample(mask) {
    if (mask !== this.last) {
      this.events.push([this.emu.frame - this.startFrame, mask]);
      this.last = mask;
    }
  }
  finish(extra = {}) {
    return {
      version: REPLAY_VERSION,
      rom: { title: this.emu.info.title, crc32: this.emu.info.crc32 },
      mode: this.emu.mode,
      length: this.emu.frame - this.startFrame,
      start_state: this.startState ? toBase64(this.startState) : null,
      ...(this.startSram ? { start_sram: toBase64(this.startSram) } : {}),
      events: this.events,
      note: this.note,
      created: new Date().toISOString(),
      ...extra,
    };
  }
}

/** Returns a function frame -> mask for a replay's events. */
export function replayInput(replay) {
  const ev = replay.events || [];
  let i = 0;
  let mask = 0;
  return (frame) => {
    while (i < ev.length && ev[i][0] <= frame) mask = ev[i++][1];
    return mask;
  };
}

export function prepareReplay(emu, replay) {
  if (replay.rom && replay.rom.crc32 && replay.rom.crc32 !== emu.info.crc32) {
    console.warn(
      `[harness] replay was recorded on ROM ${replay.rom.crc32}, running ${emu.info.crc32}; ` +
        'it may desync if game logic changed.',
    );
  }
  emu.reset();
  if (replay.start_state) emu.loadState(fromBase64(replay.start_state));
  else if (replay.start_sram) emu.setSram(fromBase64(replay.start_sram));
  return replayInput(replay);
}

/** Compare the emulator's RAM with a saved state's (used to check bug-report replays). */
export function compareState(emu, stateBytes) {
  const probe = new Emu(emu.core, emu.rom, emu.bios);
  probe.loadState(stateBytes);
  const diffs = [];
  for (const [name, base, size] of [['EWRAM', EWRAM, 0x40000], ['IWRAM', IWRAM, 0x8000]]) {
    const a = emu.readBytes(base, size);
    const b = probe.readBytes(base, size);
    let n = 0;
    let first = -1;
    for (let i = 0; i < size; i++) if (a[i] !== b[i]) { n++; if (first < 0) first = i; }
    if (n) diffs.push(`${name}: ${n} bytes differ (first at 0x${(base + first).toString(16)})`);
  }
  probe.gba.free();
  return { match: diffs.length === 0, diffs };
}

/**
 * Parse a compact input script, e.g. "30:START 31:- 60-120:RIGHT 90-95:RIGHT+B".
 * "a-b:BTNS" holds buttons for frames a..b-1, "a:BTNS" sets state from frame a,
 * "-" means no buttons. Returns replay events.
 */
export function parseInputScript(script) {
  const spans = [];
  for (const tok of script.trim().split(/[\s,;]+/).filter(Boolean)) {
    const m = tok.match(/^(\d+)(?:-(\d+))?:(.+)$/);
    if (!m) throw new Error(`Bad input token "${tok}" (expected frame:BTN or a-b:BTN+BTN)`);
    const mask = m[3] === '-' ? 0 : maskFromNames(m[3].split('+'));
    spans.push({ from: +m[1], to: m[2] !== undefined ? +m[2] : null, mask });
  }
  const last = Math.max(0, ...spans.map((s) => (s.to ?? s.from) + 1));
  const masks = new Array(last + 1).fill(0);
  let held = 0;
  const sets = new Map(spans.filter((s) => s.to === null).map((s) => [s.from, s.mask]));
  for (let f = 0; f <= last; f++) {
    if (sets.has(f)) held = sets.get(f);
    masks[f] = held;
  }
  for (const s of spans) if (s.to !== null) for (let f = s.from; f < s.to; f++) masks[f] |= s.mask;
  const events = [];
  let prev = -1;
  masks.forEach((m, f) => { if (m !== prev) { events.push([f, m]); prev = m; } });
  return events;
}

// --- base64 helpers (work in both Node and browsers) ---------------------------
export function toBase64(bytes) {
  let s = '';
  for (let i = 0; i < bytes.length; i += 0x8000) s += String.fromCharCode.apply(null, bytes.subarray(i, i + 0x8000));
  return btoa(s);
}
export function fromBase64(b64) {
  const s = atob(b64);
  const out = new Uint8Array(s.length);
  for (let i = 0; i < s.length; i++) out[i] = s.charCodeAt(i);
  return out;
}
