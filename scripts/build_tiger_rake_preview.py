"""Build the revised outward claw-rake candidate without replacing other states."""
import json
from PIL import Image, ImageDraw
from hero_art_pipeline import ROOT, build
from build_rose_attack_preview import pose_at
from build_isometric_preview import project_sprite

OUT = ROOT / 'build/hero-tiger-rake'


def main():
    manifest = ROOT / 'docs/art/hero-tiger-claw-rake.json'
    report = build(manifest, OUT)
    strip = Image.open(OUT / 'hero_tiger_claw_rake.png').convert('RGBA')
    clip = report['clips']['attack_claws']
    ticks = clip['ticks_60hz']
    fx_report = build(ROOT / 'docs/art/vfx-tiger-rend.json', OUT / 'vfx-rend')
    assert fx_report['palette'] == report['palette']
    effects = Image.open(OUT / 'vfx-rend/vfx_tiger_rend.png').convert('RGBA')
    fx_size = 64
    floor = Image.open(ROOT / 'graphics/arena_forest_causeway.bmp').convert('RGBA')
    x, y = (floor.width - 240) // 2, (floor.height - 160) // 2
    floor = floor.crop((x, y, x + 240, y + 160))
    frames = []
    fx_frames = []
    total = 12 + sum(ticks) + 36
    for tick in range(total):
        age = tick - 12
        pose = pose_at(age, ticks) if 0 <= age < sum(ticks) else 0
        sprite = strip.crop((0, pose * 32, 32, (pose + 1) * 32))
        scene = floor.copy()
        ImageDraw.Draw(scene).ellipse((112, 102, 129, 107), fill=(24, 27, 30, 255))
        scene.alpha_composite(sprite, (104, 76))
        effect_scene = floor.copy()
        ImageDraw.Draw(effect_scene).ellipse((112, 102, 129, 107), fill=(24, 27, 30, 255))
        effect_layer = Image.new('RGBA', floor.size)
        for start, name in [(4, 'rake_down'), (11, 'rake_reverse')]:
            effect_clip = fx_report['clips'][name]
            elapsed = age - start
            if 0 <= elapsed < sum(effect_clip['ticks_60hz']):
                effect_pose = effect_clip['start'] + pose_at(elapsed, effect_clip['ticks_60hz'])
                tile = effects.crop((0, effect_pose * fx_size, fx_size, (effect_pose + 1) * fx_size))
                # Fixed projection and origin for every frame of both hits.
                # Only the authored scratch shapes change as they tear/fade.
                projected, offset = project_sprite(tile, (32, 32), 0, .9)
                # Claw cuts hang above the floor, so retain more vertical height
                # than a ground-hugging sword ribbon (0.8 rather than 0.5).
                projected = projected.resize((projected.width, round(projected.height * 1.6)), Image.Resampling.NEAREST)
                effect_layer.alpha_composite(projected, (127 + offset[0], 100 + round(offset[1] * 1.6)))
        # Ground-plane overlap matches the sword preview: far arc behind torso,
        # near arc in front, with the effect pivot fixed to the striking hand.
        far = effect_layer.copy()
        far.paste((0, 0, 0, 0), (0, 99, 240, 160))
        effect_scene.alpha_composite(far)
        effect_scene.alpha_composite(sprite, (104, 76))
        near = effect_layer.copy()
        near.paste((0, 0, 0, 0), (0, 0, 240, 99))
        effect_scene.alpha_composite(near)
        board = Image.new('RGB', (384, 320), (35, 34, 46))
        board.paste(scene.crop((64, 48, 192, 144)).convert('RGB').resize((384, 288), Image.Resampling.NEAREST), (0, 32))
        ImageDraw.Draw(board).text((12, 10), 'TIGER / FORWARD RAKE + REVERSE SWEEP', fill=(240, 232, 208))
        frames.append(board)
        effect_board = board.copy()
        effect_board.paste(effect_scene.crop((64, 48, 192, 144)).convert('RGB').resize((384, 288), Image.Resampling.NEAREST), (0, 32))
        fx_frames.append(effect_board)
        if age in [6, 13]:
            effect_board.save(OUT / f'claw-rend-impact-{age}.png')
        if age == 25:
            effect_board.save(OUT / 'claw-rend-lingering.png')
    # A single palette prevents background and sprite colors flickering per frame.
    colors = list(dict.fromkeys(tuple(c) for c in report['palette'] + [[35, 34, 46], [240, 232, 208]]))
    background = floor.convert('RGB').quantize(colors=220).getpalette()
    colors.extend(tuple(background[i:i+3]) for i in range(0, 660, 3))
    palette = Image.new('P', (1, 1))
    flattened = [v for c in colors for v in c]
    palette.putpalette(flattened + [0] * (768 - len(flattened)))
    for prefix, sequence in [('claw-rake', frames), ('claw-rake-rend', fx_frames)]:
        indexed = [frame.quantize(palette=palette, dither=Image.Dither.NONE) for frame in sequence]
        for slow in [False, True]:
            name = prefix + ('-slow' if slow else '') + '.gif'
            indexed[0].save(OUT / name, save_all=True, append_images=indexed[1:],
                            duration=[40 if slow else (20, 10, 20)[t % 3] for t in range(total)],
                            loop=0, optimize=False, disposal=2)
    (OUT / 'review.json').write_text(json.dumps({
        'status': 'replacement melee candidate; no ROM changes',
        'native_size': [32, 32], 'ticks_60hz': ticks,
        'change': 'outward diagonal rake, reverse sweep, distinct torso rotation and three-tick impacts',
        'source_findings': report['warnings'],
        'vfx': {'tile_size': [64, 64], 'frames': 8, 'shared_body_palette': True,
                'ground_origin': [127, 100], 'duration_per_hit_ticks': 16,
                'onset_ticks': [4, 11], 'bright_arc_ticks': [6, 13],
                'body_end_tick': 22, 'effect_end_tick': 27,
                'fixed_heading_degrees': 0, 'fixed_scale': .9,
                'vertical_projection': .8,
                'outward_drift_pixels': 0,
                'source_findings': fx_report['warnings'], 'combat_range_changed': False}
    }, indent=2) + '\n')
    print('Revised claw-rake previews:', OUT)


if __name__ == '__main__':
    main()
