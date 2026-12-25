"""Review integrated tiger combo choreography at native scale and concept scale."""
import json
from PIL import Image, ImageDraw
from hero_art_pipeline import ROOT, build
from build_rose_attack_preview import pose_at

OUT = ROOT / 'build/hero-tiger-savage'


def main():
    manifest = ROOT / 'docs/art/hero-tiger-savage-combo.json'
    spec = json.loads(manifest.read_text())
    report = build(manifest, OUT)
    strip = Image.open(OUT / 'hero_tiger_savage_combo.png').convert('RGBA')
    source = Image.open((manifest.parent / spec['source']).resolve()).convert('RGBA')
    source.putalpha(source.getchannel('A').point(lambda a: a if a >= 128 else 0))
    cw, ch = source.width / 4, source.height / 2
    ticks = report['clips']['combo']['ticks_60hz']
    duration = sum(ticks)
    bg = Image.open(ROOT / 'graphics/arena_forest_causeway.bmp').convert('RGBA')
    x, y = (bg.width - 240) // 2, (bg.height - 160) // 2
    bg = bg.crop((x, y, x + 240, y + 160))
    frames, concept = [], []
    # Three connected combos expose the cadence instead of isolating each swing.
    sequence = [0] * 12
    for repeat in range(3):
        sequence += [pose_at(t, ticks) for t in range(duration)]
        if repeat < 2:
            sequence += [7] * 2
    sequence += [0] * 30
    for tick, pose in enumerate(sequence):
        scene = bg.copy()
        ImageDraw.Draw(scene).ellipse((111, 102, 130, 108), fill=(24, 27, 30, 255))
        tile = strip.crop((0, pose * 64, 64, (pose + 1) * 64))
        scene.alpha_composite(tile, (92, 51))
        board = Image.new('RGB', (384, 320), (35, 34, 46))
        board.paste(scene.crop((64, 48, 192, 144)).convert('RGB').resize((384, 288), Image.Resampling.NEAREST), (0, 32))
        ImageDraw.Draw(board).text((12, 10), 'TIGER / LOW RAKE > RISING HOOK', fill=(248, 240, 224))
        frames.append(board)
        col, row = pose % 4, pose // 4
        art = source.crop((round(col*cw), round(row*ch), round((col+1)*cw), round((row+1)*ch)))
        large = Image.new('RGBA', (384, 384), (35, 34, 46, 255))
        large.alpha_composite(art.resize((384, 384), Image.Resampling.BOX))
        concept.append(large.convert('RGB'))
        if pose in [2, 5] and tick < 30:
            board.save(OUT / f'impact-{pose}.png')
    for name, sequence_frames in [('combo', frames), ('combo-concept', concept)]:
        sample = Image.new('RGB', (384 * 3, sequence_frames[0].height))
        for i, index in enumerate([0, 16, 22]):
            sample.paste(sequence_frames[index], (i * 384, 0))
        palette = sample.quantize(colors=256)
        indexed = [frame.quantize(palette=palette, dither=Image.Dither.NONE) for frame in sequence_frames]
        for slow in [False, True]:
            filename = name + ('-slow' if slow else '') + '.gif'
            indexed[0].save(OUT / filename, save_all=True, append_images=indexed[1:],
                            duration=[40 if slow else (20, 10, 20)[t % 3] for t in range(len(indexed))],
                            loop=0, optimize=False, disposal=2)
    (OUT / 'review.json').write_text(json.dumps({
        'status': 'integrated choreography study; no combat changes',
        'ticks_60hz': ticks, 'combo_duration_ticks': duration, 'linked_combos': 3,
        'link_ticks': 2, 'root_position': [120, 105],
        'source_findings': report['warnings'],
        'integration': 'Separate 32px body and 64px VFX before production; stream tiles.'
    }, indent=2) + '\n')
    print('Tiger choreography preview:', OUT)


if __name__ == '__main__':
    main()
