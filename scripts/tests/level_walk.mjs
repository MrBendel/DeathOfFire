// Finds the way through a generated level, for tests that walk the hero about.
import { BTN } from '../../harness/node.mjs';

export const SIZE = 20, FAR = 1e9;                  // level::size
export const cellOf = ([x, y]) => Math.floor((y + 328) / 32) * SIZE + Math.floor((x + 328) / 32);
const centre = c => [c % SIZE * 32 - 312, Math.floor(c / SIZE) * 32 - 312];

export function distances(grid, from) {
  const d = new Array(400).fill(FAR); d[from] = 0;
  const q = [from];
  for (const c of q) for (const [du, dv] of [[1, 0], [-1, 0], [0, 1], [0, -1]]) {
    const u = c % SIZE + du, v = Math.floor(c / SIZE) + dv, n = v * SIZE + u;
    if (u < 0 || v < 0 || u >= SIZE || v >= SIZE || grid[n] < 2 || d[n] !== FAR) continue;
    d[n] = d[c] + 1; q.push(n);
  }
  return d;
}

// The d-pad direction closest to a world offset: right is (+x, -y), down (+x, +y).
function buttons([dx, dy]) {
  const sx = dx - dy, sy = dx + dy;
  return (Math.abs(sx) > 0.4 * Math.abs(sy) ? (sx > 0 ? BTN.RIGHT : BTN.LEFT) : 0) |
         (Math.abs(sy) > 0.4 * Math.abs(sx) ? (sy > 0 ? BTN.DOWN : BTN.UP) : 0);
}

export const planOf = emu => emu.readBytes(emu.symbols.addr('dof::level::(anonymous namespace)::plan'), SIZE * SIZE);

export function walkTo(emu, goal) {
  const run = (n, b = 0) => { for (let i = 0; i < n; i++) { emu.setButtons(b); emu.step(); } };
  const hero = () => {
    const b = emu.readBytes(emu.symbols.addr('dof::motor_probe'), 8), v = new DataView(b.buffer, b.byteOffset, 8);
    return [v.getInt32(0, true) / 4096, v.getInt32(4, true) / 4096];
  };
  const grid = planOf(emu);
  const d = distances(grid, goal);
  let stuck = 0, last = hero();
  for (let f = 0; f < 2400; f++) {
    const at = hero(), c = cellOf(at);
    if (c === goal) return f;
    let next = c;
    for (const n of [c + 1, c - 1, c + SIZE, c - SIZE]) if (d[n] < d[next]) next = n;
    const t = centre(next);
    let b = buttons([t[0] - at[0], t[1] - at[1]]);
    // Nudge round a tree or a barrel.
    stuck = Math.hypot(at[0] - last[0], at[1] - last[1]) < 0.3 ? stuck + 1 : Math.max(0, stuck - 0.2);
    last = at;
    if (stuck > 6) { run(14, [BTN.UP, BTN.RIGHT, BTN.DOWN, BTN.LEFT][Math.floor(f / 40) % 4]); stuck = 0; }
    run(1, b);
  }
  return -1;
}
