"""Native sheets for the camp card workshop (src/dof_workshop_scene.cpp).

Built from Codex's original workshop skin (scripts/package_card_handoff.py):
the same 16-colour palette and shapes, cut to sizes the GBA can draw without
stretching a panel's rounded rim:

  card_ui_symbols  16x16  gem, spark, arrow, lock (Codex's, unchanged)
  card_ui_buttons  32x16  the card screen's buttons with their words drawn in:
                          for each word, five styles of a left and a right
                          half, 24 pixels apart (they share the middle)
  card_ui_select   32x32  the lavender ring behind the chosen card
  card_ui_meter    8x8    growth meter: left cap, right cap, then a middle
                          segment with 0..8 pixels of mint fill, then the same
                          in lavender (the level-up flash)
  card_bladesong   16x16  Bladesong's icon: Codex's blade-and-eye composite
  card_ui_stats    16x16  placeholder stat icons in card_stat order (run
                          speed, dash speed, dash length, recharge, damage,
                          critical, hearts, dodge, knife, Embers), the same
                          dimmed for locked attributes, then a small lock.
                          Placeholders until Codex draws the real ones.
  card_ui_bubble   64x32  the pop-up: left end, middle (repeats), right end
  card_ui_pointer  16x8   the pop-up's arrow, pointing up at its icon
  card_workshop_bg 256x256 regular BG: the midnight workshop backdrop

Run: python scripts/build_card_workshop_ui.py
"""
import json
from pathlib import Path

from PIL import Image, ImageDraw

from gba_bmp import write_bmp4
from package_card_handoff import PALETTE, skin, OUT

ROOT = Path(__file__).resolve().parents[1]
GFX = ROOT / 'graphics'


def blank(size):
    im = Image.new('P', size, 0)
    im.putpalette([v for c in PALETTE for v in c] + [0] * 720)
    return im


def save_sheet(name, frames, size, kind='sprite'):
    atlas = blank((size[0], size[1] * len(frames)))
    for i, im in enumerate(frames):
        atlas.paste(im, (0, i * size[1]))
    write_bmp4(GFX / f'{name}.bmp', *atlas.size, list(atlas.tobytes()), PALETTE)
    meta = {'type': kind, 'bpp_mode': 'bpp_4'}
    if kind == 'sprite':
        meta = {'type': 'sprite', 'width': size[0], 'height': size[1], 'bpp_mode': 'bpp_4'}
    (GFX / f'{name}.json').write_text(json.dumps(meta, indent=2) + '\n')


# The buttons' words, in the workshop's order (button in dof_workshop_scene.cpp).
BUTTONS = ['Enhance', 'Awaken', 'Fuse', 'Scrap']

# Fill, rim, top light, lettering, and the light caught under each letter:
# ready, chosen Enhance (mint), chosen (lavender), can't be used (dark), and
# chosen but can't be used (dark with a lavender rim). The lettering is a
# shade of the button's own colour, never the screen's cream with a shadow.
STYLES = [(4, 6, 5, 8, None), (13, 14, 14, 1, 14), (10, 11, 11, 1, 11),
          (2, 4, 3, 5, None), (2, 11, 3, 6, None)]
BUTTON_WIDTH = 56


def lettering(word):
    """The word's pixels in the game font, without its shadow: (x, y) with the
    capitals' top row at 0."""
    font = Image.open(GFX / 'dof_font.bmp')
    pixels = []
    x = 0
    for ch in word:
        cell = (ord(ch) - 33) * 16
        body = [(gx, gy) for gy in range(16) for gx in range(8) if font.getpixel((gx, cell + gy)) >= 3]
        pixels += [(x + gx, gy - 5) for gx, gy in body]
        x += max(gx for gx, _ in body) + 2
    return pixels, x - 1


def buttons():
    # Fifteen rows tall, so the seven-row capitals have four clear above and
    # below. The halves share their middle eight columns.
    frames = []
    for word in BUTTONS:
        pixels, width = lettering(word)
        left = (BUTTON_WIDTH - width) // 2
        for fill, rim, light, ink, glint in STYLES:
            im = blank((BUTTON_WIDTH, 16))
            d = ImageDraw.Draw(im)
            d.rounded_rectangle((0, 0, BUTTON_WIDTH - 1, 14), radius=4, fill=fill, outline=rim)
            d.line((4, 1, BUTTON_WIDTH - 5, 1), fill=light)
            if glint is not None:
                for x, y in pixels:
                    im.putpixel((left + x, 4 + y + 1), glint)
            for x, y in pixels:
                im.putpixel((left + x, 4 + y), ink)
            frames.append(im.crop((0, 0, 32, 16)))
            frames.append(im.crop((BUTTON_WIDTH - 32, 0, BUTTON_WIDTH, 16)))
    save_sheet('card_ui_buttons', frames, (32, 16))


def select_ring():
    im = blank((32, 32))
    d = ImageDraw.Draw(im)
    d.rounded_rectangle((2, 0, 29, 31), radius=5, fill=10, outline=11)
    d.rounded_rectangle((5, 3, 26, 28), radius=3, fill=9)
    save_sheet('card_ui_select', [im], (32, 32))


def meter():
    frames = []
    cap = blank((8, 8))
    d = ImageDraw.Draw(cap)
    d.rounded_rectangle((0, 0, 11, 7), radius=2, fill=1, outline=6)
    d.rectangle((2, 2, 7, 5), fill=2)
    frames.append(cap)
    frames.append(cap.transpose(Image.Transpose.FLIP_LEFT_RIGHT))
    for fill, shine in ((13, 14), (10, 11)):
        for px in range(9):
            im = blank((8, 8))
            d = ImageDraw.Draw(im)
            d.rectangle((0, 0, 7, 7), fill=1)
            d.line((0, 0, 7, 0), fill=6)
            d.line((0, 7, 7, 7), fill=6)
            d.rectangle((0, 2, 7, 5), fill=2)
            if px:
                d.rectangle((0, 2, px - 1, 5), fill=fill)
                d.line((0, 2, px - 1, 2), fill=shine)
            frames.append(im)
    save_sheet('card_ui_meter', frames, (8, 8))


def backdrop():
    im = blank((256, 256))
    d = ImageDraw.Draw(im)
    d.rectangle((0, 0, 255, 255), fill=1)
    # Header strip and the main panel, drawn at their real size (no stretching).
    d.rounded_rectangle((4, 4, 235, 22), radius=4, fill=3, outline=5)
    d.line((8, 5, 231, 5), fill=6)
    d.rounded_rectangle((4, 26, 235, 155), radius=5, fill=2, outline=4)
    d.line((9, 27, 230, 27), fill=5)
    write_bmp4(GFX / 'card_workshop_bg.bmp', 256, 256, list(im.tobytes()), PALETTE)
    (GFX / 'card_workshop_bg.json').write_text(json.dumps({'type': 'regular_bg', 'bpp_mode': 'bpp_4'}, indent=2) + '\n')


def symbols_and_bladesong():
    OUT.mkdir(parents=True, exist_ok=True)
    skin()      # writes Codex's sheets into build/card-handoff/native
    native = OUT / 'native'
    for ext in ('bmp', 'json'):
        (GFX / f'card_ui_symbols.{ext}').write_bytes((native / f'card_ui_symbols.{ext}').read_bytes())
    # Bladesong: Codex's composite of the Sharp Edge blade and Keen Eye eye.
    with Image.open(GFX / 'card_icons.bmp') as source:
        fusion = Image.new('P', (16, 16), 0)
        fusion.putpalette(source.getpalette())
        fusion.paste(source.crop((0, 64, 16, 80)).resize((8, 14), Image.Resampling.NEAREST), (0, 1))
        fusion.paste(source.crop((0, 80, 16, 96)).resize((8, 14), Image.Resampling.NEAREST), (8, 1))
        palette = [tuple(source.getpalette()[i * 3:i * 3 + 3]) for i in range(16)]
    write_bmp4(GFX / 'card_bladesong.bmp', 16, 16, list(fusion.tobytes()), palette)
    (GFX / 'card_bladesong.json').write_text(json.dumps({'type': 'sprite', 'width': 16, 'height': 16, 'bpp_mode': 'bpp_4'}, indent=2) + '\n')


# Placeholder stat icons. Palette: 1 navy, 5-7 blue-greys, 8 white,
# 9-11 lavenders, 12-14 mints, 15 cream.
def stat_icons():
    def icon(draw):
        im = blank((16, 16))
        draw(ImageDraw.Draw(im))
        return im

    def run_speed(d):        # two chevrons: >>
        for x in (2, 8):
            d.line((x, 3, x + 5, 8), fill=13, width=2)
            d.line((x + 5, 8, x, 13), fill=13, width=2)

    def dash_speed(d):       # lightning bolt
        d.polygon([(9, 1), (3, 9), (7, 9), (5, 15), (13, 6), (9, 6), (11, 1)], fill=15)

    def dash_length(d):      # long arrow with a tail
        d.line((1, 8, 12, 8), fill=13, width=2)
        d.polygon([(10, 4), (15, 8), (10, 12)], fill=14)
        d.line((1, 5, 4, 5), fill=7)
        d.line((1, 11, 4, 11), fill=7)

    def recharge(d):         # circular arrow
        d.arc((2, 2, 13, 13), 40, 330, fill=13, width=2)
        d.polygon([(11, 1), (15, 5), (10, 6)], fill=14)

    def damage(d):           # sword
        d.line((3, 13, 12, 4), fill=8, width=2)
        d.line((12, 4, 14, 2), fill=8)
        d.line((2, 9, 7, 14), fill=15, width=2)
        d.point((2, 14), fill=15)

    def critical(d):         # four-point burst
        d.polygon([(8, 0), (10, 6), (16, 8), (10, 10), (8, 16), (6, 10), (0, 8), (6, 6)], fill=15)
        d.rectangle((7, 7, 8, 8), fill=8)

    def hearts(d):           # heart
        d.ellipse((1, 3, 8, 10), fill=10)
        d.ellipse((7, 3, 14, 10), fill=10)
        d.polygon([(1, 7), (14, 7), (8, 14)], fill=10)
        d.point((4, 5), fill=11)

    def dodge(d):            # shield
        d.polygon([(2, 2), (13, 2), (13, 8), (8, 14), (2, 8)], fill=6, outline=7)
        d.line((8, 3, 8, 12), fill=7)

    def knife(d):            # thrown knife with motion lines
        d.polygon([(6, 10), (13, 3), (14, 4), (8, 11)], fill=8)
        d.line((3, 13, 6, 10), fill=15, width=2)
        d.line((1, 6, 5, 6), fill=6)
        d.line((2, 9, 4, 9), fill=6)

    def embers(d):           # flame
        d.polygon([(8, 1), (13, 8), (12, 13), (8, 15), (4, 13), (3, 8), (6, 6)], fill=15)
        d.polygon([(8, 7), (10, 11), (8, 14), (6, 11)], fill=8)

    icons = [icon(f) for f in (run_speed, dash_speed, dash_length, recharge, damage,
                               critical, hearts, dodge, knife, embers)]
    # Dimmed copies for locked attributes: every colour steps down to grey-blue.
    dim = {8: 6, 7: 5, 6: 4, 15: 6, 14: 5, 13: 5, 12: 4, 11: 5, 10: 4, 9: 3}
    dimmed = []
    for im in icons:
        d = im.copy()
        d.putdata([dim.get(v, v) for v in im.getdata()])
        dimmed.append(d)
    lock = blank((16, 16))
    d = ImageDraw.Draw(lock)
    d.rectangle((9, 7, 15, 15), fill=1)
    d.arc((10, 4, 14, 10), 180, 360, fill=7)
    d.rectangle((10, 9, 14, 14), fill=7)
    d.point((12, 11), fill=1)
    save_sheet('card_ui_stats', icons + dimmed + [lock], (16, 16))


def bubble():
    # A 24-pixel-tall pop-up: lavender rim, button-blue fill. The middle piece
    # is flat, so it repeats or overlaps to make any width.
    whole = blank((192, 32))
    d = ImageDraw.Draw(whole)
    d.rounded_rectangle((0, 4, 191, 29), radius=5, fill=4, outline=11)
    d.line((5, 5, 186, 5), fill=6)
    frames = [whole.crop((0, 0, 64, 32)), whole.crop((64, 0, 128, 32)), whole.crop((128, 0, 192, 32))]
    save_sheet('card_ui_bubble', frames, (64, 32))
    pointer = blank((16, 8))
    d = ImageDraw.Draw(pointer)
    d.polygon([(3, 8), (8, 2), (13, 8)], fill=4, outline=11)
    d.line((4, 7, 12, 7), fill=4)      # opens into the bubble's fill
    save_sheet('card_ui_pointer', [pointer], (16, 8))


def main():
    symbols_and_bladesong()
    stat_icons()
    bubble()
    buttons()
    select_ring()
    meter()
    backdrop()
    print('card workshop UI sheets written to graphics/')


if __name__ == '__main__':
    main()
