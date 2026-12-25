"""Short rooted hop-spin with approved fixed ring swipes and rear-to-tip tails."""
import json
from PIL import Image, ImageDraw
from hero_art_pipeline import ROOT, build
from build_rose_attack_preview import pose_at
from build_tiger_ring_preview import BODY_TICKS, erase_tail

OUT = ROOT / 'build/hero-tiger-hop-spin'


def forward_offset(tick):
    """Small southeast burst on takeoff, easing to a stop before landing."""
    if tick < 4:
        return (0, 0)
    progress = min(1, (tick - 3) / 8)
    eased = 1 - (1 - progress) ** 2
    return (round(8 * eased), round(4 * eased))


def main(spin_manifest=None, normal_manifest=None, output=None, label_prefix='TIGER',
         combo_label='RAKE > RAKE > HOP SPIN', effect_label='CLAW SWIPE'):
    """Shared preview rig for paired-weapon heroes; defaults preserve tiger review."""
    out = output or OUT
    manifest = spin_manifest or ROOT / 'docs/art/hero-tiger-hop-spin.json'
    normal_manifest = normal_manifest or ROOT / 'docs/art/hero-tiger-claw-rake.json'
    spec = json.loads(manifest.read_text())
    spin = build(manifest, out / 'body')
    normal = build(normal_manifest, out / 'normal')
    fx_manifest = ROOT / 'docs/art/vfx-tiger-ring-swipes.json'
    fx_spec = json.loads(fx_manifest.read_text())
    fx_spec['palette'] = spec['palette']
    fx = build(fx_manifest, out / 'effects', spec_override=fx_spec)
    assert spin['palette'] == normal['palette'] == fx['palette']
    spin_art = Image.open(out / 'body' / (spin['name']+'.png')).convert('RGBA')
    normal_art = Image.open(out / 'normal' / (normal['name']+'.png')).convert('RGBA')
    effects = Image.open(out / 'effects' / (fx['name']+'.png')).convert('RGBA')
    effect_tiles = {}
    for side in ['left', 'right']:
        start = fx['clips'][side]['start']
        tiles = [effects.crop((0, (start+i)*64, 64, (start+i+1)*64)) for i in range(4)]
        effect_tiles[side] = tiles[:3] + [erase_tail(tiles[3], side, (i+1)/6) for i in range(6)]
    bg = Image.open(ROOT / 'graphics/arena_forest_causeway.bmp').convert('RGBA')
    x, y = (bg.width-240)//2, (bg.height-160)//2
    bg = bg.crop((x, y, x+240, y+160))
    spin_ticks = spin['clips']['spin']['ticks_60hz']
    hop = spec['playback']['hop_pixels']
    colors = list(dict.fromkeys(tuple(c) for c in spin['palette'] + [[35,34,46],[240,232,208]]))
    background = bg.convert('RGB').quantize(colors=220).getpalette()
    colors += [tuple(background[i:i+3]) for i in range(0,660,3)]
    palette = Image.new('P',(1,1))
    flat = [v for color in colors for v in color]
    palette.putpalette(flat+[0]*(768-len(flat)))
    for combo, moving in [(False, False), (True, False), (False, True), (True, True)]:
        spin_start = 19 if combo else 0
        events = [(spin_start+4,'left',(120,95),[1,1,4]+[1]*6),
                  (spin_start+5,'right',(120,95),[1,1,4]+[1]*6)]
        if combo:
            events = [(2,'left',(128,99),[2,2,4]+[1]*6),
                      (8,'right',(128,99),[2,2,4]+[1]*6)] + events
        total = 12 + spin_start + sum(spin_ticks) + 30
        frames = []
        for tick in range(total):
            age = tick-12
            spin_age = age-spin_start
            if combo and age < spin_start:
                pose = pose_at(age,BODY_TICKS) if 0 <= age < 17 else 7 if age >=17 else 0
                sprite = normal_art.crop((0,pose*32,32,(pose+1)*32))
                lift = 0
            else:
                pose = pose_at(spin_age,spin_ticks) if 0 <= spin_age < sum(spin_ticks) else 7 if spin_age>=sum(spin_ticks) else 0
                sprite = spin_art.crop((0,pose*32,32,(pose+1)*32))
                if pose in spec['playback']['hflip_poses']:
                    sprite = sprite.transpose(Image.Transpose.FLIP_LEFT_RIGHT)
                lift = hop[pose] if 0 <= spin_age < sum(spin_ticks) else 0
            dx, dy = forward_offset(spin_age) if moving else (0, 0)
            scene = bg.copy()
            shrink = lift//2
            ImageDraw.Draw(scene).ellipse((112+shrink+dx,102+dy,129-shrink+dx,107+dy),fill=(24,27,30,255))
            far, near = Image.new('RGBA',scene.size), Image.new('RGBA',scene.size)
            for start, side, origin, durations in events:
                elapsed = age-start
                if 0 <= elapsed < sum(durations):
                    if start >= spin_start + 4:
                        origin = (origin[0] + dx, origin[1] + dy)
                    tile = effect_tiles[side][pose_at(elapsed,durations)]
                    layer = Image.new('RGBA',scene.size)
                    layer.alpha_composite(tile,(origin[0]-32,origin[1]-32))
                    back = layer.copy()
                    back.paste((0,0,0,0),(0,origin[1],240,160))
                    far.alpha_composite(back)
                    layer.paste((0,0,0,0),(0,0,240,origin[1]))
                    near.alpha_composite(layer)
            scene.alpha_composite(far)
            scene.alpha_composite(sprite,(104+dx,76+dy-lift))
            scene.alpha_composite(near)
            board = Image.new('RGB',(384,320),(35,34,46))
            board.paste(scene.crop((56,43,184,139)).convert('RGB').resize((384,288),Image.Resampling.NEAREST),(0,32))
            label = label_prefix + (' / ' + combo_label if combo else ' / SHORT HOP + 360 ' + effect_label)
            if moving and not combo:
                label = label_prefix + ' / FORWARD HOP + 360 ' + effect_label
            ImageDraw.Draw(board).text((12,10),label,fill=(240,232,208))
            frames.append(board.quantize(palette=palette,dither=Image.Dither.NONE))
            if not combo and spin_age in [6,8,12]:
                board.save(out / f'spin{"-forward" if moving else ""}-pose-{spin_age}.png')
        for slow in [False,True]:
            name = ('combo-spin' if combo else 'hop-spin') + ('-forward' if moving else '') + ('-slow' if slow else '') + '.gif'
            frames[0].save(out/name,save_all=True,append_images=frames[1:],
                           duration=[40 if slow else (20,10,20)[i%3] for i in range(total)],
                           loop=0,optimize=False,disposal=2)
    (out/'review.json').write_text(json.dumps({
        'status':'visual candidate, no game integration', 'spin_ticks':spin_ticks,
        'hop_pixels':hop, 'max_hop_pixels':max(hop), 'root':[120,105],
        'hflip_poses':spec['playback']['hflip_poses'], 'spin_ring_center':[120,95],
        'normal_ring_center':[128,99], 'effects':'approved arc art and rear-to-tip erasure',
        'forward_variant': {'delta':[8,4], 'window_ticks':[4,12], 'curve':'ease out',
                            'landing_root':[128,109], 'ring_follows_root':True,
                            'shadow_follows_root':True, 'preserves_landing_position':True},
        'source_findings':spin['warnings'], 'normal_findings':normal['warnings'],
        'effect_findings':fx['warnings']
    },indent=2)+'\n')
    print(label_prefix+' hop-spin previews:',out)


if __name__ == '__main__':
    main()
