"""Small repeating chain texture, using the hero's existing gold ramp."""
import math
from PIL import Image
from install_combat_art import save_sprite

ANGLES = 64
SPAN = 24


def make_chain(palette):
    tile = Image.new('P', (32, 32))
    # Four interlocked links. Transparency remains visible through each eye.
    for x in range(4, 28, 6):
        colors = {'.': 0, 'H': 15, 'g': 10, 'd': 1, 's': 11}
        for y, row in enumerate(['.HHHH.', 'sH..gd', '.gggg.']):
            for column, pixel in enumerate(row):
                tile.putpixel((x + column, 15 + y), colors[pixel])
    tile.putpalette([v for rgb in palette for v in rgb] + [0] * (768 - 48))
    sheet = Image.new('P', (32, 32 * ANGLES))
    sheet.putpalette(tile.getpalette())
    frames = []
    for angle in range(ANGLES):
        frame = tile.rotate(angle * 360 / ANGLES, Image.Resampling.NEAREST, center=(16, 16))
        frames.append(frame)
        sheet.paste(frame, (0, angle * 32))
    save_sprite('vfx_chain', sheet, palette, 32)
    return frames


def chain_points(start, end, returning):
    dx, dy = end[0] - start[0], end[1] - start[1]
    length = math.hypot(dx, dy)
    count = max(1, math.ceil(length / 22))
    sag = min(5, length / 16) if returning else 0
    for i in range(count):
        t = (i + .5) / count
        angle = math.degrees(math.atan2(-(dy + 4 * sag * (1 - 2 * t)), dx)) % 360
        yield (start[0] + dx * t, start[1] + dy * t + 4 * sag * t * (1 - t),
               round(angle * ANGLES / 360) % ANGLES)
