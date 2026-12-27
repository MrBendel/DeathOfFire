"""Gutter-aware release extraction and a throw-driven, continuous spin."""
import json,math,hashlib
from PIL import Image
from hero_art_pipeline import ROOT,build,index_frame,palette_colors
from gba_bmp import write_bmp4

def profile():return json.loads((ROOT/'docs/art/tor-momentum.json').read_text())

def prepare_release(out):
    spec=profile();source=ROOT/spec['source_directory'];image=Image.open(source/'release.png').convert('RGBA')
    # The extended axe crosses its nominal gutter, but stays well clear of
    # the next figure. Extract the full original drawing, without redrawing
    # or clipping it; remove that same gutter from the empty-handed pose.
    width=image.width/3;height=image.height/2;padding=round(width/8)
    cell_width=round(width)+2*padding
    sheet=Image.new('RGBA',(cell_width*3,image.height))
    for row in range(2):
        edges=[0,round(width),round(width*2),image.width] if row==0 else [0,round(width*1.094),round(width*2),image.width]
        for col in range(3):
            tile=image.crop((edges[col],round(row*height),edges[col+1],round((row+1)*height)))
            x=col*cell_width+padding+edges[col]-round(col*width)
            sheet.alpha_composite(tile,(x,round(row*height)))
    path=out/'release-extracted.png';sheet.save(path)
    return path

def load_study(manifest,out,base,third):
    settings=profile();source=ROOT/settings['source_directory']
    image=Image.open(source/'follow.png')
    override=dict(base,name='tor_momentum_follow',source=str(source/'follow.png'),grid=[3,2],
        scale=base['cell_height_native']/(image.height/2),
        clips=[dict(name='follow',cells=list(range(6)),ticks_60hz=settings['spin_ticks'][2:],loop=False)])
    report=build(manifest,out/'follow',spec_override=override)
    atlas=Image.open(out/'follow/tor_momentum_follow.png').convert('RGBA')
    follow=[atlas.crop((0,i*64,64,(i+1)*64)) for i in range(6)]
    for cell in settings['mirror_follow_cells']:follow[cell]=follow[cell].transpose(Image.Transpose.FLIP_LEFT_RIGHT)
    bodies=third[4:6]+follow
    durations=settings['spin_ticks'];catch=sum(durations[:6]);samples=[]
    assert catch==settings['flight_ticks']
    for age in range(sum(durations)):
        remaining=age;pose=7
        for index,duration in enumerate(durations):
            if remaining<duration:pose=index;break
            remaining-=duration
        if age<catch:
            p=age/(catch-1);theta=2*math.pi*p
            launch=min(1,p/.10);landing=max(0,(p-.80)/.20)
            smooth=landing*landing*(3-2*landing)
            radius=(settings['throw_center'][0]-60)+(settings['orbit_radius'][0]-(settings['throw_center'][0]-60))*launch
            radius=radius*(1-smooth)+(settings['catch_center'][0]-60)*smooth
            cy=settings['throw_center'][1]*(1-smooth)+settings['catch_center'][1]*smooth
            center=[round(60+radius*math.cos(theta)),round(cy-settings['orbit_radius'][1]*math.sin(theta))]
            angle=round(-360*settings['self_turns']*p)%360
            behind=center[1]<92;stage='orbit'
        else:center=settings['catch_center'];angle=0;behind=False;stage='catch' if pose==6 else 'held'
        samples.append(dict(age=age,pose=pose,axe_center=center,rotation=angle,behind=behind,stage=stage,axe_instances=1))
    assert samples[0]['pose']==0 and samples[0]['stage']=='orbit'
    assert samples[0]['axe_center']==settings['throw_center']
    assert samples[catch-1]['axe_center']==samples[catch]['axe_center']==settings['catch_center']
    spin=Image.new('RGBA',(64,64*8))
    for i,tile in enumerate(bodies):spin.alpha_composite(tile,(0,i*64))
    spin.save(out/'tor_momentum_spin.png')
    palette=palette_colors(base);pixels,_=index_frame(spin,palette,128)
    write_bmp4(out/'tor_momentum_spin.bmp',64,64*8,pixels,palette)
    (out/'tor_momentum_spin.json').write_text(json.dumps(dict(type='sprite',width=64,height=64,bpp_mode='bpp_4'),indent=2)+'\n')
    (source/'provenance.json').write_text(json.dumps(dict(tool='built-in imagegen',prompts='prompts.json',
        sources={name:hashlib.sha256((source/name).read_bytes()).hexdigest() for name in ['release.png','follow.png']},
        processing=['gutter-aware cell extraction preserving extended axe','anchored native palette reduction',
                    'mirrored rear-left and front-left continuation poses','continuous thrown-axe path']),indent=2)+'\n')
    return bodies,samples,dict(catch_tick=catch,flight_ticks=catch,weapon_self_turns=settings['self_turns']),report
