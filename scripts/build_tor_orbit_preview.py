"""Detached physical axe circles an empty-handed, spinning Tor, then is caught."""
import json,math,hashlib,sys
from PIL import Image,ImageDraw
from hero_art_pipeline import ROOT,build,palette_colors,index_frame
from gba_bmp import write_bmp4

OUT=ROOT/'build/hero-tor-orbit'
MANIFEST=ROOT/'docs/art/hero-tor.json'
SOURCE=ROOT/'art/source/hero_tor/v003-orbit-catch'
DURATIONS=[4,3,3,3,3,4,3,5]
RELEASE=4
CATCH=20
HAND_AXE='--hand-axe' in sys.argv
PROFILE=json.loads((ROOT/'docs/art/tor-hand-axe.json').read_text()) if HAND_AXE else {}
if HAND_AXE:
    OUT=ROOT/PROFILE['output_directory']
    DURATIONS=PROFILE['body_ticks']
    RELEASE=DURATIONS[0]
    CATCH=sum(DURATIONS[:6])
SELF_TURNS=PROFILE.get('weapon_self_turns',2)
GRIP_X=PROFILE.get('grip_center_x',71)
WEAPON_SOURCE=ROOT/PROFILE['weapon_source'] if HAND_AXE else SOURCE/'axe.png'

def pose_at(age):
    for i,duration in enumerate(DURATIONS):
        if age<duration:return i
        age-=duration
    return 7

def axe_motion(age):
    """One continuous orbital lap with independent axe spin and matched grip."""
    if RELEASE<=age<CATCH:
        p=(age-RELEASE)/(CATCH-RELEASE-1)
        envelope=min(1,p/.18,(1-p)/.18)
        theta=2*math.pi*p
        radius=GRIP_X-60+(32-(GRIP_X-60))*envelope
        x=60+radius*math.cos(theta)
        y=95-16*envelope*math.sin(theta)
        return (round(x),round(y)),round(-360*SELF_TURNS*p)%360,y<95,'orbit'
    return (GRIP_X,95),0,False,'catch' if CATCH<=age<CATCH+DURATIONS[6] else 'held'

def main():
    OUT.mkdir(parents=True,exist_ok=True)
    spec=json.loads(MANIFEST.read_text());palette=palette_colors(spec)
    image=Image.open(SOURCE/'body.png')
    body_spec=dict(spec,name='tor_orbit_body',source='../../art/source/hero_tor/v003-orbit-catch/body.png',
        grid=[4,2],frame_size=[32,32],source_anchor=[.5,.93],target_anchor=[16,29],
        scale=32/(image.height/2),clips=[dict(name='throw_spin_catch',cells=list(range(8)),
        ticks_60hz=DURATIONS,loop=False)])
    report=build(MANIFEST,OUT/'body',spec_override=body_spec)
    strip=Image.open(OUT/'body/tor_orbit_body.png').convert('RGBA')
    bodies=[strip.crop((0,i*32,32,(i+1)*32)) for i in range(8)]
    axe=Image.open(WEAPON_SOURCE).convert('RGBA')
    mask=axe.getchannel('A').point(lambda a:255 if a>=128 else 0)
    footprint=tuple(PROFILE.get('weapon_footprint',[28,16]))
    axe=axe.crop(mask.getbbox()).resize(footprint,Image.Resampling.BOX)
    weapon=Image.new('RGBA',(32,32));weapon.alpha_composite(axe,((32-axe.width)//2,(32-axe.height)//2))
    _,weapon=index_frame(weapon,palette,128)
    weapon.save(OUT/'tor_axe.png')
    rotations=[];pixels=[];atlas=Image.new('RGBA',(32,64*32))
    for i in range(64):
        tile=weapon.rotate(i*360/64,resample=Image.Resampling.NEAREST)
        px,tile=index_frame(tile,palette,128);rotations.append(tile);pixels+=px
        atlas.alpha_composite(tile,(0,i*32))
    atlas.save(OUT/'tor_axe_angles.png');write_bmp4(OUT/'tor_axe_angles.bmp',32,64*32,pixels,palette)
    bg=Image.open(ROOT/'graphics/arena_forest_brook.bmp').convert('RGBA').crop((440,176,680,336))
    full=[];close=[];observations=[];contact=[]
    loop_ticks=PROFILE.get('loop_ticks',108)
    contact_ages=[0,RELEASE]+[RELEASE+round((CATCH-RELEASE-1)*p) for p in [.25,.5,.75]]+[CATCH-2,CATCH-1,CATCH]
    for tick in range(loop_ticks):
        age=tick-18;active=0<=age<sum(DURATIONS)
        pose=pose_at(age) if active else 7
        center,angle,behind,stage=axe_motion(age) if active else ((GRIP_X,95),0,False,'ready')
        tile=rotations[round(angle*64/360)%64]
        scene=bg.copy();ImageDraw.Draw(scene).ellipse((50,103,70,109),fill=(30,36,32,255))
        if behind:scene.alpha_composite(tile,(center[0]-16,center[1]-16))
        scene.alpha_composite(bodies[pose],(44,77))
        if not behind:scene.alpha_composite(tile,(center[0]-16,center[1]-16))
        frame=Image.new('RGB',(480,348),(40,43,42))
        ImageDraw.Draw(frame).text((10,9),'TOR / DOUBLE-BIT HAND AXE' if HAND_AXE else 'TOR / THROW > ORBIT > CATCH',fill=(248,240,216))
        frame.paste(scene.convert('RGB').resize((480,320),Image.Resampling.NEAREST),(0,28));full.append(frame)
        detail=Image.new('RGB',(384,320),(40,43,42))
        ImageDraw.Draw(detail).text((10,10),'TOR / SLOWER ORBIT + MORE AXE SPIN' if HAND_AXE else 'TOR / THROWN AXE SPIN',fill=(248,240,216))
        detail.paste(scene.crop((8,47,136,143)).convert('RGB').resize((384,288),Image.Resampling.NEAREST),(0,32));close.append(detail)
        if active:observations.append(dict(age=age,pose=pose,axe_center=center,rotation=angle,behind=behind,stage=stage,axe_instances=1))
        if active and age in contact_ages:contact.append(detail)
    colors=list(dict.fromkeys(palette+[(40,43,42),(248,240,216)]))
    bgp=bg.convert('RGB').quantize(colors=220).getpalette()
    colors+=list(dict.fromkeys(tuple(bgp[i:i+3]) for i in range(0,660,3)))
    fixed=Image.new('P',(1,1));flat=[c for rgb in colors for c in rgb];fixed.putpalette(flat+[0]*(768-len(flat)))
    for name,frames in [('orbit',full),('orbit-close',close)]:
        frames=[f.quantize(palette=fixed,dither=Image.Dither.NONE) for f in frames]
        for suffix,mult in [('',1),('-slow',2)]:
            frames[0].save(OUT/(name+suffix+'.gif'),save_all=True,append_images=frames[1:],
                duration=[d*mult for d in ([20,10,20]*((loop_ticks+2)//3))[:loop_ticks]],loop=0,disposal=2)
    board=Image.new('RGB',(384*4,320*2))
    for i,tile in enumerate(contact):board.paste(tile,(i%4*384,i//4*320))
    board.save(OUT/'contact.png')
    (WEAPON_SOURCE.parent/'provenance.json').write_text(json.dumps(dict(tool='built-in imagegen',prompts='prompt.json' if HAND_AXE else 'prompts.json',
        sources={str(path.relative_to(ROOT)):hashlib.sha256(path.read_bytes()).hexdigest() for path in [SOURCE/'body.png',WEAPON_SOURCE]},
        processing=['native palette reduction','separate physical weapon rotation','elliptical orbit with depth sorting']),indent=2)+'\n')
    assert axe_motion(RELEASE)[0]==axe_motion(CATCH-1)[0]==axe_motion(CATCH)[0]
    assert all(row['pose'] in [1,2,3,4,5] for row in observations if row['stage']=='orbit')
    assert any(row['behind'] for row in observations) and any(not row['behind'] for row in observations if row['stage']=='orbit')
    assert not any('clipped' in w or 'empty frame' in w for w in report['warnings'])
    (OUT/'review.json').write_text(json.dumps(dict(status='art_study_not_runtime',body_frames=8,
        body_size=[32,32],weapon_size=[32,32],weapon_palette_shared=True,release_tick=RELEASE,
        catch_tick=CATCH,flight_ticks=CATCH-RELEASE,orbital_laps=1,weapon_self_turns=SELF_TURNS,
        weapon_footprint=footprint,
        axe_instances=1,findings=report['warnings'],frames=observations),indent=2)+'\n')
    print('Tor throw/orbit/catch preview:',OUT/'orbit-close.gif')

if __name__=='__main__':main()
