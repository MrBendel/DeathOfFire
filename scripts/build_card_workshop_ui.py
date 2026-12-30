"""Native sheets for the camp card workshop (src/dof_workshop_scene.cpp).

Built from Codex's original workshop skin (scripts/package_card_handoff.py):
the same 16-colour palette and shapes, cut to sizes the GBA can draw without
stretching a panel's rounded rim:

  card_ui_symbols  16x16  gem, spark, arrow, lock (Codex's, unchanged)
  card_ui_hand     16x16  the menu cursor
  card_ui_keys     16x16  the console's A, B, L and R for the help bar
  card_ui_badges   16x16  on a card: can be enhanced, can be awakened, in hand
  card_ui_pills    32x16  SELECT and START, for the hand screen's header
  card_ui_slot     32x32  an empty place in the hand
  card_ui_meter    8x8    growth meter: left cap, right cap, then a middle
                          segment with 0..8 pixels of mint fill, then the same
                          in lavender (the level-up flash)
  card_bladesong   16x16  Bladesong's icon: Codex's blade-and-eye composite
  card_ui_stats    16x16  placeholder stat icons in card_stat order (run
                          speed, dash speed, dash length, recharge, damage,
                          critical, hearts, dodge, projectile damage, Embers,
                          extra projectile), the same
                          dimmed for locked attributes, then a small lock.
                          Placeholders until Codex draws the real ones.
  card_ui_bubble   64x32  the pop-up: left end, middle (repeats), right end
  card_ui_pointer  16x8   the pop-up's arrow, pointing up at its icon
  menu_ui_pip      8x8    an upgrade level at the Hearth: empty, bought
  card_workshop_bg, card_workshop_card_bg, card_hand_bg  256x256 regular BGs: the windows
  menu_pause_bg, menu_hearth_bg   the same for the pause menu and the Hearth
  menu_camp_bg, menu_camp_open_bg  drawn over the camp: see-through between
                          the windows, with the camp menu closed and open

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


def hand():
    # The menu cursor: a pointing hand, its fingertip at the right edge.
    rows = ['................', '................', '................', '...1111.........',
            '..188881111111..', '.18888888888881.', '.18888888888871.', '.1888888811111..',
            '.18888888881....', '.1888888711.....', '.1888888881.....', '.188888711......',
            '..17777771......', '...111111.......', '................', '................']
    im = blank((16, 16))
    for y, row in enumerate(rows):
        for x, ch in enumerate(row):
            if ch != '.':
                im.putpixel((x, y), int(ch))
    save_sheet('card_ui_hand', [im], (16, 16))


def keys():
    # The console's buttons for the help bar and header: A, B, L, R.
    letters = {
        'A': ['.##.', '#..#', '####', '#..#', '#..#'],
        'B': ['###.', '#..#', '###.', '#..#', '###.'],
        'L': ['#...', '#...', '#...', '#...', '####'],
        'R': ['###.', '#..#', '###.', '#.#.', '#..#'],
    }
    frames = []
    for name, rows in letters.items():
        im = blank((16, 16))
        d = ImageDraw.Draw(im)
        if name in 'AB':
            fill, rim = (13, 14) if name == 'A' else (10, 11)
            d.ellipse((2, 2, 13, 13), fill=fill, outline=rim)
        else:
            d.rounded_rectangle((1, 3, 14, 12), radius=3, fill=7, outline=8)
        for y, row in enumerate(rows):
            for x, ch in enumerate(row):
                if ch == '#':
                    im.putpixel((6 + x, 5 + y + (1 if name in 'AB' else 0)), 1)
        frames.append(im)
    save_sheet('card_ui_keys', frames, (16, 16))


def badges():
    # On a card in the collection: a mint arrow (can be enhanced) and a gem
    # (an attribute can be awakened).
    up = blank((16, 16))
    d = ImageDraw.Draw(up)
    d.polygon([(8, 2), (14, 8), (11, 8), (11, 13), (5, 13), (5, 8), (2, 8)], fill=13, outline=1)
    d.line((8, 4, 5, 7), fill=14)
    gem = blank((16, 16))
    d = ImageDraw.Draw(gem)
    d.polygon([(8, 2), (13, 7), (8, 14), (3, 7)], fill=10, outline=1)
    d.line((8, 4, 5, 7), fill=11)
    d.line((8, 5, 6, 7), fill=8)
    tick = blank((16, 16))      # on the hand screen: this card is in the hand
    d = ImageDraw.Draw(tick)
    d.ellipse((2, 2, 13, 13), fill=13, outline=1)
    d.line((5, 8, 7, 10), fill=1, width=2)
    d.line((7, 10, 11, 5), fill=1, width=2)
    save_sheet('card_ui_badges', [up, gem, tick], (16, 16))


def pills():
    # START and SELECT, for the hand screen's header.
    font = {'S': ['###', '#..', '###', '..#', '###'], 'T': ['###', '.#.', '.#.', '.#.', '.#.'],
            'A': ['###', '#.#', '###', '#.#', '#.#'], 'R': ['##.', '#.#', '##.', '#.#', '#.#'],
            'E': ['###', '#..', '##.', '#..', '###'], 'L': ['#..', '#..', '#..', '#..', '###'],
            'C': ['###', '#..', '#..', '#..', '###']}
    frames = []
    for word in ('SELECT', 'START'):
        im = blank((32, 16))
        d = ImageDraw.Draw(im)
        width = len(word) * 4 - 1
        left = (32 - width) // 2
        d.rounded_rectangle((left - 4, 3, left + width + 3, 12), radius=4, fill=7, outline=8)
        for i, ch in enumerate(word):
            for y, row in enumerate(font[ch]):
                for x, dot in enumerate(row):
                    if dot == '#':
                        im.putpixel((left + i * 4 + x, 5 + y), 1)
        frames.append(im)
    save_sheet('card_ui_pills', frames, (32, 16))


def slot():
    # An empty place in the hand, the size of a card.
    im = blank((32, 32))
    d = ImageDraw.Draw(im)
    d.rounded_rectangle((5, 1, 26, 30), radius=3, fill=1, outline=4)
    d.line((13, 15, 18, 15), fill=5)
    d.line((13, 16, 18, 16), fill=5)
    d.line((15, 13, 15, 18), fill=5)
    d.line((16, 13, 16, 18), fill=5)
    save_sheet('card_ui_slot', [im], (32, 32))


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


def pip():
    frames = []
    for fill, rim in ((1, 5), (13, 14)):
        im = blank((8, 8))
        ImageDraw.Draw(im).rectangle((1, 1, 6, 6), fill=fill, outline=rim)
        frames.append(im)
    save_sheet('menu_ui_pip', frames, (8, 8))


def backdrop():
    # Screens of windows drawn at their real size: the collection, the card
    # screen (card, commands under it, the card's numbers) and the hand screen
    # (the hand, the cards to pick from), the pause menu (list, panel), the
    # Hearth (upgrades, what one does) and the camp (nothing, or its record and
    # menu). All have a header and a help bar.
    def window(d, box, fill, rim, light):
        d.rounded_rectangle(box, radius=4, fill=fill, outline=rim)
        d.line((box[0] + 4, box[1] + 1, box[2] - 4, box[1] + 1), fill=light)

    for name, boxes in (('card_workshop_bg', [(4, 26, 235, 133)]),
                        ('card_workshop_card_bg', [(4, 26, 83, 91), (4, 94, 83, 133), (86, 26, 235, 133)]),
                        ('card_hand_bg', [(4, 26, 235, 63), (4, 66, 235, 133)]),
                        ('menu_pause_bg', [(4, 26, 75, 133), (78, 26, 235, 133)]),
                        ('menu_hearth_bg', [(4, 26, 235, 108), (4, 111, 235, 133)]),
                        ('menu_camp_bg', []),
                        ('menu_camp_open_bg', [(4, 26, 121, 100), (144, 26, 235, 126)])):
        im = blank((256, 256))
        d = ImageDraw.Draw(im)
        d.rectangle((0, 0, 255, 255), fill=0 if 'camp' in name else 1)
        window(d, (4, 4, 235, 22), 3, 5, 6)
        for box in boxes:
            window(d, box, 2, 4, 5)
        window(d, (4, 137, 235, 156), 3, 5, 6)
        write_bmp4(GFX / f'{name}.bmp', 256, 256, list(im.tobytes()), PALETTE)
        (GFX / f'{name}.json').write_text(json.dumps({'type': 'regular_bg', 'bpp_mode': 'bpp_4'}, indent=2) + '\n')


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

    def projectile(d):       # two shots side by side, and a plus
        for x, y in ((0, 0), (5, 4)):
            d.polygon([(4 + x, 7 + y), (9 + x, 2 + y), (10 + x, 3 + y), (5 + x, 8 + y)], fill=8)
            d.line((2 + x, 9 + y, 4 + x, 7 + y), fill=15, width=2)
        d.line((13, 0, 13, 4), fill=14)
        d.line((11, 2, 15, 2), fill=14)

    icons = [icon(f) for f in (run_speed, dash_speed, dash_length, recharge, damage,
                               critical, hearts, dodge, knife, embers, projectile)]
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
    # An 18-pixel-tall pop-up: lavender rim, blue fill. The middle piece
    # is flat, so it repeats or overlaps to make any width.
    whole = blank((192, 32))
    d = ImageDraw.Draw(whole)
    d.rounded_rectangle((0, 7, 191, 24), radius=5, fill=4, outline=11)
    d.line((5, 8, 186, 8), fill=6)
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
    hand()
    keys()
    badges()
    pills()
    slot()
    pip()
    meter()
    backdrop()
    print('card workshop UI sheets written to graphics/')


if __name__ == '__main__':
    main()
