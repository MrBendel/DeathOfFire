"""Original sprites for room atmosphere particles.

Writes graphics/ambient.bmp/.json: 8x8 frames stacked vertically.
  0-3 Forest autumn leaf spinning: flat, tilted, edge-on, tilted the other way
  4-6 Pollen mote: bright, dim, faint
Run: python scripts/make_ambient_sprites.py
"""
import json
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
PALETTE = [
    (255, 0, 255),   # 0 transparent
    (72, 40, 16),    # 1 leaf outline, dark brown
    (184, 96, 32),   # 2 rust
    (232, 160, 56),  # 3 amber
    (255, 216, 112), # 4 gold vein
    (255, 248, 200), # 5 hot white
    (255, 224, 120), # 6 warm yellow
    (200, 144, 56),  # 7 amber
]

FRAMES = [
"""
........
....11..
..11331.
.1233321
1233421.
.12221..
..11....
........
""",
"""
........
.....11.
....1331
...13421
..13321.
.1221...
.11.....
........
""",
"""
........
......1.
.....13.
....142.
...132..
..121...
.11.....
........
""",
"""
........
.11.....
1331....
12431...
.12331..
...1221.
.....11.
........
""",
"""
........
...66...
..6556..
.655556.
.655556.
..6556..
...66...
........
""",
"""
........
........
...77...
..7667..
..7667..
...77...
........
........
""",
"""
........
........
........
...77...
...77...
........
........
........
""",
]


def main():
    img = Image.new("P", (8, 8 * len(FRAMES)), 0)
    flat = [c for rgb in PALETTE for c in rgb]
    img.putpalette(flat + [0] * (768 - len(flat)))
    for f, art in enumerate(FRAMES):
        rows = art.strip("\n").split("\n")
        assert len(rows) == 8 and all(len(r) == 8 for r in rows), f
        for y, row in enumerate(rows):
            for x, ch in enumerate(row):
                if ch != ".":
                    img.putpixel((x, f * 8 + y), int(ch))
    img.save(ROOT / "graphics" / "ambient.bmp")
    with open(ROOT / "graphics" / "ambient.json", "w", newline="\n") as fh:
        json.dump({"type": "sprite", "height": 8, "bpp_mode": "bpp_4"}, fh, indent=4)
        fh.write("\n")


if __name__ == "__main__":
    main()
