"""Original32px archery study:1 +1 +1 + five-arrow fan. No ROM installation."""
import json
import math
import sys
from PIL import Image,ImageDraw
from hero_art_pipeline import ROOT,build,palette_colors
from gba_bmp import write_bmp4

MANIFEST=ROOT/'docs/art/hero-wren-shots.json'
OUT=ROOT/'build/hero-wren-shots'

def pose_at(tick,ticks):
    for pose,duration in enumerate(ticks):
        if tick<duration:return pose
        tick-=duration
    return len(ticks)-1

def main():
    spec=json.loads(MANIFEST.read_text())
    jumping='--jump-fan' in sys.argv
    jump_heights=[0,0,1,3,5,7,8,8,8,7,5,3,1,0,0,0]
    if jumping:
        spec['clips'][1]['source']='../../art/source/hero_wren/v007-jump-fan/fan.png'
        spec['clips'][1]['source_anchors']=[[0.50,y] for y in [.93,.916,.881,.901,.93,.93]]
    spec['palette']=json.loads((MANIFEST.parent/spec['palette_from']).read_text())['palette']
    OUT.mkdir(parents=True,exist_ok=True)
    wind=None
    if '--whoosh' in sys.argv or '--whoosh-soft' in sys.argv:
        from build_wren_whoosh import build_effects
        wind=build_effects(ROOT/'docs/art/vfx-wren-whoosh-soft.json') if '--whoosh-soft' in sys.argv else build_effects()
    wind_variant=wind['single'].get('variant','') if wind else ''
    clips=[];reports=[]
    for clip in spec['clips']:
        source=Image.open(MANIFEST.parent/clip['source'])
        override=dict(spec,name='wren_'+clip['name'],source=clip['source'],grid=clip['grid'],
                      source_anchor=clip.get('source_anchor',spec['source_anchor']),
                      scale=spec['cell_height_native']/(source.height/clip['grid'][1]),clips=[clip])
        clip_out=OUT/(clip['name']+('-jump' if jumping and clip['name']=='attack_fan' else ''))
        report=build(MANIFEST,clip_out,spec_override=override)
        reports.append(report)
        strip=Image.open(clip_out/(report['name']+'.png')).convert('RGBA')
        clips.append([strip.crop((0,i*32,32,(i+1)*32)) for i in range(6)])
    palette=palette_colors(spec)
    projectile=spec['projectile']
    # Reduce the original imagegen arrow, preserving a broad native head and
    # fletching instead of losing its identity in a long thin concept crop.
    arrow=Image.open(MANIFEST.parent/projectile['source']).convert('RGBA')
    arrow.putalpha(arrow.getchannel('A').point(lambda a:255 if a>=128 else 0))
    arrow=arrow.crop(arrow.getbbox()).rotate(projectile['level_rotation_degrees'],
        resample=Image.Resampling.BICUBIC,expand=True)
    arrow.putalpha(arrow.getchannel('A').point(lambda a:255 if a>=128 else 0))
    arrow=arrow.crop(arrow.getbbox())
    arrow=arrow.resize(tuple(projectile['native_footprint']),Image.Resampling.BOX)
    base_arrow=Image.new('RGBA',(16,16));base_arrow.alpha_composite(arrow,((16-arrow.width)//2,(16-arrow.height)//2))
    angles=spec['combo']['fan_angles_degrees'];arrows={}
    sheet=Image.new('RGBA',(16,16*len(angles)));pixels=[]
    for i,angle in enumerate(angles):
        rotated=base_arrow.rotate(-angle,resample=Image.Resampling.NEAREST,expand=False)
        # Bind to the body's ivory/gold/outline roles. Skin colors would turn
        # averaged white feather/head clusters into a dull brown line.
        roles=[1,4,5,14,15];px=[]
        for r,g,b,a in rotated.getdata():
            px.append(0 if a<128 else min(roles,key=lambda j:
                2*(r-palette[j][0])**2+4*(g-palette[j][1])**2+(b-palette[j][2])**2))
        tile=Image.new('RGBA',(16,16))
        tile.putdata([palette[j]+(255,) if j else (0,0,0,0) for j in px])
        arrows[angle]=tile;pixels+=px
        sheet.alpha_composite(tile,(0,i*16))
    sheet.save(OUT/'wren_arrow.png')
    write_bmp4(OUT/'wren_arrow.bmp',16,sheet.height,pixels,palette)
    (OUT/'wren_arrow.json').write_text(json.dumps(dict(type='sprite',width=16,height=16,bpp_mode='bpp_4'),indent=2)+'\n')
    combo=spec['combo'];singles=combo['single_starts'];fan_start=combo['fan_start']
    releases=[dict(tick=start+spec['clips'][0]['release_tick'],angles=[0],volley=i)
              for i,start in enumerate(singles)]
    releases.append(dict(tick=fan_start+spec['clips'][1]['release_tick'],angles=angles,volley=3))
    arc_study=None
    green_study=None
    if '--green-flashes' in sys.argv or '--green-snap' in sys.argv or jumping:
        from wren_green_flashes import load_study
        green_study=load_study(ROOT/'docs/art/vfx-wren-green-snap.json') if '--green-snap' in sys.argv or jumping else load_study()
    if '--sai-arcs' in sys.argv:
        from wren_sai_arcs import load_study
        arc_study=load_study(releases)
    bg=Image.open(ROOT/'graphics/arena_forest_brook.bmp').convert('RGBA').crop((440,176,680,336))
    full,body_only,closeups=[],[],[];peak=0
    sample_step=1 if wind or arc_study or green_study else 2
    for tick in range(0,combo['loop_ticks'],sample_step):
        clip_index=0;pose=0;label='READY'
        for i,start in enumerate(singles):
            if start<=tick<start+sum(spec['clips'][0]['ticks_60hz']):
                pose=pose_at(tick-start,spec['clips'][0]['ticks_60hz']);label='SHOT '+str(i+1)
        if fan_start<=tick<fan_start+sum(spec['clips'][1]['ticks_60hz']):
            clip_index=1;pose=pose_at(tick-fan_start,spec['clips'][1]['ticks_60hz']);label='FAN'
        sprite=clips[clip_index][pose]
        fan_age=tick-fan_start
        lift=jump_heights[fan_age] if jumping and 0<=fan_age<len(jump_heights) else 0
        scene=bg.copy();draw=ImageDraw.Draw(scene)
        draw.ellipse((53+lift//4,103,68-lift//4,108),fill=(30,36,32,255))
        if arc_study:
            from wren_sai_arcs import layer_at
            arc_layer=layer_at(arc_study,tick,scene.size)
            far=arc_layer.copy();split=arc_study['fixed_arc_center'][1]
            far.paste((0,0,0,0),(0,split,240,160));scene.alpha_composite(far)
        scene.alpha_composite(sprite,(44,77-lift)) # same ground foot anchor16,29
        if arc_study:
            near=arc_layer.copy();near.paste((0,0,0,0),(0,0,240,split))
            scene.alpha_composite(near)
        if wind:
            # A fresh release takes over the decorative slot. This keeps the
            # stronger longer ribbons from piling up across the quick chain.
            newest=next((release for release in reversed(releases) if release['tick']<=tick),None)
            for release in [newest] if newest else []:
                age=tick-release['tick']
                effect=wind['fan' if release['volley']==3 else 'single']
                if 0<=age<sum(effect['ticks_60hz']):
                    fx=effect['frames'][pose_at(age,effect['ticks_60hz'])]
                    scene.alpha_composite(fx,(74-effect['anchor'][0],90-effect['anchor'][1]))
        if green_study:
            from wren_green_flashes import layer_at as green_layer_at
            fan_release=releases[-1]['tick']
            fx_lift=jump_heights[spec['clips'][1]['release_tick']] if jumping and tick>=fan_release else 0
            scene.alpha_composite(green_layer_at(green_study,tick,releases,scene.size),(0,-fx_lift))
        live=0
        for release in releases:
            age=tick-release['tick']
            if 0<=age<projectile['life_ticks']:
                for angle in release['angles']:
                    live+=1;r=math.radians(angle)
                    distance=age*projectile['flight_speed_pixels_per_tick']
                    shot_lift=jump_heights[spec['clips'][1]['release_tick']] if jumping and release['volley']==3 else 0
                    px=round(74+math.cos(r)*distance);py=round(90-shot_lift+math.sin(r)*distance)
                    scene.alpha_composite(arrows[angle],(px-8,py-8))
        peak=max(peak,live)
        board=Image.new('RGB',(480,348),(40,43,42));d=ImageDraw.Draw(board)
        effect_label='SAI ARC STUDY / ' if arc_study else (('BOLDER BOW WIND / ' if wind_variant else 'BOW WIND / ') if wind else 'SINGLE + SINGLE + SINGLE + FAN / ')
        if green_study:effect_label='GREEN BOW SNAP / ' if '--green-snap' in sys.argv else 'PAIRED GREEN FLASHES / '
        if jumping:effect_label='JUMP FAN / '
        d.text((10,8),'WREN / '+effect_label+label,fill=(240,224,192))
        board.paste(scene.convert('RGB').resize((480,320),Image.Resampling.NEAREST),(0,28))
        full.append(board)
        if arc_study:
            close=Image.new('RGB',(384,320),(40,43,42))
            ImageDraw.Draw(close).text((10,10),'WREN / LEFT > RIGHT > LEFT > FAN',fill=(240,224,192))
            close.paste(scene.crop((8,47,136,143)).convert('RGB').resize((384,288),Image.Resampling.NEAREST),(0,32))
            closeups.append(close)
        body=Image.new('RGBA',(48,48),(40,43,42,255));body.alpha_composite(sprite,(8,8))
        body_only.append(body.convert('RGB').resize((192,192),Image.Resampling.NEAREST))
    cadence=[20,10,20] if wind or arc_study or green_study else [30,30,40]
    durations=(cadence*((len(full)+2)//3))[:len(full)]
    prefix='combo-sai-arcs' if arc_study else (('combo-whoosh'+('-'+wind_variant if wind_variant else '')) if wind else 'combo')
    if green_study:prefix='combo-green-flashes'
    if '--green-snap' in sys.argv:prefix='combo-green-snap'
    if jumping:prefix='combo-jump-fan'
    exports=[(prefix+'.gif',full,1),(prefix+'-slow.gif',full,2)]
    if arc_study:
        exports += [(prefix+'-close.gif',closeups,1),(prefix+'-close-slow.gif',closeups,2)]
    if not wind and not arc_study and not green_study:exports.append(('body.gif',body_only,1))
    if arc_study or green_study:
        # Match the stable palette used by the approved Sai previews. Keep
        # original sprite colors rather than requantizing them every frame.
        colors=list(dict.fromkeys(palette+(green_study or arc_study)['palette']+[(40,43,42),(240,224,192)]))
        bg_count=min(220,256-len(colors))
        bg_colors=bg.convert('RGB').quantize(colors=bg_count).getpalette()
        colors+=list(dict.fromkeys(tuple(bg_colors[i:i+3]) for i in range(0,bg_count*3,3)))
        fixed_palette=Image.new('P',(1,1))
        flat=[c for color in colors for c in color]
        fixed_palette.putpalette(flat+[0]*(768-len(flat)))
        indexed={id(frames):[frame.quantize(palette=fixed_palette,dither=Image.Dither.NONE) for frame in frames]
                 for frames in [full,closeups]}
        exports=[(name,indexed[id(frames)],mult) for name,frames,mult in exports]
    for filename,frames,mult in exports:
        frames[0].save(OUT/filename,save_all=True,append_images=frames[1:],duration=[t*mult for t in durations],loop=0,disposal=2)
    findings={report['name']:report['warnings'] for report in reports}
    (OUT/(prefix.replace('combo','review',1)+'.json')).write_text(json.dumps(dict(status='animation_study_not_runtime',body_frames=12,
        frame_size=[32,32],projectile_frames=5,releases=releases,total_arrows=sum(len(r['angles']) for r in releases),
        peak_projectiles=peak,body_tiles_live=16,projectile_tiles_per_sprite=4,
        source_arrow=projectile['source'],wind_effects=bool(wind),wind_variant=wind_variant,
        sai_arc_effects=bool(arc_study),arc_center=arc_study['fixed_arc_center'] if arc_study else None,
        green_flash_effects=bool(green_study),
        jumping_fan=jumping,jump_heights=jump_heights if jumping else [],
        max_wind_sprites=1 if wind else 0,findings=findings),indent=2)+'\n')
    print('Wren original bow combo:',OUT/(prefix+'.gif'))
    print(json.dumps(findings,indent=2))

if __name__=='__main__':main()
