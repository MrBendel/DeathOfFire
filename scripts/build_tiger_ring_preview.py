"""Preview claw-triggered left/right arcs along a fixed invisible waist ellipse."""
import json
import math
from PIL import Image, ImageDraw
from hero_art_pipeline import ROOT, build, index_frame
from build_rose_attack_preview import pose_at
from gba_bmp import write_bmp4

OUT = ROOT / 'build/hero-tiger-ring-swipes'
BODY_TICKS = [2, 2, 3, 2, 1, 3, 2, 2]
EVENTS = [(2, 'left'), (8, 'right'), (21, 'left'), (27, 'right')]
# Eight pixels along the southeast attack direction, projected four pixels down.
RING_ORIGIN = (128, 99)


def arc_progress(x, y, side):
    """Position along the fixed ellipse, from rear starter to leading tip."""
    angle = math.degrees(math.atan2((y - 32) / 16, (x - 32) / 28)) % 360
    if side == 'left':
        value = (250 - angle) / 210
    else:
        if angle < 250:
            angle += 360
        value = (angle - 285) / 210
    return max(0, min(1, value))


def erase_tail(tile, side, progress):
    """Runtime visibility mask: consume the back of an existing stationary arc."""
    result = tile.copy()
    alpha = result.getchannel('A')
    alpha.putdata([a if progress < 1 and arc_progress(i % 64, i // 64, side) >= progress else 0
                   for i, a in enumerate(alpha.tobytes())])
    result.putalpha(alpha)
    return result


def main():
    body_report = build(ROOT / 'docs/art/hero-tiger-claw-rake.json', OUT / 'body')
    fx_report = build(ROOT / 'docs/art/vfx-tiger-ring-swipes.json', OUT / 'effects')
    assert fx_report['palette'] == body_report['palette']
    body = Image.open(OUT / 'body/hero_tiger_claw_rake.png').convert('RGBA')
    effects = Image.open(OUT / 'effects/vfx_tiger_ring_swipes.png').convert('RGBA')
    # Bake the same per-tick visibility mask into streamable native frames.
    # The source art stays intact; this is animation playback, not a moving tile.
    playback = {}
    native_frames = []
    clips = {}
    for side in ['left', 'right']:
        clip = fx_report['clips'][side]
        tiles = [effects.crop((0, (clip['start'] + i) * 64, 64,
                              (clip['start'] + i + 1) * 64)) for i in range(4)]
        tiles = tiles[:3] + [erase_tail(tiles[3], side, (step + 1) / 6) for step in range(6)]
        durations = [2, 2, 4] + [1] * 6
        playback[side] = (tiles, durations)
        clips[side] = {'start': len(native_frames), 'count': len(tiles), 'ticks_60hz': durations}
        native_frames.extend(tiles)
    atlas = Image.new('RGBA', (64, len(native_frames) * 64))
    for i, tile in enumerate(native_frames):
        atlas.alpha_composite(tile, (0, i * 64))
    pixels, converted = index_frame(atlas, body_report['palette'], 128)
    write_bmp4(OUT / 'effects/ring_swipes_tail.bmp', *atlas.size, pixels, body_report['palette'])
    converted.save(OUT / 'effects/ring_swipes_tail.png')
    (OUT / 'effects/ring_swipes_tail.json').write_text(json.dumps({
        'type': 'sprite', 'width': 64, 'height': 64, 'bpp_mode': 'bpp_4'
    }, indent=2) + '\n')
    (OUT / 'effects/ring_swipes_tail.animation.json').write_text(json.dumps({
        'clips': clips, 'tail': 'back-to-front erasure in fixed ellipse coordinates',
        'blank_terminal_frame': True, 'palette_shared_with_body': True
    }, indent=2) + '\n')
    bg = Image.open(ROOT / 'graphics/arena_forest_causeway.bmp').convert('RGBA')
    x, y = (bg.width - 240) // 2, (bg.height - 160) // 2
    bg = bg.crop((x, y, x + 240, y + 160))
    frames = []
    for tick in range(80):
        age = tick - 12
        if 0 <= age < 36:
            local = age % 19
            pose = pose_at(local, BODY_TICKS) if local < 17 else 7
        else:
            pose = 0
        sprite = body.crop((0, pose * 32, 32, (pose + 1) * 32))
        scene = bg.copy()
        ImageDraw.Draw(scene).ellipse((112, 102, 129, 107), fill=(24, 27, 30, 255))
        layer = Image.new('RGBA', scene.size)
        for start, side in EVENTS:
            tiles, durations = playback[side]
            elapsed = age - start
            if 0 <= elapsed < sum(durations):
                tile = tiles[pose_at(elapsed, durations)]
                # Constant position, scale and heading for every frame and hit.
                layer.alpha_composite(tile, (RING_ORIGIN[0] - 32, RING_ORIGIN[1] - 32))
        far = layer.copy()
        far.paste((0, 0, 0, 0), (0, RING_ORIGIN[1], 240, 160))
        scene.alpha_composite(far)
        scene.alpha_composite(sprite, (104, 76))
        near = layer.copy()
        near.paste((0, 0, 0, 0), (0, 0, 240, RING_ORIGIN[1]))
        scene.alpha_composite(near)
        board = Image.new('RGB', (384, 320), (35, 34, 46))
        board.paste(scene.crop((56, 47, 184, 143)).convert('RGB').resize((384, 288), Image.Resampling.NEAREST), (0, 32))
        ImageDraw.Draw(board).text((12, 10), 'TIGER / LEFT RAKE > RIGHT RAKE', fill=(240, 232, 208))
        frames.append(board)
        if age in [6, 12, 16]:
            board.save(OUT / f'tail-forward-impact-{age}.png')
    colors = list(dict.fromkeys(tuple(c) for c in body_report['palette'] + [[35, 34, 46], [240, 232, 208]]))
    background = bg.convert('RGB').quantize(colors=220).getpalette()
    colors.extend(tuple(background[i:i+3]) for i in range(0, 660, 3))
    palette = Image.new('P', (1, 1))
    flat = [v for c in colors for v in c]
    palette.putpalette(flat + [0] * (768 - len(flat)))
    indexed = [frame.quantize(palette=palette, dither=Image.Dither.NONE) for frame in frames]
    for slow in [False, True]:
        name = 'ring-swipes-tail-forward' + ('-slow' if slow else '') + '.gif'
        indexed[0].save(OUT / name, save_all=True, append_images=indexed[1:],
                        duration=[40 if slow else (20, 10, 20)[t % 3] for t in range(80)],
                        loop=0, optimize=False, disposal=2)
    (OUT / 'review.json').write_text(json.dumps({
        'status': 'visual candidate, no gameplay changes', 'ring_origin': RING_ORIGIN,
        'ring_transform': 'fixed pixel placement; no runtime rotation/scale/drift',
        'forward_offset_from_previous': [8, 4],
        'body_ticks': BODY_TICKS, 'effect_ticks': [2, 2, 4, 6], 'events': EVENTS,
        'tail': 'six-step rear-to-tip erasure, remaining pixels retain original color and opacity',
        'native_playback_frames': 18, 'terminal_frame': 'intentionally transparent',
        'body_findings': body_report['warnings'], 'effect_findings': fx_report['warnings'],
        'palette_shared': True
    }, indent=2) + '\n')
    print('Ring swipe preview:', OUT)


if __name__ == '__main__':
    main()
