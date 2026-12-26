"""Draws graphics/level_pips.bmp: the five room pips of a level as one 32x8
sprite, a frame for each count lit. One sprite, not five, as fights use up
nearly all 128. Colours are those of graphics/pip.bmp, so they share a palette."""
import json
from pathlib import Path
from PIL import Image

ROOT = Path(__file__).resolve().parent.parent / "graphics"
pip = Image.open(ROOT / "pip.bmp")
assert pip.mode == "P"
light, dark = (pip.crop((0, 8 * i, 8, 8 * i + 8)) for i in (0, 1))


def main_colour(im):
    counts = [n for n in im.histogram()[1:]]
    return 1 + counts.index(max(counts))


def edge_colour(im):
    box = [im.getpixel((x, y)) for y in range(8) for x in range(8) if im.getpixel((x, y))]
    return min(set(box), key=lambda c: sum(pip.getpalette()[c * 3:c * 3 + 3]))


SHAPE = ["..#..", ".#o#.", "#ooo#", ".#o#.", "..#.."]
sheet = Image.new("P", (32, 40), 0)
sheet.putpalette(pip.getpalette())
for lit in range(1, 6):
    for i in range(5):
        fill, edge = main_colour(light if i < lit else dark), edge_colour(dark)
        for y, row in enumerate(SHAPE):
            for x, c in enumerate(row):
                if c != ".":
                    sheet.putpixel((1 + i * 6 + x, (lit - 1) * 8 + 1 + y), fill if c == "o" else edge)
sheet.save(ROOT / "level_pips.bmp")
(ROOT / "level_pips.json").write_text(json.dumps({"type": "sprite", "height": 8, "bpp_mode": "bpp_4"}, indent=4) + "\n")
