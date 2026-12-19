#!/usr/bin/env python3
"""Stand-in card art (docs/CARDS.md), drawn in code.

Writes two 4bpp sprite sheets, one frame per tier (Common, Uncommon, Rare,
Epic, Ultra-rare):

    graphics/card.bmp       16x16: the card lying on the ground
    graphics/card_face.bmp  32x32: the face shown when you pick one up; the
                            kind's 16x16 icon is drawn over its middle

Placeholders until hand-drawn card art replaces them; keep the frame order
and sizes so the game code doesn't change.

    python scripts/build_card_art.py
"""
import json
import os

from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
GFX = os.path.join(ROOT, "graphics")

PALETTE = [
    (248, 0, 248),     # 0 transparent
    (16, 8, 24),       # 1 outline
    (40, 32, 56),      # 2 body dark
    (64, 52, 84),      # 3 body mid
    (200, 200, 210),   # 4 common light
    (120, 120, 136),   # 5 common dark
    (120, 220, 110),   # 6 uncommon light
    (40, 130, 60),     # 7 uncommon dark
    (110, 170, 255),   # 8 rare light
    (40, 80, 190),     # 9 rare dark
    (210, 120, 255),   # 10 epic light
    (120, 50, 170),    # 11 epic dark
    (255, 220, 90),    # 12 ultra light
    (190, 130, 30),    # 13 ultra dark
    (248, 248, 240),   # 14 highlight
    (88, 76, 112),     # 15 body light
]
TIER_LIGHT = [4, 6, 8, 10, 12]
TIER_DARK = [5, 7, 9, 11, 13]


def rect(px, x0, y0, x1, y1, c):
    for y in range(y0, y1 + 1):
        for x in range(x0, x1 + 1):
            px[x, y] = c


def card(px, ox, oy, x0, y0, x1, y1, tier, face):
    light, dark = TIER_LIGHT[tier], TIER_DARK[tier]
    # Rounded outline.
    rect(px, ox + x0 + 1, oy + y0, ox + x1 - 1, oy + y1, 1)
    rect(px, ox + x0, oy + y0 + 1, ox + x1, oy + y1 - 1, 1)
    # Tier border: light outside, dark inside.
    rect(px, ox + x0 + 1, oy + y0 + 1, ox + x1 - 1, oy + y1 - 1, light)
    rect(px, ox + x0 + 2, oy + y0 + 2, ox + x1 - 2, oy + y1 - 2, dark)
    # Body.
    rect(px, ox + x0 + 3, oy + y0 + 3, ox + x1 - 3, oy + y1 - 3, 2)
    if face:
        # A lighter band at the top, a sheen on the border, tier pips below.
        rect(px, ox + x0 + 3, oy + y0 + 3, ox + x1 - 3, oy + y0 + 5, 3)
        rect(px, ox + x0 + 3, oy + y0 + 3, ox + x1 - 3, oy + y0 + 3, 15)
        px[ox + x0 + 2, oy + y0 + 2] = 14
        px[ox + x0 + 1, oy + y0 + 2] = 14
        cx = ox + (x0 + x1) // 2
        pips = tier + 1
        start = cx - (pips * 3 - 1) // 2
        for i in range(pips):
            x = start + i * 3
            rect(px, x, oy + y1 - 5, x + 1, oy + y1 - 4, light)
        # Corner gems.
        for gx, gy in ((x0 + 4, y0 + 4), (x1 - 4, y0 + 4)):
            px[ox + gx, oy + gy] = light
    else:
        # A small gem in the middle so the tier reads at a glance.
        cx, cy = ox + (x0 + x1) // 2, oy + (y0 + y1) // 2
        rect(px, cx - 1, cy - 1, cx, cy, light)
        px[cx - 1, cy - 1] = 14
        px[ox + x0 + 1, oy + y0 + 2] = 14


def sheet(name, size, box, face):
    im = Image.new("P", (size, size * 5), 0)
    im.putpalette([c for rgb in PALETTE for c in rgb] + [0] * (768 - 48))
    px = im.load()
    for tier in range(5):
        card(px, 0, tier * size, *box, tier, face)
    im.save(os.path.join(GFX, name + ".bmp"))
    with open(os.path.join(GFX, name + ".json"), "w") as f:
        json.dump({"type": "sprite", "height": size, "bpp_mode": "bpp_4"}, f, indent=4)
        f.write("\n")


def main():
    sheet("card", 16, (3, 1, 12, 14), False)
    sheet("card_face", 32, (5, 1, 26, 30), True)
    print("wrote graphics/card.bmp and graphics/card_face.bmp")


if __name__ == "__main__":
    main()
