#!/usr/bin/env python3
"""Cut a biome's painted tile sheets into the kit the level generator draws with.

    python scripts/build_tilekit.py          (npm run art:tilekit)

Reads art/source/tiles/<biome>/*.jpg (private art repo) and the tree props in
graphics/, writes src/dof_tilekit_<biome>.cpp and a picture of every piece,
build/tilekit-<biome>.png. See docs/LEVELS.md.

A piece is a picture on a grid of 8x8 cells whose top-left cell sits at a
whole number of cells from the map cell's own top-left corner. Everything
lands on the 8 px grid, so the game can stack pieces cell by cell and share
the tiles that come out the same.
"""
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
SHEETS = ROOT / 'art' / 'source' / 'tiles'
TW, TH = 64, 32

# Index 0 is clear: the moving water layer shows through.
FOREST_PALETTE = [
    (0, 0, 0), (30, 44, 34), (46, 78, 66), (72, 118, 112), (118, 164, 152),
    (66, 86, 52), (100, 128, 66), (142, 164, 82), (178, 190, 106), (96, 74, 48),
    (146, 112, 70), (190, 156, 104), (118, 114, 92), (162, 154, 126),
    (196, 188, 156), (226, 218, 188),
]
WATER = {2, 3, 4}
# Light falls off toward the trees by switching palette, which costs no tiles.
SHADES = [(1, 1, 1), (.89, .92, .93), (.77, .82, .85), (.60, .67, .71)]


def backdrop(p):
    r, g, b = p[:3]
    return r > 165 and b > 155 and g < 120 and r - g > 55 and b - g > 45


def cut(sheet, qx, qy):
    """One quarter of a 2x2 sheet, cropped to its drawing, backdrop cleared."""
    w, h = sheet.size
    im = sheet.crop((qx * w // 2, qy * h // 2, (qx + 1) * w // 2, (qy + 1) * h // 2)).convert('RGBA')
    im.putdata([(0, 0, 0, 0) if backdrop(p) else p for p in im.getdata()])
    return im.crop(im.getchannel('A').getbbox())


def in_diamond(x, y, size=1.0):
    return abs(x + .5 - TW / 2) / (TW / 2) + abs(y + .5 - TH / 2) / (TH / 2) <= size


def nearest(p, allowed):
    return min(allowed, key=lambda i: 2 * (p[0] - PAL[i][0]) ** 2 + 4 * (p[1] - PAL[i][1]) ** 2
               + 2 * (p[2] - PAL[i][2]) ** 2)


def index(im, threshold=128, allowed=None):
    allowed = allowed or range(1, 16)
    px = im.convert('RGBA').load()
    return [[nearest(px[x, y], allowed) if px[x, y][3] >= threshold else 0 for x in range(im.width)]
            for y in range(im.height)]


def diamond(im, skirt=0.0, inset=.015):
    """The top face of a tile as an exact 64x32 diamond with no holes."""
    top = round(im.height * (1 - skirt))
    ix, iy = round(im.width * inset), round(top * inset)
    im = im.crop((ix, iy, im.width - ix, top - iy)).resize((TW, TH), Image.Resampling.LANCZOS)
    px = im.load()
    out = Image.new('RGBA', (TW, TH))
    for y in range(TH):
        for x in range(TW):
            if not in_diamond(x, y):
                continue
            p, k = px[x, y], 1.0
            while p[3] < 170 and k > .5:       # ragged rim: borrow from further in
                k -= .06
                p = px[round((x - 32) * k + 32), round((y - 16) * k + 16)]
            out.putpixel((x, y), p[:3] + (255,))
    return index(out)


def without_water(g):
    return [[0 if p in WATER else p for p in row] for row in g]


def feathered(g):
    """Thins out the rim so an overlay melts into the grass under it."""
    return [[p if in_diamond(x, y, .70) or (in_diamond(x, y, .92) and (x * 5 + y * 7) % 3 == 0) else 0
             for x, p in enumerate(row)] for y, row in enumerate(g)]


def flip(g):
    return [row[::-1] for row in g]


def prop(name, frames=None, size=None):
    im = Image.open(ROOT / 'graphics' / f'{name}.bmp').convert('RGBA')
    im.putdata([(0, 0, 0, 0) if p[0] > 220 and p[2] > 220 and p[1] < 40 else p for p in im.getdata()])
    if frames:                       # sprite frames to put back together: (frame, x, y)
        whole = Image.new('RGBA', (max(x for _, x, _ in frames) + 64, max(y for *_, y in frames) + 64))
        for f, x, y in frames:
            whole.paste(im.crop((0, f * 64, 64, f * 64 + 64)), (x, y))
        im = whole
    im = im.crop(im.getchannel('A').getbbox())
    return im.resize(size, Image.Resampling.LANCZOS) if size else im


def forest():
    s = {p.stem: Image.open(p) for p in (SHEETS / 'forest').glob('*.jpg')}
    # name -> (pixels, x, y from the map cell's top-left corner in px)
    kit = {}

    def tile(name, g):
        kit[name] = (g, 0, 0)

    for i, q in enumerate([(0, 0), (1, 0), (0, 1)]):
        tile(f'grass{i}', diamond(cut(s['ground'], *q)))
    tile('path', feathered(diamond(cut(s['mixed'], 0, 0))))
    tile('mossy', feathered(diamond(cut(s['mixed'], 1, 0))))
    tile('woods', diamond(cut(s['mixed'], 0, 1)))
    # Banks lie inside the water cell, on the side the land is.
    tile('bank_nw', without_water(diamond(cut(s['banks'], 0, 0))))
    tile('bank_se', without_water(diamond(cut(s['banks'], 1, 0))))
    tile('bank_n', without_water(diamond(cut(s['banks'], 0, 1))))
    tile('bank_s', without_water(diamond(cut(s['banks'], 1, 1))))
    tile('stone', diamond(cut(s['stone'], 0, 0), .14, .045))
    tile('stone_se', diamond(cut(s['stone'], 1, 0), .14, .045))
    tile('stone_nw', diamond(cut(s['stone-edges'], 0, 0), .06, .025))
    tile('stone_n', diamond(cut(s['stone-edges'], 1, 0), .06, .025))
    tile('stone_s', diamond(cut(s['stone-edges'], 0, 1), .06, .025))
    # The west corner: grass on both left sides. Upper half from one edge, lower from the other.
    west = kit['stone_nw'][0][:TH // 2] + flip(kit['stone_se'][0])[TH // 2:]
    tile('stone_w', west)
    # Drawn for crossing along v ("/"); mirrored for u.
    deck = index(cut(s['bridge'], 0, 1).resize((68, 42), Image.Resampling.LANCZOS), 140)
    kit['bridge'] = (deck, -2, -6)
    kit['rail'] = (index(cut(s['bridge'], 1, 1).resize((42, 30), Image.Resampling.LANCZOS), 140), 2, -16)

    def tree(name, im, sink):
        kit[name] = (index(im), 32 - im.width // 2, 24 + sink - im.height)

    tree('oak', prop('prop_giant_tree', [(0, 0, 0), (1, 64, 0), (2, 0, 64), (3, 64, 64)], (84, 82)), 4)
    leafy = prop('prop_tree')
    tree('leafy', leafy, 2)
    redwood = [(2, 0, 0), (1, 0, 64), (0, 0, 128)]
    tree('redwood', prop('prop_redwood', redwood, (52, 122)), 2)
    # A crown alone, low enough to stand in front of the floor.
    crown = leafy.crop((0, 0, leafy.width, round(leafy.height * .60)))
    tree('bush', crown.resize((64, 40), Image.Resampling.LANCZOS), 8)
    return kit


def cells_of(piece):
    g, ox, oy = piece
    cx, cy = ox // 8, oy // 8
    w = (ox + len(g[0]) + 7) // 8 - cx
    h = (oy + len(g) + 7) // 8 - cy
    canvas = [[0] * (w * 8) for _ in range(h * 8)]
    for y, row in enumerate(g):
        for x, p in enumerate(row):
            canvas[y + oy - cy * 8][x + ox - cx * 8] = p
    cells = [tuple(tuple(canvas[y * 8 + r][x * 8:x * 8 + 8]) for r in range(8)) for y in range(h) for x in range(w)]
    return cx, cy, w, h, cells


def write(biome, kit, palette):
    tiles = [((0,) * 8,) * 8]          # tile 0 is empty
    where = {tiles[0]: 0}
    refs, pieces = [], []
    for name, piece in kit.items():
        cx, cy, w, h, cells = cells_of(piece)
        pieces.append((name, cx, cy, w, h, len(refs)))
        for c in cells:
            m = tuple(r[::-1] for r in c)
            if c in where:
                refs.append(where[c] << 1)
            elif m in where:
                refs.append(where[m] << 1 | 1)
            else:
                where[c] = len(tiles)
                refs.append(len(tiles) << 1)
                tiles.append(c)

    def word(row):
        return '0x%08x' % sum(p << (4 * i) for i, p in enumerate(row))

    def lines(items, per):
        return '\n'.join('            ' + ', '.join(items[i:i + per]) + ',' for i in range(0, len(items), per))

    solid = [str(int(all(all(r) for r in t))) for t in tiles]
    colours = []
    for shade in SHADES:
        for i, c in enumerate(palette):
            r, g, b = (0, 0, 0) if i == 0 else (min(31, max(1, round(v * k / 8))) for v, k in zip(c, shade))
            colours.append(f'bn::color({r}, {g}, {b})')
    names = ''.join(f'            {{ {x}, {y}, {w}, {h}, {first} }},   // {n}\n' for n, x, y, w, h, first in pieces)
    text = f'''// Generated by scripts/build_tilekit.py from the {biome} tile sheets. Do not edit by hand.
#include "dof_tilekit.h"

namespace dof
{{
    namespace
    {{
        constexpr bn::tile tiles[] = {{
''' + '\n'.join('            {{ ' + ', '.join(word(r) for r in t) + ' }},' for t in tiles) + f'''
        }};
        constexpr uint8_t solid[] = {{
{lines(solid, 32)}
        }};
        constexpr uint16_t refs[] = {{
{lines([str(r) for r in refs], 20)}
        }};
        // In kit_piece order (include/dof_tilekit.h).
        constexpr tilekit::piece pieces[] = {{
{names}        }};
        static_assert(sizeof(pieces) / sizeof(pieces[0]) == int(kit_piece::count));
        constexpr bn::color colors[] = {{
{lines(colours, 4)}
        }};
    }}

    extern const tilekit {biome}_tilekit;
    constexpr const tilekit {biome}_tilekit = {{ tiles, {len(tiles)}, solid, refs, pieces, colors }};
}}
'''
    (ROOT / 'src' / f'dof_tilekit_{biome}.cpp').write_text(text, encoding='utf-8', newline='\n')
    print(f'{biome}: {len(pieces)} pieces, {len(tiles)} tiles ({len(tiles) * 32 // 1024} KB)')


def picture(biome, kit, palette):
    out = Image.new('RGB', (8 * 100, -(-len(kit) // 8) * 130), (120, 60, 120))
    for i, (g, _, _) in enumerate(kit.values()):
        for y, row in enumerate(g):
            for x, p in enumerate(row):
                if p:
                    out.putpixel((i % 8 * 100 + x + 4, i // 8 * 130 + y + 4), palette[p])
    path = ROOT / 'build' / f'tilekit-{biome}.png'
    path.parent.mkdir(exist_ok=True)
    out.resize((out.width * 2, out.height * 2), Image.Resampling.NEAREST).save(path)


if __name__ == '__main__':
    PAL = FOREST_PALETTE
    forest_kit = forest()
    write('forest', forest_kit, PAL)
    picture('forest', forest_kit, PAL)
