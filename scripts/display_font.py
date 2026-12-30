"""Lightly retouched original display lettering, shared by runtime and preview."""
import json
from functools import lru_cache
from pathlib import Path
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
# Scene-sampled stone/foliage palette; preserved from the approved lettering.
STREAK_BANDS = [(226,218,188),(196,188,156),(174,173,145),(162,154,126)]
STREAK_EDGE = (27,40,32)
STREAK_SHADOW = (85,68,45)


@lru_cache(maxsize=1)
def source():
    data = json.loads((ROOT/'docs/art/display-font.json').read_text())
    assert set(data['glyphs']) == set(data['order'])
    for char, rows in data['glyphs'].items():
        assert len(rows) == data['face_height'], char
        assert all(len(row) == len(rows[0]) and set(row) <= {'0','1'} for row in rows), char
        assert all('1' in row for row in (rows[0], rows[-1])), char
        assert len(rows[0])+4 <= data['frame_size'], char
    assert [len(data['glyphs'][char][0])+4 for char in data['order']] == data['original_widths']
    seen = set()
    for edit in data['pixel_edits']:
        key = (edit['glyph'], edit['x'], edit['y'])
        assert key not in seen, f'Duplicate edit: {key}'
        seen.add(key)
        assert edit['from'] in (0,1) and edit['to'] == 1-edit['from']
        assert int(data['glyphs'][edit['glyph']][edit['y']][edit['x']]) == edit['from'], edit
    return data


@lru_cache(maxsize=64)
def streak_label(value, retouch=True):
    spec = source()
    glyphs = spec['glyphs']
    tiles = []
    for char in value:
        rows = [list(row) for row in glyphs[char]]
        if retouch:
            for edit in spec['pixel_edits']:
                if edit['glyph'] == char:
                    rows[edit['y']][edit['x']] = str(edit['to'])
        tile = Image.new('RGBA', (len(rows[0])+4, len(rows)+4))
        ink = {(x+2,y+2) for y,row in enumerate(rows) for x,bit in enumerate(row) if bit == '1'}
        outline = {(x+dx,y+dy) for x,y in ink for dx in (-1,0,1) for dy in (-1,0,1)}
        for x,y in outline:
            tile.putpixel((x,y+1), STREAK_SHADOW+(255,))
        for x,y in outline:
            tile.putpixel((x,y), STREAK_EDGE+(255,))
        for x,y in ink:
            # Keep the original atlas's band boundaries, including its border.
            tile.putpixel((x,y), STREAK_BANDS[min(3,y*4//tile.height)]+(255,))
        tiles.append(tile)
    width = sum(t.width-2 for t in tiles)+2
    result = Image.new('RGBA', (width, source()['face_height']+4))
    x = 0
    for tile in tiles:
        result.alpha_composite(tile,(x,0))
        x += tile.width-2
    return result
