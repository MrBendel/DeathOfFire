// Node-side helpers for the harness: loads the wasm GBA core, the BIOS, ROMs and
// symbol files, and writes PNG screenshots. Used by cli.mjs and the tests.
import fs from 'node:fs';
import path from 'node:path';
import zlib from 'node:zlib';
import { fileURLToPath } from 'node:url';
import * as core from './vendor/gba/dof_gba.js';
import { Emu, Symbols, SCREEN_W, SCREEN_H } from './emu.mjs';

export * from './emu.mjs';

const here = path.dirname(fileURLToPath(import.meta.url));
export const ROOT = path.resolve(here, '..');
export const DEFAULT_ROM = path.join(ROOT, 'DeathOfFire.gba');
export const DEFAULT_SYMBOLS = path.join(ROOT, 'build', 'DeathOfFire.sym');
export const BIOS_PATH = path.join(here, 'vendor', 'bios', 'bios.bin');

let ready = false;
function initCore() {
  if (ready) return;
  core.initSync({ module: fs.readFileSync(path.join(here, 'vendor', 'gba', 'dof_gba_bg.wasm')) });
  ready = true;
}

/** Load a ROM (and build/DeathOfFire.sym, or a .sym next to it, if present). */
export function loadRom(romPath = DEFAULT_ROM, opts = {}) {
  initCore();
  if (!fs.existsSync(romPath)) {
    throw new Error(`ROM not found: ${romPath}\nRun "npm run build" first.`);
  }
  const rom = new Uint8Array(fs.readFileSync(romPath));
  const bios = new Uint8Array(fs.readFileSync(BIOS_PATH));
  const emu = new Emu(core, rom, bios, opts);
  const candidates = path.resolve(romPath) === DEFAULT_ROM
    ? [DEFAULT_SYMBOLS, romPath.replace(/\.gba$/i, '.sym')]
    : [romPath.replace(/\.gba$/i, '.sym'), DEFAULT_SYMBOLS];
  const sym = candidates.find((p) => fs.existsSync(p));
  emu.symbols = new Symbols(sym ? fs.readFileSync(sym, 'utf8') : '');
  emu.romPath = romPath;
  return emu;
}

/** Encode an RGBA frame buffer as PNG (optional integer upscale). */
export function encodePng(rgba, { width = SCREEN_W, height = SCREEN_H, scale = 1, channels = 4 } = {}) {
  const W = width * scale;
  const H = height * scale;
  const raw = Buffer.alloc((W * 3 + 1) * H);
  for (let y = 0; y < H; y++) {
    const row = y * (W * 3 + 1);
    raw[row] = 0;
    const sy = Math.floor(y / scale);
    for (let x = 0; x < W; x++) {
      const si = (sy * width + Math.floor(x / scale)) * channels;
      const di = row + 1 + x * 3;
      raw[di] = rgba[si];
      raw[di + 1] = rgba[si + 1];
      raw[di + 2] = rgba[si + 2];
    }
  }
  const chunk = (type, data) => {
    const len = Buffer.alloc(4);
    len.writeUInt32BE(data.length);
    const td = Buffer.concat([Buffer.from(type, 'ascii'), data]);
    const crc = Buffer.alloc(4);
    crc.writeUInt32BE(zlib.crc32(td));
    return Buffer.concat([len, td, crc]);
  };
  const ihdr = Buffer.alloc(13);
  ihdr.writeUInt32BE(W, 0);
  ihdr.writeUInt32BE(H, 4);
  ihdr[8] = 8; // bit depth
  ihdr[9] = 2; // RGB
  return Buffer.concat([
    Buffer.from([0x89, 0x50, 0x4e, 0x47, 0x0d, 0x0a, 0x1a, 0x0a]),
    chunk('IHDR', ihdr),
    chunk('IDAT', zlib.deflateSync(raw)),
    chunk('IEND', Buffer.alloc(0)),
  ]);
}

export function saveScreenshot(emu, file, scale = 2) {
  fs.mkdirSync(path.dirname(path.resolve(file)), { recursive: true });
  fs.writeFileSync(file, encodePng(emu.frameBuffer(), { scale }));
  return file;
}
