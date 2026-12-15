#!/usr/bin/env python3
"""Effect sprite sheets: fx_burst (enemy spawn), fx_dash_dust, fx_step_dust, fx_sparks.

Two sources, same sprite sizes and anchors, so the game code doesn't care which:

* Original stand-ins drawn here (committed in graphics/):
      python scripts/fx_sheets.py standins
* The purchased BURST_VFX pack from the private gameboy-art repo, converted at
  build time into build/packs/graphics/ (never committed: the pack licence
  forbids redistributing the files or converted copies; a built ROM is fine).
  scripts/merge_art.py runs this on every build when the pack is present
  (../gameboy-art next to this repo, or GB_ART pointing at a checkout).

Every sheet's frames run in the direction "moving right"; the game flips them.
`base` is the pixel row the effect stands on (ground); the game lifts the
sprite centre by (base - h / 2) so that row sits on the floor.
"""

from __future__ import annotations

import math
import os
import pathlib
import random
import sys

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
from gba_bmp import write_bmp4  # noqa: E402

ROOT = pathlib.Path(__file__).resolve().parent.parent
GFX = ROOT / "graphics"
PACK_OUT = ROOT / "build" / "packs" / "graphics"

# name: (pack sheet, source frame width, sprite w, sprite h, base row)
SHEETS = {
    "fx_burst": ("BURST_VFX/Burst/Burst_Large_A_Standard.png", 32, 32, 64, 56),
    "fx_dash_dust": ("BURST_VFX/Dust/Dust_Medium_B_Standard.png", 32, 32, 32, 30),
    "fx_step_dust": ("BURST_VFX/Dust/Dust_Small_A_Standard.png", 24, 32, 16, 15),
    "fx_sparks": ("BURST_VFX/Sparks/Sparks_Small_A_Standard.png", 16, 16, 16, 12),
}

TRANSPARENT = (248, 0, 248)


def gb_art() -> pathlib.Path:
    return pathlib.Path(os.environ.get("GB_ART", ROOT.parent / "gameboy-art"))


def write_sheet(out_dir: pathlib.Path, name: str, w: int, h: int, frames: list[list[int]], palette: list) -> None:
    pixels = [p for f in frames for p in f]
    write_bmp4(out_dir / f"{name}.bmp", w, h * len(frames), pixels, palette)
    (out_dir / f"{name}.json").write_text(
        '{\n    "type": "sprite",\n    "height": %d,\n    "bpp_mode": "bpp_4"\n}\n' % h
    )


# ----------------------------------------------------------- pack import ---
def import_pack(out_dir: pathlib.Path = PACK_OUT) -> list[str]:
    """Convert the pack sheets that exist; returns the names written."""
    packs = gb_art() / "packs"
    if not packs.is_dir():
        return []
    from PIL import Image  # only needed when the pack is there

    out_dir.mkdir(parents=True, exist_ok=True)
    written = []
    for name, (rel, fw, w, h, base) in SHEETS.items():
        src = packs / rel
        if not src.is_file():
            continue
        dst = out_dir / f"{name}.bmp"
        if dst.exists() and dst.stat().st_mtime >= max(src.stat().st_mtime, pathlib.Path(__file__).stat().st_mtime):
            written.append(name)
            continue
        im = Image.open(src).convert("RGBA")
        sw, sh = im.size
        px = im.load()
        colours: list = []
        frames = []
        for i in range(sw // fw):
            frame = [0] * (w * h)
            ox = (w - fw) // 2
            oy = base - sh + 1 if sh <= base + 1 else 0
            for y in range(sh):
                for x in range(fw):
                    r, g, b, a = px[i * fw + x, y]
                    if a < 128:
                        continue
                    c = (r, g, b)
                    if c not in colours:
                        colours.append(c)
                    tx, ty = x + ox, y + oy
                    if 0 <= tx < w and 0 <= ty < h:
                        frame[ty * w + tx] = colours.index(c) + 1
            frames.append(frame)
        if len(colours) > 15:
            raise SystemExit(f"{rel}: {len(colours)} colours, 4bpp allows 15")
        write_sheet(out_dir, name, w, h, frames, [TRANSPARENT] + colours)
        written.append(name)
    return written


# -------------------------------------------------------------- stand-ins ---
WHITE, PALE, GOLD, EMBER, DEEP = 1, 2, 3, 4, 5
STANDIN_PAL = [TRANSPARENT, (255, 255, 240), (255, 232, 120), (248, 160, 48), (216, 88, 32), (136, 40, 24)]


class Frame:
    def __init__(self, w: int, h: int):
        self.w, self.h = w, h
        self.px = [0] * (w * h)

    def set(self, x: float, y: float, c: int) -> None:
        x, y = int(round(x)), int(round(y))
        if 0 <= x < self.w and 0 <= y < self.h:
            self.px[y * self.w + x] = c

    def blob(self, cx: float, cy: float, rx: float, ry: float, c: int) -> None:
        for y in range(int(cy - ry) - 1, int(cy + ry) + 2):
            for x in range(int(cx - rx) - 1, int(cx + rx) + 2):
                if ((x - cx) / max(rx, 0.1)) ** 2 + ((y - cy) / max(ry, 0.1)) ** 2 <= 1:
                    self.set(x, y, c)


def burst_frames() -> list[list[int]]:
    """An eruption of flame from the floor: column, crown, streaks, embers."""
    rng = random.Random(3)
    out = []
    for f in range(4):
        fr = Frame(32, 64)
        base = 56
        # tongues of flame: height peaks on frame 1, breaking up after
        tongues = [(-7, 0.7), (-3, 1.0), (1, 0.9), (5, 0.75), (8, 0.5)]
        for dx, k in tongues:
            hgt = [34, 44, 30, 0][f] * k
            width = [3.0, 3.5, 2.0, 0][f]
            for t in range(int(hgt)):
                y = base - t
                frac = t / max(hgt, 1)
                wob = math.sin(t * 0.45 + dx) * (1 + frac * 2)
                ww = width * (1 - frac * 0.8)
                col = WHITE if frac < 0.35 else PALE if frac < 0.6 else GOLD if frac < 0.85 else EMBER
                if f == 2 and rng.random() < 0.35:
                    continue
                for x in range(-int(ww), int(ww) + 1):
                    fr.set(16 + dx + wob + x, y, col)
        if f >= 2:
            for _ in range(10 if f == 2 else 7):
                x = 16 + rng.uniform(-12, 12)
                y = base - rng.uniform(6, 44 if f == 2 else 52)
                for t in range(rng.randint(2, 4)):
                    fr.set(x + t * 0.4, y - t, GOLD if f == 2 else EMBER)
        # scorched ring on the ground
        r = [6, 10, 13, 15][f]
        for a in range(0, 360, 8):
            fr.set(16 + r * math.cos(math.radians(a)), base + r * 0.35 * math.sin(math.radians(a)),
                   [PALE, GOLD, EMBER, DEEP][f])
        out.append(fr.px)
    return out


def dash_dust_frames() -> list[list[int]]:
    """A puff kicked out behind a dash (the hero moves right: puff to the left)."""
    out = []
    for f in range(3):
        fr = Frame(64, 32)
        grow = [0.6, 1.0, 1.2][f]
        col, rim = [(WHITE, PALE), (PALE, GOLD), (GOLD, EMBER)][f]
        for i, (dx, dy, r) in enumerate([(-2, 0, 6), (-10, -3, 5), (-17, -1, 4), (-23, -4, 3)]):
            if f == 2 and i % 2 == 0:
                continue
            fr.blob(34 + dx * grow, 24 + dy, r * grow + 1, (r * grow + 1) * 0.6, rim)
            fr.blob(34 + dx * grow, 24 + dy - 1, r * grow, r * grow * 0.55, col)
        out.append(fr.px)
    return out


def step_dust_frames() -> list[list[int]]:
    out = []
    for f in range(3):
        fr = Frame(32, 16)
        r = [2.5, 3.5, 3][f]
        for dx in (-5, 5):
            if f == 2:
                fr.set(16 + dx * 1.4, 12, GOLD)
                continue
            fr.blob(16 + dx * (1 + f * 0.3), 12 - f, r + 0.6, (r + 0.6) * 0.6, GOLD)
            fr.blob(16 + dx * (1 + f * 0.3), 12 - f, r, r * 0.5, PALE if f == 0 else WHITE)
        out.append(fr.px)
    return out


def sparks_frames() -> list[list[int]]:
    out = []
    for f in range(5):
        fr = Frame(16, 16)
        for a in (20, 70, 115, 160, 250, 300):
            d0, d1 = 1 + f * 1.4, 3 + f * 1.6
            col = WHITE if f < 2 else GOLD if f < 4 else EMBER
            for t in range(4):
                d = d0 + (d1 - d0) * t / 3
                fr.set(8 + d * math.cos(math.radians(a)), 8 - d * math.sin(math.radians(a)), col)
        out.append(fr.px)
    return out


def standins() -> None:
    for name, frames in (("fx_burst", burst_frames()), ("fx_dash_dust", dash_dust_frames()),
                         ("fx_step_dust", step_dust_frames()), ("fx_sparks", sparks_frames())):
        _, _, w, h, _ = SHEETS[name]
        if name == "fx_dash_dust":
            w = 64  # the stand-in trails further; same height and base row, so the same lift
        write_sheet(GFX, name, w, h, frames, STANDIN_PAL)
        print(f"wrote graphics/{name}.bmp")


if __name__ == "__main__":
    if sys.argv[1:] == ["standins"]:
        standins()
    else:
        print("imported: " + (", ".join(import_pack()) or "nothing (pack not found)"))
