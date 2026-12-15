#!/usr/bin/env python3
"""Endless floor for the Movement Lab: graphics/lab_floor.bmp.

A 256x256 2:1 isometric checkerboard that tiles seamlessly, so the lab can
scroll forever with the hero. Same world-to-map mapping as the arena
(scripts/make_standins.py arena_bg): 16-unit tiles, with a brighter marker
tile every 8 tiles so speed reads at a glance.
"""

from __future__ import annotations

import math
import pathlib
import sys

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
from gba_bmp import write_bmp4  # noqa: E402
from make_standins import BG_PAL, GFX  # noqa: E402

W, TILE = 256, 16


def main() -> None:
    px = [0] * (W * W)
    for my in range(W):
        for mx in range(W):
            dx = mx - 128
            dy = my - 128 - 8
            wx, wy = dx / 2 + dy, dy - dx / 2
            tx, ty = math.floor(wx / TILE), math.floor(wy / TILE)
            fx, fy = wx - tx * TILE, wy - ty * TILE
            shade = 7 if (tx + ty) % 2 else 6
            if tx % 8 == 0 and ty % 8 == 0:
                shade = 8
            if fx < 1.0 or fy < 1.0:
                c = 5
            elif fx < 2.0 or fy < 2.0:
                c = min(shade + 1, 8)
            else:
                c = shade
            px[my * W + mx] = c
    write_bmp4(GFX / "lab_floor.bmp", W, W, px, BG_PAL)
    (GFX / "lab_floor.json").write_text('{\n    "type": "regular_bg",\n    "bpp_mode": "bpp_4_manual"\n}\n')
    print("wrote graphics/lab_floor.bmp")


if __name__ == "__main__":
    main()
