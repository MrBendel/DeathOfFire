#!/usr/bin/env python3
"""Writes graphics/collision_dot.bmp/.json: the dots of the collision overlay
(B+SELECT in a run): frame 0 wall or low solid (cyan), frame 1 pit ledge
(orange). 8x8 frames stacked vertically; a 2x2 dot with a dark rim."""
import json
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
PALETTE = [(248, 0, 248), (16, 16, 24), (0, 240, 255), (255, 150, 0)]


def main():
    img = Image.new("P", (8, 16), 0)
    flat = [c for rgb in PALETTE for c in rgb]
    img.putpalette(flat + [0] * (768 - len(flat)))
    for frame, colour in enumerate((2, 3)):
        top = frame * 8
        for y in range(2, 6):
            for x in range(2, 6):
                img.putpixel((x, top + y), 1)
        for y in range(3, 5):
            for x in range(3, 5):
                img.putpixel((x, top + y), colour)
    img.save(ROOT / "graphics" / "collision_dot.bmp")
    with open(ROOT / "graphics" / "collision_dot.json", "w", newline="\n") as fh:
        json.dump({"type": "sprite", "height": 8, "bpp_mode": "bpp_4"}, fh, indent=4)
        fh.write("\n")


if __name__ == "__main__":
    main()
