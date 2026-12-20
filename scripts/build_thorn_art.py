#!/usr/bin/env python3
"""Stand-in thorn art for Thornhide's fight, drawn in code.

    graphics/thorn_shard.bmp  16x16, 2 frames: a thorn cluster thrown out by
                              the stomp ring (the two frames spin it)
    graphics/thorn_patch.bmp  32x32, 3 frames: thorns bursting from the
                              arena floor after the half-health roar:
                              0 cracked ground (warning), 1 sprouting,
                              2 grown (hurts). The ground point is 8 px
                              below the sprite's centre.

Placeholders until real art replaces them; keep sizes and frame order.

    npm run art:thorns
"""
import json
import math
import os
import random

from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
GFX = os.path.join(ROOT, "graphics")

PALETTE = [
    (248, 0, 248),     # 0 transparent
    (24, 16, 16),      # 1 outline
    (40, 56, 32),      # 2 dark green
    (64, 92, 44),      # 3 mid green
    (104, 136, 60),    # 4 light green
    (64, 40, 28),      # 5 dark bark
    (104, 68, 44),     # 6 bark
    (150, 104, 64),    # 7 light bark
    (232, 216, 176),   # 8 thorn bone
    (200, 176, 130),   # 9 thorn shade
    (52, 36, 32),      # 10 crack dark
    (96, 72, 56),      # 11 crack light
    (176, 48, 40),     # 12 warning red
    (0, 0, 0), (0, 0, 0), (0, 0, 0),
]


def new(size, frames):
    im = Image.new("P", (size, size * frames), 0)
    im.putpalette([c for rgb in PALETTE for c in rgb] + [0] * (768 - 48))
    return im


def outline(px, x0, y0, w, h):
    """Dark outline around every filled pixel of one frame."""
    filled = {(x, y) for x in range(w) for y in range(h) if px[x0 + x, y0 + y] not in (0, 1)}
    for x, y in filled:
        for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            nx, ny = x + dx, y + dy
            if 0 <= nx < w and 0 <= ny < h and (nx, ny) not in filled and px[x0 + nx, y0 + ny] == 0:
                px[x0 + nx, y0 + ny] = 1


def line(px, x0, y0, x1, y1, c, ox=0, oy=0, w=999, h=999):
    n = max(abs(x1 - x0), abs(y1 - y0), 1)
    for i in range(n + 1):
        x = round(x0 + (x1 - x0) * i / n)
        y = round(y0 + (y1 - y0) * i / n)
        if 0 <= x < w and 0 <= y < h:
            px[ox + x, oy + y] = c


def shard():
    im = new(16, 2)
    px = im.load()
    for f in range(2):
        oy = f * 16
        cx, cy = 7.5, 7.5
        # Spikes: bone tips on a bark core, rotated 22.5 degrees on frame 1.
        for k in range(6):
            a = math.radians(k * 60 + f * 30)
            tx, ty = cx + math.cos(a) * 6.5, cy + math.sin(a) * 6.5
            line(px, round(cx), round(cy), round(tx), round(ty), 9, 0, oy, 16, 16)
            px[round(tx), oy + round(ty)] = 8
        for y in range(16):
            for x in range(16):
                if (x - cx) ** 2 + (y - cy) ** 2 <= 7:
                    px[x, oy + y] = 6 if (x + y) % 3 else 5
        px[6, oy + 6] = 7
        outline(px, 0, oy, 16, 16)
    return im


def patch():
    im = new(32, 3)
    px = im.load()
    rng = random.Random(7)
    gx, gy = 16, 24          # ground point in the frame
    # The diamond footprint on the floor (2:1 isometric), about 28 x 14.
    def in_diamond(x, y, rx=13, ry=6.5):
        return abs(x - gx) / rx + abs(y - gy) / ry <= 1
    spikes = [(gx + rng.randint(-10, 10), gy + rng.randint(-4, 4)) for _ in range(9)]
    spikes = [(x, y) for x, y in spikes if in_diamond(x, y, 12, 6)]
    for f in range(3):
        oy = f * 32
        # Churned earth.
        for y in range(32):
            for x in range(32):
                if in_diamond(x, y):
                    px[x, oy + y] = 10 if (x * 7 + y * 3) % 5 == 0 else 11 if f == 0 else 5
        if f == 0:
            # Warning: red cracks radiating from the middle.
            for k in range(5):
                a = math.radians(k * 72 + 10)
                line(px, gx, gy, round(gx + math.cos(a) * 11), round(gy + math.sin(a) * 5.5), 12, 0, oy, 32, 32)
        else:
            tall = 6 if f == 1 else 14
            for i, (x, y) in enumerate(sorted(spikes, key=lambda p: p[1])):
                hgt = tall - (i % 3) * (2 if f == 1 else 3)
                lean = (i % 3) - 1
                # Stem, then a bone tip; leaves on the grown frame.
                line(px, x, y, x + lean, y - hgt, 6, 0, oy, 32, 32)
                line(px, x + 1, y, x + 1 + lean, y - hgt + 2, 5, 0, oy, 32, 32)
                if 0 <= y - hgt - 1 < 32:
                    px[x + lean, oy + y - hgt - 1] = 8
                px[x + lean, oy + y - hgt] = 9
                if f == 2:
                    for s in (hgt // 3, 2 * hgt // 3):
                        side = 1 if (i + s) % 2 else -1
                        px[x + lean // 2 + side, oy + y - s] = 3 if i % 2 else 4
                        px[x + lean // 2 + side * 2, oy + y - s - 1] = 8
        outline(px, 0, oy, 32, 32)
    return im


def save(im, name, size):
    im.save(os.path.join(GFX, name + ".bmp"))
    with open(os.path.join(GFX, name + ".json"), "w") as f:
        json.dump({"type": "sprite", "height": size, "bpp_mode": "bpp_4"}, f, indent=4)
        f.write("\n")


def main():
    save(shard(), "thorn_shard", 16)
    save(patch(), "thorn_patch", 32)
    print("wrote graphics/thorn_shard.bmp and graphics/thorn_patch.bmp")


if __name__ == "__main__":
    main()
