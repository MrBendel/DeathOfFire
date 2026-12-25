#!/usr/bin/env node
// Draws whole generated rooms, read back from the running game's memory.
//   node scripts/view_levels.mjs [rounds] [seed] [biome]     (npm run view:levels)
// Each round steps through every template of every biome once, or of one biome. The seed only shifts when the
// run starts, which is what the game's own dice depend on. Writes
// build/levels/<round>-<biome>-<layout>.png and prints what each room cost.
import fs from 'node:fs';
import { loadRom, encodePng, BTN } from '../harness/node.mjs';

const rounds = Number(process.argv[2] || 1);
const seed = Number(process.argv[3] || 0);
const NAMES = ['bend', 'hall', 'courtyard', 'islands', 'crossroads', 'switchback', 'lake', 'gorge', 'arena'];
const BIOMES = ['forest', 'marsh', 'desert', 'cavern', 'frost', 'ember'];
const only = process.argv[4];
const FIRST = 18;                       // room_shape::generated
const emu = loadRom();
const out = 'build/levels';
fs.mkdirSync(out, { recursive: true });
const run = (n, b = 0) => { for (let i = 0; i < n; i++) { emu.setButtons(b); emu.step(); } };
const tap = (b) => { run(2, b); run(2); };
const ints = (sym, n) => {
  const b = emu.readBytes(emu.symbols.addr(sym), n * 4);
  return Array.from({ length: n }, (_, i) => new DataView(b.buffer, b.byteOffset).getInt32(i * 4, true));
};
const shape = () => ints('dof::room_probe', 1)[0];
const FIELDS = ['layout', 'biome', 'seed', 'tries', 'thrift', 'tiles', 'w0', 'w1', 'w2', 'nodes', 'floor', 'unreachable', 'hero', 'exit', 'route', 'failed', 'vram'];

function picture(p) {
  const W = 1024, H = 512, rgb = new Uint8Array(W * H * 3);
  const map = emu.readBytes(emu.symbols.addr('dof::level::(anonymous namespace)::map'), W * H / 32);
  const tiles = emu.readBytes(p.vram, p.tiles * 32);
  // The kit's four palettes sit together, each darker than the last.
  const pal = emu.readBytes(0x05000000, 512);
  const colour = (bank, i) => { const c = pal[(bank * 16 + i) * 2] | pal[(bank * 16 + i) * 2 + 1] << 8; return [(c & 31) * 8, (c >> 5 & 31) * 8, (c >> 10 & 31) * 8]; };
  const light = (b) => Array.from({ length: 15 }, (_, i) => colour(b, i + 1)).flat();
  const shade = (a, b) => light(b).every((v, i) => v <= light(a)[i] + 8 && v >= light(a)[i] * .55 - 16) && light(b).reduce((x, y) => x + y) < light(a).reduce((x, y) => x + y);
  let base = 0;
  for (let b = 0; b < 13; b++) if (light(b).reduce((x, y) => x + y) && shade(b, b + 1) && shade(b + 1, b + 2) && shade(b + 2, b + 3)) { base = b; break; }
  const under = { ember: [192, 72, 32], frost: [32, 72, 112], cavern: [32, 108, 134], marsh: [32, 56, 64] }[BIOMES[p.biome]] || [64, 128, 136];
  for (let row = 0; row < 64; row++) for (let col = 0; col < 128; col++) {
    const m = map[(row * 128 + col) * 2] | map[(row * 128 + col) * 2 + 1] << 8;
    for (let y = 0; y < 8; y++) for (let x = 0; x < 8; x++) {
      const sx = m & 0x400 ? 7 - x : x;
      const px = tiles[(m & 1023) * 32 + y * 4 + (sx >> 1)] >> (sx & 1) * 4 & 15;
      rgb.set(px ? colour(base + (m >> 12), px)  : under, ((row * 8 + y) * W + col * 8 + x) * 3);
    }
  }
  return encodePng(rgb, { width: W, height: H, channels: 3 });
}

run(210 + seed); run(1, BTN.START); run(120);
for (let r = 0; r < rounds; r++) {
  for (let k = 0; k < 72; k++) {
    tap(BTN.R | BTN.SELECT);
    const p = Object.fromEntries(FIELDS.map((f, i) => [f, ints('dof::level_probe', FIELDS.length)[i]]));
    const s = shape();
    if (s >= FIRST && (! only || BIOMES[p.biome] === only)) {
      const name = `${BIOMES[p.biome]}-${NAMES[p.layout]}`;
      fs.writeFileSync(`${out}/${r}-${name}.png`, picture(p));
      console.log(`${r} ${name.padEnd(18)} tiles ${p.tiles} (${p.w0}, ${p.w1}, ${p.w2}) nodes ${p.nodes} floor ${p.floor} route ${p.route} tries ${p.tries} thrift ${p.thrift} unreachable ${p.unreachable} failed ${p.failed}`);
    }
    let took = 0;
    tap(BTN.SELECT);
    while (shape() === s && took++ < 200) run(1);
    run(20);

  }
}
