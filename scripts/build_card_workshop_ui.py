"""Native sheets for the camp card workshop (src/dof_workshop_scene.cpp).

Built from Codex's original workshop skin (scripts/package_card_handoff.py):
the same 16-colour palette and shapes, cut to sizes the GBA can draw without
stretching a panel's rounded rim:

  card_ui_symbols  16x16  gem, spark, arrow, lock (Codex's, unchanged)
  card_ui_buttons  32x16  left and right half of a button: button, enhance,
                          accent, disabled. A button is the two halves side by
                          side; they may overlap, since the middle is flat.
  card_ui_select   32x32  the lavender ring behind the chosen card
  card_ui_meter    8x8    growth meter: left cap, right cap, then a middle
                          segment with 0..8 pixels of mint fill, then the same
                          in lavender (the level-up flash)
  card_bladesong   16x16  Bladesong's icon: Codex's blade-and-eye composite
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


# Fill, edge, light, shadow: Codex's button, enhance, accent and disabled.
STYLES = [(4, 6, 7, 1), (13, 14, 14, 12), (10, 11, 11, 9), (2, 4, 5, 1)]


def buttons():
    frames = []
    for fill, edge, light, shadow in STYLES:
        im = blank((64, 16))
        d = ImageDraw.Draw(im)
        d.rounded_rectangle((0, 2, 63, 15), radius=4, fill=shadow)
        d.rounded_rectangle((0, 0, 63, 13), radius=4, fill=fill, outline=edge)
        d.line((4, 1, 59, 1), fill=light)
        frames.append(im.crop((0, 0, 32, 16)))
        frames.append(im.crop((32, 0, 64, 16)))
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


def main():
    symbols_and_bladesong()
    buttons()
    select_ring()
    meter()
    backdrop()
    print('card workshop UI sheets written to graphics/')


if __name__ == '__main__':
    main()
