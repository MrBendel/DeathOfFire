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

from PIL import Image, ImageDraw, ImageFilter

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

# Rock is darker than the floor already, so it needs less, and stays warm.
ROCK_SHADES = [(1, 1, 1), (.95, .94, .94), (.86, .84, .85), (.70, .67, .70)]
ICE_SHADES = [(1, 1, 1), (.93, .95, .98), (.80, .85, .92), (.64, .71, .82)]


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


def ragged(g, seed=1):
    """Like feathered(), with an uneven edge instead of a dotted one."""
    def reach(x, y):
        h = (x // 3 * 73 + y // 2 * 151 + seed * 37) * 2654435761 >> 8 & 255
        return .62 + .24 * h / 255
    return [[p if in_diamond(x, y, reach(x, y)) else 0 for x, p in enumerate(row)] for y, row in enumerate(g)]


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


def write(biome, kit, palette, walls=False, wooden=False, shades=SHADES, gorge=False):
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
    for shade in shades:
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
    constexpr const tilekit {biome}_tilekit = {{ tiles, {len(tiles)}, solid, refs, pieces, colors, {str(walls).lower()}, {str(wooden).lower()}, {str(gorge).lower()} }};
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


# ------------------------------------------------------- the other biomes
#
# Their sheets hold less than the forest's, so the missing pieces are put
# together from halves, and the borders are walls of rock instead of trees.

def crop(sheet, qx, qy, liquid=None):
    """Like cut(), for sheets on white as well: only what's outside the drawing is cleared."""
    w, h = sheet.size
    im = sheet.crop((qx * w // 2 + 2, qy * h // 2 + 2, (qx + 1) * w // 2 - 2, (qy + 1) * h // 2 - 2)).convert('RGB')
    clear = (255, 0, 254)
    for corner in [(0, 0), (im.width - 1, 0), (0, im.height - 1), (im.width - 1, im.height - 1)]:
        ImageDraw.floodfill(im, corner, clear, thresh=9 if min(im.getpixel(corner)) > 235 else 90)
    im = im.convert('RGBA')
    im.putdata([(0, 0, 0, 0) if p[:3] == clear or backdrop(p) else p for p in im.getdata()])
    # Specks of backdrop noise mustn't widen the crop.
    a = im.getchannel('A').filter(ImageFilter.MinFilter(5))
    x0, y0, x1, y1 = a.getbbox()
    im = im.crop((max(0, x0 - 2), max(0, y0 - 2), x1 + 2, y1 + 2))
    if liquid:
        im.putdata([p[:3] + (0 if p[3] and liquid(*p[:3]) else p[3],) for p in im.getdata()])
    return im


def face(im, skirt=0.0, inset=.02):
    """The top face of a tile as a 64x32 RGB picture, filled out past its rim."""
    solid = im.copy()
    solid.putalpha(255)
    top = round(im.height * (1 - skirt))
    ix, iy = round(im.width * inset), round(top * inset)
    box = (ix, iy, im.width - ix, top - iy)
    px = im.crop(box).resize((TW, TH), Image.Resampling.LANCZOS).load()
    out = Image.new('RGBA', (TW, TH))
    for y in range(TH):
        for x in range(TW):
            p, k = px[x, y], 1.0
            while (p[3] < 200 or not in_diamond(x, y, .97)) and k > .4:
                k -= .05
                p = px[min(63, max(0, round((x - 32) * k + 32))), min(31, max(0, round((y - 16) * k + 16)))]
                if p[3] >= 200:
                    break
            out.putpixel((x, y), p[:3] + (255,))
    return out


def clipped(im):
    g = index(im)
    return [[p if in_diamond(x, y) else 0 for x, p in enumerate(row)] for y, row in enumerate(g)]


def dimmed(im, k):
    return im.point([min(255, round(v * k)) for v in range(256)] * 3 + list(range(256))) if im.mode == 'RGBA' \
        else im.point([round(v * k) for v in range(256)] * 3)


def plain(im):
    """Repeats the upper left half of a tile in its lower right half."""
    turned = im.transpose(Image.Transpose.ROTATE_180)
    mask = Image.new('L', im.size)
    mask.putdata([max(0, min(255, round(((x - 32) / 2 + (y - 16)) * 32 + 128))) for y in range(TH) for x in range(TW)])
    return Image.composite(turned, im, mask)


def halves(g):
    """A corner piece from an edge piece: its left half, and that mirrored."""
    return [row[:TW // 2] + row[:TW // 2][::-1] for row in g]


def bank(sheet, qx, qy, liquid, skirt):
    """An edge of the land; liquid pixels are left clear."""
    im = crop(sheet, qx, qy)
    g = clipped(face(im, skirt))
    if liquid:
        wet = face(im, skirt).load()
        g = [[0 if liquid(*wet[x, y][:3]) else p for x, p in enumerate(row)] for y, row in enumerate(g)]
    return tidied(g)


def tidied(g, least=40):
    """Drops specks: patches of fewer than `least` joined pixels."""
    g, seen = [row[:] for row in g], set()
    for y in range(len(g)):
        for x in range(len(g[0])):
            if not g[y][x] or (x, y) in seen:
                continue
            patch, todo = [], [(x, y)]
            seen.add((x, y))
            while todo:
                cx, cy = todo.pop()
                patch.append((cx, cy))
                for n in ((cx + 1, cy), (cx - 1, cy), (cx, cy + 1), (cx, cy - 1)):
                    if 0 <= n[0] < len(g[0]) and 0 <= n[1] < len(g) and g[n[1]][n[0]] and n not in seen:
                        seen.add(n)
                        todo.append(n)
            if len(patch) < least:
                for px, py in patch:
                    g[py][px] = 0
    return g


def block(top, cliff, line, depth, height, lit=1.08, dark=.80):
    """A raised cell of rock: a top face, and two sides sampled from a cliff
    in a sheet, along its lip (x0, y0, x1, y1) and `depth` px down."""
    x0, y0, x1, y1 = line
    out = Image.new('RGBA', (TW, TH + height))
    src, tp = cliff.convert('RGB').load(), top.load()
    for y in range(TH):
        for x in range(TW):
            if in_diamond(x, y):
                out.putpixel((x, y), tp[x, y][:3] + (255,))
    for x in range(TW):
        t = (x - 32) / 32 if x >= 32 else (31 - x) / 32
        lip = 32 - t * 16
        for d in range(height + 1):
            y = int(lip) + d
            sx, sy = x0 + (x1 - x0) * t, y0 + (y1 - y0) * t + depth * d / max(24, height)
            k = (dark if x >= 32 else lit) * (1 - .25 * d / max(24, height))
            if 0 <= y < out.height:
                out.putpixel((x, y), tuple(min(255, round(v * k)) for v in src[int(sx), int(sy)]) + (255,))
    return index(out), 0, -height


def taper(im, tip=.25):
    """Narrows a cut-off column to a point."""
    out = Image.new('RGBA', im.size)
    for y in range(im.height):
        w = max(2, round(im.width * (tip + (1 - tip) * (y / im.height) ** .8)))
        out.paste(im.crop((0, y, im.width, y + 1)).resize((w, 1)), ((im.width - w) // 2, y))
    return out


COLUMN = [(2, 0, 0), (1, 0, 64), (0, 0, 128)]


def standing(im, sink=2, lift=0):
    return index(im), 32 - im.width // 2, 24 + sink - im.height - lift


def quarter(sheet, qx, qy):
    w, h = sheet.size
    return sheet.crop((qx * w // 2, qy * h // 2, (qx + 1) * w // 2, (qy + 1) * h // 2)).resize((496, 496))


def biome_kit(name):
    s = {p.stem: Image.open(p).convert('RGB') for p in (SHEETS / name).glob('*.jpg')}
    liquid = {
        'marsh': lambda r, g, b: b > r + 8 and b > g - 14,
        'desert': None,
        'cavern': lambda r, g, b: b - r > 52 and g - r > 32,
        'frost': lambda r, g, b: g - r > 38,
        'ember': lambda r, g, b: r - g > 42,
    }[name]
    skirt = {'marsh': 0, 'desert': 0, 'cavern': .03, 'frost': .10, 'ember': .12}[name]
    empty = ([[0] * 8 for _ in range(8)], 0, 0)
    kit = {}

    def tile(piece, g):
        kit[piece] = (g, 0, 0)

    flat = {'marsh': .03, 'desert': .03}.get(name, 0)
    paving = face(crop(s['ground'], 0, 0), flat)
    if name == 'desert':
        soil = plain(face(crop(s['mixed'], 0, 0), .03))
        debris = face(crop(s['ground'], 1, 0))
    elif name == 'frost':
        soil, debris = face(crop(s['ground'], 1, 0)), face(crop(s['mixed'], 1, 1), .08, .08)
    elif name == 'marsh':
        soil, debris = face(crop(s['ground'], 1, 0), .02), face(crop(s['mixed'], 1, 1), 0, .08)
    elif name == 'cavern':
        soil, debris = face(crop(s['ground'], 1, 0)), face(crop(s['ground'], 0, 1))
    else:
        soil, debris = face(crop(s['ground'], 1, 0)), face(crop(s['mixed'], 0, 0))
    tile('ground0', clipped(soil))
    tile('ground1', flip(clipped(soil)))
    spots, base = ragged(clipped(debris), 2), clipped(soil)
    tile('ground2', [[a or b for a, b in zip(ra, rb)] for ra, rb in zip(spots, base)])
    tile('path', ragged(clipped(paving)))
    tile('mossy', spots)
    border = {'desert': dimmed(face(crop(s['banks'], 0, 0)), .75)}.get(name, dimmed(soil, .5 if name != 'frost' else .42))
    tile('border', clipped(border))
    nw, se = bank(s['banks'], 1, 0, liquid, skirt), bank(s['banks'], 0, 1, liquid, skirt * 2)
    tile('bank_nw', nw)
    tile('bank_se', se)
    tile('bank_n', halves(nw))
    tile('bank_s', [row[TW // 2:][::-1] + row[TW // 2:] for row in se])
    tile('stone', clipped(paving))
    stone_se = clipped(face(crop(s['ground'], 0, 1), flat))
    stone_nw = clipped(face(crop(s['mixed'], 0, 0), .03 if name != 'frost' else .07)) if name != 'ember' else \
        [row[::-1] for row in stone_se[::-1]]
    tile('stone_se', stone_se)
    tile('stone_nw', stone_nw)
    tile('stone_n', halves(stone_nw))
    tile('stone_s', [row[TW // 2:][::-1] + row[TW // 2:] for row in stone_se])
    tile('stone_w', stone_nw[:TH // 2] + flip(stone_se)[TH // 2:])

    if name == 'desert':
        deck = crop(s['bridge'], 1, 1).resize((70, 54), Image.Resampling.LANCZOS)
        kit['bridge'] = (index(deck, 140), -3, -8)
    else:
        deck = crop(s['banks'], 1, 1, liquid)
        if name == 'marsh':         # only the dock itself, wide enough to walk on
            deck = deck.crop((round(deck.width * .14), round(deck.height * .06), round(deck.width * .84), round(deck.height * .86)))
        deck.putalpha(deck.getchannel('A').filter(ImageFilter.MinFilter(7)))      # no pale fringe
        high = {'marsh': 32, 'cavern': 32, 'frost': 36, 'ember': 38}[name]
        kit['bridge'] = (tidied(index(deck.resize((70, 46), Image.Resampling.LANCZOS), 140)), -3, -8) if name == 'marsh' else (tidied(index(deck.resize((64, high), Image.Resampling.LANCZOS), 140)), 0, 36 - high)
    kit['rail'] = empty

    if name == 'marsh':
        def tree(piece, im, sink):
            g, x, y = standing(im, sink)
            # The kit's gold is for lanterns, not leaves.
            kit[piece] = ([[8 if p == 15 else p for p in row] for row in g], x, y)
        tree('tall0', prop('prop_giant_tree', [(0, 0, 0), (1, 64, 0), (2, 0, 64), (3, 64, 64)], (84, 82)), 4)
        leafy = prop('prop_tree')
        tree('tall1', leafy, 2)
        tree('tall2', prop('prop_cypress', COLUMN, (54, 122)), 2)
        crown = leafy.crop((0, 0, leafy.width, round(leafy.height * .60)))
        tree('bush', crown.resize((64, 40), Image.Resampling.LANCZOS), 8)
    else:
        # Where each sheet shows a cliff: picture, lip from the front corner outward, depth.
        sheet, line, depth = {
            'desert': ('cliff', (250, 262, 392, 196), 120),
            'cavern': ('cliff', (118, 266, 236, 226), 56),
            'frost': ('banks', (258, 352, 436, 214), 70),
            'ember': ('banks', (258, 352, 436, 214), 66),
        }[name]
        cliff = quarter(s[sheet], 0, 1)
        top = {'desert': dimmed(face(crop(s['ground'], 1, 0)), .74), 'cavern': dimmed(soil, .80),
               'frost': dimmed(debris, .80), 'ember': dimmed(soil, .70)}[name]
        kit['tall0'] = block(top, cliff, line, depth, 40)
        kit['tall1'] = block(top, cliff, line, depth, 24)
        kit['tall2'] = standing({
            'desert': lambda: prop('prop_pillar', COLUMN, (46, 118)),
            'cavern': lambda: taper(prop('prop_stalagmite', COLUMN, (60, 112)), .04),
            'frost': lambda: spire(s['spire']),
            'ember': lambda: prop('prop_monolith', [(0, 0, 0)], (54, 68)),
        }[name](), 2, 24)
        kit['bush'] = block(top, cliff, line, depth, 8)

    tile('deep', clipped(face(crop(s['banks'], 0, 0)))) if name == 'desert' else kit.update(deep=empty)
    tile('emblem', clipped(face(crop(s['ground'], 1, 1), flat)))
    if name == 'desert':
        tile('deep', [[dithered(HAZE, x, y) if in_diamond(x, y) else 0 for x in range(TW)] for y in range(TH)])
    if name in RIMS:
        rim = gorge_rim(*RIMS[name])
        tile('bank_se', rim)
        tile('bank_s', [[a or b for a, b in zip(ra, rb)] for ra, rb in zip(rim, flip(rim))])
    for i in range(CLIFF_SLICES):
        kit[f'cliff{i}'] = (gorge_cliff(i), 0, 0) if name == 'desert' else \
            (river_cliff(name, s, i), 0, 0) if name in RIVER_CLIFFS else empty
    tones = BRIDGE_TONES.get(name)
    if tones:
        kit['bridge'] = (bridge_deck(tones), -8, -8)
    kit['bridge_side'] = (bridge_side(tones, lambda b: SLAB), -8, -8) if tones else empty
    kit['arch_far'] = (bridge_side(tones, arch('far')), -8, -8) if tones else empty
    kit['arch_near'] = (bridge_side(tones, arch('near')), -8, -8) if tones else empty
    return kit


# Deep gorges: cliffs cut from the painted Twin Bridges room, whose left gorge
# has a lip from (0, 382) up to (96, 325). Three slices side by side, each the
# drop below one cell's upper left edge, fading into the haze at the bottom.
CLIFF_SLICES, CLIFF_DEPTH = 3, 104
HAZE = (142, 95, 63)
CRUMBS = [int(c) for c in '11222233333222111122223332211111']     # how far the rim hangs over
BAYER = [[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]


def dithered(rgb, x, y):
    k = (BAYER[y & 3][x & 3] - 7.5) * 1.1
    return nearest(tuple(v + k for v in rgb), range(1, 16))


# The other gorges end in the moving water, far below. Their rock is 48 px of a
# sheet, there and back: (sheet, quarter, first column, lip there, lip slope, depth).
RIVER_DEPTH = {'cavern': 84, 'frost': 84, 'ember': 58}        # lava shows in drops two cells wide
RIVER_CLIFFS = {'cavern': ('cliff', (0, 1), 150, 266, -.74, 46), 'frost': ('banks', (1, 0), 212, 207, -.35, 50),
                'ember': ('banks', (0, 1), 360, 302, -.9, 42)}
GLOW = {'ember': (214, 84, 30)}         # lava lights the foot of its cliffs
RIMS = {'desert': (7, 6, 3), 'cavern': (7, 6, 1), 'frost': (8, 6, 3),
        'ember': (5, 4, 2)}       # ground, its edge, the dark under it


def river_cliff(name, sheets, part):
    sheet, corner, first, lip0, slope, depth = RIVER_CLIFFS[name]
    src = quarter(sheets[sheet], *corner).load()
    lit, edge, dark = RIMS[name]
    glow, drop = GLOW.get(name), RIVER_DEPTH[name]
    g = [[0] * 32 for _ in range(16 + drop + 14)]
    for x in range(32):
        t = part * 32 + x
        t = t if t < 48 else 95 - t
        lip = 15 - x // 2
        for d in range(drop + 14):
            y = lip + d
            order = BAYER[y & 3][x & 3]
            if d >= drop:                # its shadow on the water
                if order < 4:
                    g[y][x] = nearest(glow, range(1, 16)) if glow else 1
                continue
            if d > drop - 16 and order < d - (drop - 16):
                continue
            k = (1.25 if glow else 1.05) - .6 * d / drop
            p = src[first + t, round(lip0 + slope * t + depth * d / drop)]
            p = [v * k for v in p]
            if glow:
                # Lit rock stays rock: the cracks between stay dark.
                heat = max(0, d / drop - .22) / .78 * min(1, sum(p) / 150)
                p = [v + (h - v) * heat * .9 for v, h in zip(p, glow)]
            g[y][x] = dithered(tuple(p), x, y)
        for d in range(CRUMBS[x]):
            g[lip + d][x] = lit if d < CRUMBS[x] - 1 else edge
        g[lip + CRUMBS[x]][x] = dark
    return g


# Stone bridges are built to the grid, for crossing along v ("/"): the deck runs
# from one edge of its cell to the other, so spans of any length join up and
# their ends lie flush with the ground. a goes across, b along, both 0 to 1.
# From light to dark: caps, deck, joints, side, its joints, the underside.
BRIDGE_TONES = {'desert': (8, 7, 6, 5, 4, 2), 'cavern': (5, 4, 3, 3, 2, 1),
                'frost': (8, 6, 5, 4, 3, 1), 'ember': (7, 6, 5, 4, 3, 1)}
DECK_FROM, DECK_TO, KERB, KERB_HIGH = .10, .90, .13, 4
SLAB, ARCH = 7, 17


def bridge_canvas():
    return [[0] * 80 for _ in range(72)]        # its corner is 8 px left of and above the cell's


def bridge_put(g, a, b, down, colour):
    x = int(8 + 32 + (a - b) * 32)
    y = int(8 + (a + b) * 16 + down)
    if 0 <= x < 80 and 0 <= y < 72:
        g[y][x] = colour


def bridge_deck(tones):
    cap, deck, joint, side, side_joint, under = tones
    g, steps = bridge_canvas(), 256
    for i in range(int(DECK_FROM * steps), int(DECK_TO * steps)):
        a = i / steps
        far, near = a < DECK_FROM + KERB, a >= DECK_TO - KERB
        for j in range(steps):
            b = j / steps
            if far or near:
                for h in range(KERB_HIGH):
                    bridge_put(g, a, b, -h, side)
                inner = a > DECK_FROM + KERB * .6 if far else a > DECK_TO - KERB * .4
                bridge_put(g, a, b, -KERB_HIGH, joint if int(b * 32) % 8 == 7 else deck if inner else cap)
            else:
                # Slabs in three rows, each row set off from the next.
                row = (a - DECK_FROM - KERB) / (DECK_TO - DECK_FROM - 2 * KERB) * 3
                along = (b * 3 + int(row) * .5) % 1
                edge = along < .09 or row % 1 < .10
                worn = (int(b * 3 + int(row) * .5) % 3 * 5 + int(row) * 3) % 4 == 0
                bridge_put(g, a, b, 0, joint if edge or (worn and int(b * 64 + a * 64) % 3 == 0) else deck)
        # nothing in front of the near kerb here: that's the side
    return g


def bridge_side(tones, thickness):
    """The face below the near kerb; thickness(b) is how far it reaches down."""
    cap, deck, joint, side, side_joint, under = tones
    g = bridge_canvas()
    for j in range(512):
        b = j / 512
        deep = thickness(b)
        for d in range(-KERB_HIGH + 1, deep + 1):
            c = side
            if d == 1 or (d > 1 and (d % 5 == 0 or int(b * 32 + (d // 5 % 2) * 4) % 8 == 0)):
                c = side_joint
            if d >= deep - 1:
                c = under
            if deep:
                bridge_put(g, DECK_TO, b, d, c)
    return g


def arch(end):
    """How far the arch reaches down near the end where it meets the ground."""
    return lambda b: round(SLAB + (ARCH - SLAB) * max(0, 1 - (b if end == 'far' else 1 - b) * 1.0) ** 2.2)


def gorge_cliff(part):
    src = Image.open(ROOT / 'graphics' / 'arena_sandstone.bmp').convert('RGB').load()
    g = [[0] * 32 for _ in range(16 + CLIFF_DEPTH)]
    for x in range(32):
        sx = part * 32 + x
        lip = 15 - x // 2
        for d in range(CLIFF_DEPTH):
            p = src[sx, min(489, round(382 - sx * .60) + 3 + d)]
            if min(p) > 80:                     # sand on a ledge: the rock beside it
                p = (120, 77, 54)
            fade = max(0, min(1, (d - 50) / (CLIFF_DEPTH - 54)))
            c = tuple(a + (b - a) * fade for a, b in zip(p, HAZE))
            y = lip + d
            g[y][x] = dithered(c, x, y)
        # A crumbling lip, lit from above.
        crumb = CRUMBS[x]
        for d in range(crumb):
            g[lip + d][x] = 7 if d < crumb - 1 else 6
        g[lip + crumb][x] = 3
    return g


def gorge_rim(lit, edge_tone, dark):
    """The near side: a thin broken edge of ground against the drop."""
    g = [[0] * TW for _ in range(TH)]
    for x in range(32, TW):
        edge = 31 - (x - 32) // 2
        crumb = CRUMBS[x - 32]
        for d in range(crumb):
            g[edge - d][x] = lit if d < crumb - 1 else edge_tone
        g[edge - crumb][x] = dark
    return g


def spire(sheet):
    im = sheet.convert('RGB')
    clear = (255, 0, 254)
    for corner in [(0, 0), (im.width - 1, 0), (0, im.height - 1), (im.width - 1, im.height - 1)]:
        ImageDraw.floodfill(im, corner, clear, thresh=9)
    im = im.convert('RGBA')
    im.putdata([(0, 0, 0, 0) if p[:3] == clear else p for p in im.getdata()])
    x0, y0, x1, y1 = im.getchannel('A').filter(ImageFilter.MinFilter(5)).getbbox()
    return im.crop((x0, y0, x1, y1)).resize((56, 84), Image.Resampling.LANCZOS)


# Each kit shares its palette with the water, lava or chasm layer under it.
PALETTE_FROM = {'marsh': 'arena_marsh_water', 'desert': 'arena_sandstone_chasm', 'cavern': 'arena_cavern_water',
                'frost': 'arena_frost_chasm', 'ember': 'arena_ember_lava'}


def arena_palette(name):
    p = Image.open(ROOT / 'graphics' / f'{PALETTE_FROM[name]}.bmp').getpalette()
    return [tuple(p[i:i + 3]) for i in range(0, 48, 3)]


if __name__ == '__main__':
    PAL = FOREST_PALETTE
    forest_kit = forest()
    for unused in ('deep', 'emblem', 'cliff0', 'cliff1', 'cliff2', 'bridge_side', 'arch_far', 'arch_near'):
        forest_kit[unused] = ([[0] * 8 for _ in range(8)], 0, 0)
    write('forest', forest_kit, PAL, wooden=True)
    picture('forest', forest_kit, PAL)
    for biome in PALETTE_FROM:
        PAL = arena_palette(biome)
        biome_pieces = biome_kit(biome)
        write(biome, biome_pieces, PAL, walls=biome != 'marsh', gorge=biome in RIMS, shades={'marsh': SHADES, 'frost': ICE_SHADES}.get(biome, ROCK_SHADES))
        picture(biome, biome_pieces, PAL)
