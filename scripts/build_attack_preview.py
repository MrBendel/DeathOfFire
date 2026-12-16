#!/usr/bin/env python3
"""Build the separate GBA swipe and synchronize it with the original hero study."""
from __future__ import annotations

import json
import math
from pathlib import Path
from PIL import Image, ImageDraw

from hero_art_pipeline import ROOT, build, encode_png


def pose_at(clip: dict, tick: int) -> int:
    for index, duration in enumerate(clip['ticks_60hz']):
        if tick < duration:
            return index
        tick -= duration
    return clip['count']-1


def effect_pose(clip: dict, tick: int, start: int) -> int | None:
    age = tick-start
    return pose_at(clip, age) if 0 <= age < sum(clip['ticks_60hz']) else None


def hero_tick(tick: int, timing: dict) -> int:
    return tick-min(max(tick-timing.get('hero_hold_tick',tick),0),timing.get('hero_hold_ticks',0))


def strip_frame(image: Image.Image, report: dict, clip: dict, pose: int) -> Image.Image:
    w, h = report['frame_size']
    y = (clip['start']+pose)*h
    return image.crop((0,y,w,y+h))


def scene(tick: int, hero: dict, fx: dict, hero_strip: Image.Image,
          fx_strip: Image.Image, timing: dict, enabled: bool = True) -> Image.Image:
    board = Image.new('RGB', (240,160), (54,48,60))
    draw = ImageDraw.Draw(board)
    for x in range(-160,400,32):
        draw.line((x,0,x+320,160),fill=(65,59,72))
        draw.line((x,0,x-320,160),fill=(65,59,72))
    attack = hero['clips'][timing['hero_clip']]
    body_tick = hero_tick(tick,timing)
    attacking = body_tick < sum(attack['ticks_60hz'])
    idle_key='idle_'+timing['hero_clip'].split('_',1)[1]
    clip = attack if attacking else hero['clips'].get(idle_key,hero['clips']['idle_se'])
    frame = strip_frame(hero_strip, hero, clip, pose_at(clip, body_tick if attacking else 0))
    if timing.get('flip_body',False):frame=frame.transpose(Image.Transpose.FLIP_LEFT_RIGHT)
    ax, ay = hero['anchor']
    board.paste(frame, (120-ax,100-ay), frame)
    swipe = fx['clips']['swipe_e']
    pose = effect_pose(swipe, tick, timing['effect_start_tick'])
    if enabled and pose is not None:
        frame = strip_frame(fx_strip, fx, swipe, pose)
        w,h = frame.size
        scale = timing.get('effect_scale',1)
        frame = frame.resize((round(w*scale),round(h*scale)),Image.Resampling.NEAREST)
        sx,sy = frame.width/w,frame.height/h
        w,h = frame.size
        angle = math.radians(timing['clockwise_degrees'])
        px,py = fx['anchor'][0]*sx,fx['anchor'][1]*sy
        rotated = frame.rotate(-timing['clockwise_degrees'],resample=Image.Resampling.NEAREST,expand=True)
        # Transform the emission pivot along with the image, not its bounding box.
        rx = rotated.width/2+(px-w/2)*math.cos(angle)-(py-h/2)*math.sin(angle)
        ry = rotated.height/2+(px-w/2)*math.sin(angle)+(py-h/2)*math.cos(angle)
        ox,oy = timing['origin_from_ground']
        board.paste(rotated,(round(120+ox-rx),round(100+oy-ry)),rotated)
    label = 'CUT' if timing['impact_start_tick'] <= tick < timing['impact_end_tick'] else 'ATTACK' if attacking else 'READY'
    draw.text((10,10),label,fill=(240,248,232))
    return board


def main() -> None:
    out = ROOT/'build/attack-art'
    manifest = ROOT/'docs/art/swipe.json'
    fx = build(manifest,out,strict=True)
    hero_out = ROOT/'build/hero-art-cyan'
    if not (hero_out/'animation.json').exists():
        build(ROOT/'docs/art/hero-se-cyan.json',hero_out,strict=True)
    hero = json.loads((hero_out/'animation.json').read_text(encoding='utf-8'))
    timing = json.loads(manifest.read_text(encoding='utf-8'))['preview']
    # Use the installed body sheet so the review and ROM select identical poses.
    with Image.open(ROOT/'graphics/hero_ash.bmp') as image:
        indexed=image.copy()
    hero_strip=Image.new('RGBA',indexed.size)
    hero_strip.putdata([tuple(hero['palette'][p])+(255,) if p else (0,0,0,0) for p in indexed.tobytes()])
    directions_out=ROOT/'build/runtime-source/hero-directions'
    if not (directions_out/'animation.json').exists():
        build(ROOT/'docs/art/hero-attacks.json',directions_out,strict=True)
    directional=json.loads((directions_out/'animation.json').read_text())
    directions_start=hero['frames']+1
    for direction in ['s','e','ne','n']:
        clip=dict(directional['clips']['attack_'+direction])
        clip['start']+=directions_start
        hero['clips']['attack_'+direction]=clip
        hero['clips']['idle_'+direction]={'start':clip['start'],'count':1,'ticks_60hz':[24],'loop':True,'poses':['ready']}
    hero['frames']=hero_strip.height//32
    hero['raw_tile_bytes']=hero_strip.width*hero_strip.height//2
    hero['runtime_source']='graphics/hero_ash.bmp'
    hero['directional_manifest']='docs/art/hero-attacks.json'
    with Image.open(out/f"{fx['name']}.png") as image:
        fx_strip = image.convert('RGBA')
    facings={key:{'clip':'attack_'+clip,'angle':angle,'flip':flip}
             for key,clip,angle,flip in [('S','s',90,False),('SE','se',27,False),('E','e',0,False),
                ('NE','ne',-27,False),('N','n',-90,False),('NW','ne',-153,True),('W','e',180,True),('SW','se',153,True)]}
    world_angles={'E':0,'SE':45,'S':90,'SW':135,'W':180,'NW':-135,'N':-90,'NE':-45}
    for key,facing in facings.items():facing['world_angle']=world_angles[key]
    payload = {'hero':hero,'fx':fx,'timing':timing,'facings':facings,
               'hero_image':'data:image/png;base64,'+encode_png(hero_strip),
               'fx_image':'data:image/png;base64,'+encode_png(fx_strip)}
    template = (ROOT/'scripts/templates/attack_preview.html').read_text(encoding='utf-8')
    (out/'review.html').write_text(template.replace('__PAYLOAD__',json.dumps(payload).replace('</','<\\/')),encoding='utf-8')
    (out/'attack.json').write_text(json.dumps({'hero':hero,'fx':fx,'timing':timing,'facings':facings},indent=2)+'\n',encoding='utf-8')
    colors = list(dict.fromkeys(tuple(c) for c in hero['palette']+fx['palette']+[[54,48,60],[65,59,72],[240,248,232]]))
    palette = Image.new('P',(1,1))
    palette.putpalette([v for color in colors for v in color]+[0]*(768-len(colors)*3))
    north=dict(timing,hero_clip='attack_n',clockwise_degrees=-90,origin_from_ground=[0,-18.7])
    frames = [scene(tick,hero,fx,hero_strip,fx_strip,north).resize((480,320),Image.Resampling.NEAREST)
              .quantize(palette=palette,dither=Image.Dither.NONE) for tick in range(timing['loop_ticks'])]
    frames[0].save(out/'attack.gif',save_all=True,append_images=frames[1:],duration=[20,10,20]*20,
                   loop=0,optimize=False,disposal=2)
    board = Image.new('RGB',(960,320))
    for index,tick in enumerate([3,5,6,7,8,10,12,16]):
        frame=scene(tick,hero,fx,hero_strip,fx_strip,north)
        ImageDraw.Draw(frame).text((10,145),f'tick {tick}',fill=(240,248,232))
        board.paste(frame,(index%4*240,index//4*160))
    board.save(out/'attack-contact.png')
    directions_board=Image.new('RGB',(240*5,160))
    for column,key in enumerate(['S','SE','E','NE','N']):
        facing=facings[key];angle=math.radians(facing['angle'])
        config=dict(timing,hero_clip=facing['clip'],clockwise_degrees=facing['angle'],
                    origin_from_ground=[math.cos(angle)*6.7,-12+math.sin(angle)*6.7])
        image=scene(7,hero,fx,hero_strip,fx_strip,config)
        ImageDraw.Draw(image).text((10,145),key,fill=(240,248,232))
        directions_board.paste(image,(column*240,0))
    directions_board.save(out/'directions.png')
    progression=json.loads(manifest.read_text())['progression']
    tier_frames=[]
    for tick in range(timing['loop_ticks']):
        board=Image.new('RGB',(720,160))
        for column,(name,scale) in enumerate(zip(progression['names'],progression['scales_x100'])):
            config=dict(timing,effect_scale=scale/100)
            image=scene(tick,hero,fx,hero_strip,fx_strip,config)
            label=f'{name} / '+('Starting attack' if column==0 else f'Wide Arc {column}')
            ImageDraw.Draw(image).text((10,142),label,fill=(240,248,232))
            board.paste(image,(column*240,0))
        tier_frames.append(board.resize((1440,320),Image.Resampling.NEAREST).quantize(palette=palette,dither=Image.Dither.NONE))
    tier_frames[0].save(out/'tiers.gif',save_all=True,append_images=tier_frames[1:],duration=[20,10,20]*20,loop=0,disposal=2)
    (out/'tiers.html').write_text('''<!doctype html><meta charset="utf-8"><meta name="viewport" content="width=device-width">
<title>Slash progression</title><style>body{background:#191923;color:#eee;font:16px system-ui;margin:24px}img{max-width:100%;image-rendering:pixelated}a{color:#8de2e4}</style>
<h1>Small → Medium → Large</h1><p>Start with a close slash. Each Wide Arc reward advances one size, up to Large.
The visible swipe and hit area scale together; attack timing stays the same.</p>
<img src="/attack/tiers.gif" alt="Small, medium and large slash animations side by side">
<p><a href="/attack">Inspect directions and range</a> · <a href="http://127.0.0.1:8080/">Play</a></p>''',encoding='utf-8')
    print(f'Attack study: {out / "review.html"}; GIF: {out / "attack.gif"}')


if __name__ == '__main__':
    main()
