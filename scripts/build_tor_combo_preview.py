"""Three authored axe swipes followed by the approved thrown-axe spin."""
import json,sys,subprocess,hashlib
from PIL import Image,ImageDraw
from hero_art_pipeline import ROOT,build,palette_colors
from gba_bmp import write_bmp4

MANIFEST=ROOT/'docs/art/hero-tor-combo.json'
TRAIL='--axe-trail' in sys.argv
MOMENTUM='--momentum' in sys.argv or TRAIL
OUT=ROOT/('build/hero-tor-combo-trail' if TRAIL else 'build/hero-tor-combo-momentum' if MOMENTUM else 'build/hero-tor-combo')

def pose_at(age,durations):
    for pose,duration in enumerate(durations):
        if age<duration:return pose
        age-=duration
    return len(durations)-1

def extract(path,size,count):
    atlas=Image.open(path).convert('RGBA');w,h=size
    return [atlas.crop((0,i*h,w,(i+1)*h)) for i in range(count)]

def main():
    OUT.mkdir(parents=True,exist_ok=True);spec=json.loads(MANIFEST.read_text())
    palette_spec=json.loads((MANIFEST.parent/spec['palette_from']).read_text())
    spec['palette']=palette_spec['palette'];palette=palette_colors(spec)
    momentum=None
    if MOMENTUM:
        from tor_momentum_art import profile,prepare_release
        momentum=profile()
        spec['clips'][2]['source']=str(prepare_release(OUT))
        spec['clips'][2]['ticks_60hz']=momentum['third_ticks']
        spec['combo']['spin_start']=spec['combo']['starts'][2]+momentum['release_in_third']
        spec['status']=momentum['status']
    reports=[];attacks={}
    for clip in spec['clips']:
        image=Image.open(MANIFEST.parent/clip['source'])
        override=dict(spec,name='tor_'+clip['name'],source=clip['source'],grid=clip['grid'],
            scale=spec['cell_height_native']/(image.height/clip['grid'][1]),clips=[clip])
        r=build(MANIFEST,OUT/clip['name'],spec_override=override);reports.append(r)
        attacks[clip['name']]=extract(OUT/clip['name']/(r['name']+'.png'),(64,64),6)
    effect=spec['effect'];image=Image.open(MANIFEST.parent/effect['source'])
    fxspec=dict(spec,name='tor_swipe_fx',source=effect['source'],grid=effect['grid'],
        frame_size=[64,64],source_anchor=[.5,.5],target_anchor=[32,32],
        scale=64/(image.height/2),clips=[dict(name='swipe',cells=list(range(6)),ticks_60hz=effect['ticks_60hz'],loop=False)])
    r=build(MANIFEST,OUT/'fx',spec_override=fxspec);reports.append(r)
    fx=extract(OUT/'fx/tor_swipe_fx.png',(64,64),6)
    # Native compositing of the new arc gives the return cut its reverse
    # direction and the third cut a steeper descending angle.
    effects=[fx,[f.transpose(Image.Transpose.FLIP_LEFT_RIGHT) for f in fx],
             [f.rotate(-20,resample=Image.Resampling.NEAREST) for f in fx]]
    subprocess.run([sys.executable,str(ROOT/'scripts/build_tor_orbit_preview.py'),'--hand-axe'],check=True)
    profile=json.loads((ROOT/'docs/art/tor-hand-axe.json').read_text());orbit_out=ROOT/profile['output_directory']
    spin=extract(orbit_out/'body/tor_orbit_body.png',(32,32),8)
    axes=extract(orbit_out/'tor_axe_angles.png',(32,32),64)
    orbit=json.loads((orbit_out/'review.json').read_text());spin_frames=orbit['frames']
    idle_body=spin[7];idle_pos=(44,77);spin_body_pos=(44,77)
    if MOMENTUM:
        from tor_momentum_art import load_study
        spin,spin_frames,new_orbit,r=load_study(MANIFEST,OUT,spec,attacks['swipe3'])
        reports.append(r);orbit.update(new_orbit)
        idle_body=spin[7];idle_pos=(28,53);spin_body_pos=(28,53)
    bg=Image.open(ROOT/'graphics/arena_forest_brook.bmp').convert('RGBA').crop((440,176,680,336))
    combo=spec['combo'];ledger=[]
    trail_spec=json.loads((ROOT/'docs/art/tor-spin-trail.json').read_text()) if TRAIL else None
    def scene_at(tick,only=None):
        body=idle_body;body_pos=idle_pos;weapon=axes[0];weapon_pos=(profile['grip_center_x']-16,79)
        weapon_behind=False;arc=None;arc_pos=(34,58);label='READY';which=None;phase=-1
        trails=[]
        for i,clip in enumerate(spec['clips']):
            start=combo['starts'][i] if only is None else 18
            age=tick-start
            if only is not None and only!=i and not (MOMENTUM and only==3 and i==2):continue
            if 0<=age<sum(clip['ticks_60hz']):
                which=i;phase=age;label='SWIPE '+str(i+1)
                body=attacks[clip['name']][pose_at(age,clip['ticks_60hz'])];body_pos=(28,53)
                weapon=None # the one held hand axe is authored into this clip
                fx_age=age-clip['effect_tick']
                if 0<=fx_age<sum(effect['ticks_60hz']):
                    arc=effects[i][pose_at(fx_age,effect['ticks_60hz'])]
                    arc_pos=(24 if i==1 else 34,62 if i==2 else 58)
                break
        spin_start=combo['spin_start'] if only is None else 18
        if MOMENTUM and only in (2,3):spin_start=18+momentum['release_in_third']
        age=tick-spin_start
        if (only is None or only==3 or (MOMENTUM and only==2)) and 0<=age<len(spin_frames):
            sample=spin_frames[age];which=3;phase=age;label='SPIN / '+sample['stage'].upper()
            body=spin[sample['pose']];body_pos=spin_body_pos
            weapon=axes[round(sample['rotation']*64/360)%64]
            weapon_pos=tuple(c-16 for c in sample['axe_center']);weapon_behind=sample['behind']
            if TRAIL and sample['stage']=='orbit':
                # Reuse actual older weapon poses and positions, oldest first.
                # The bright leading axe remains the only physical weapon.
                for entry in reversed(trail_spec['samples']):
                    previous_age=age-entry['delay_ticks']
                    if previous_age<0:continue
                    previous=spin_frames[previous_age]
                    if previous['stage']!='orbit':continue
                    ghost=axes[round(previous['rotation']*64/360)%64].copy()
                    opacity=entry['opacity']
                    ghost.putalpha(ghost.getchannel('A').point(lambda a:a*opacity//255))
                    trails.append((ghost,tuple(c-16 for c in previous['axe_center']),previous['behind'],entry['delay_ticks']))
            if not MOMENTUM:arc=None
        scene=bg.copy();ImageDraw.Draw(scene).ellipse((50,103,70,109),fill=(30,36,32,255))
        fx_layer=Image.new('RGBA',scene.size)
        if arc:fx_layer.alpha_composite(arc,arc_pos)
        far=fx_layer.copy();far.paste((0,0,0,0),(0,91,240,160));scene.alpha_composite(far)
        for ghost,position,behind,_ in trails:
            if behind:scene.alpha_composite(ghost,position)
        if weapon is not None and weapon_behind:scene.alpha_composite(weapon,weapon_pos)
        scene.alpha_composite(body,body_pos)
        near=fx_layer.copy();near.paste((0,0,0,0),(0,0,240,91));scene.alpha_composite(near)
        for ghost,position,behind,_ in trails:
            if not behind:scene.alpha_composite(ghost,position)
        if weapon is not None and not weapon_behind:scene.alpha_composite(weapon,weapon_pos)
        return scene,label,dict(tick=tick,clip=which,phase=phase,axe_instances=1,fx_instances=int(arc is not None),
            trail_instances=len(trails),trail_delays=[entry[3] for entry in trails])
    colors=list(dict.fromkeys(palette+[(40,43,42),(248,240,216)]))
    bgp=bg.convert('RGB').quantize(colors=220).getpalette()
    colors+=list(dict.fromkeys(tuple(bgp[i:i+3]) for i in range(0,660,3)))
    fixed=Image.new('P',(1,1));flat=[c for rgb in colors for c in rgb];fixed.putpalette(flat+[0]*(768-len(flat)))
    def export(name,length,only=None):
        full=[];close=[]
        for tick in range(length):
            scene,label,row=scene_at(tick,only)
            if only is None:ledger.append(row)
            board=Image.new('RGB',(480,348),(40,43,42))
            ImageDraw.Draw(board).text((10,9),'TOR / '+label,fill=(248,240,216))
            board.paste(scene.convert('RGB').resize((480,320),Image.Resampling.NEAREST),(0,28));full.append(board)
            detail=Image.new('RGB',(384,320),(40,43,42))
            ImageDraw.Draw(detail).text((10,10),'TOR / '+label,fill=(248,240,216))
            detail.paste(scene.crop((8,47,136,143)).convert('RGB').resize((384,288),Image.Resampling.NEAREST),(0,32));close.append(detail)
        cadence=([20,10,20]*((length+2)//3))[:length]
        for suffix,frames in [('',full),('-close',close)]:
            indexed=[f.quantize(palette=fixed,dither=Image.Dither.NONE) for f in frames]
            for slow,mult in [('',1),('-slow',2)]:
                indexed[0].save(OUT/(name+suffix+slow+'.gif'),save_all=True,append_images=indexed[1:],
                    duration=[d*mult for d in cadence],loop=0,disposal=2)
    export('combo',combo['loop_ticks'])
    for i,name in enumerate(['swipe1','swipe2','swipe3','spin']):export(name,90 if i==3 or (MOMENTUM and i==2) else 66,i)
    frames=[]
    for name in ['swipe1','swipe2','swipe3']:frames+=attacks[name]
    atlas=Image.new('RGBA',(64,len(frames)*64))
    for i,tile in enumerate(frames):atlas.alpha_composite(tile,(0,i*64))
    atlas.save(OUT/'tor_swipes.png')
    from hero_art_pipeline import index_frame
    pixels,_=index_frame(atlas,palette,128);write_bmp4(OUT/'tor_swipes.bmp',64,len(frames)*64,pixels,palette)
    (OUT/'tor_swipes.json').write_text(json.dumps(dict(type='sprite',width=64,height=64,bpp_mode='bpp_4'),indent=2)+'\n')
    contact=Image.new('RGB',(384*4,320*2))
    samples=[22,24,34,36,47,49,combo['spin_start']+12,combo['spin_start']+orbit['catch_tick']]
    if MOMENTUM:samples=[47,50,51,53,58,65,76,79]
    for i,tick in enumerate(samples):
        scene,label,_=scene_at(tick);tile=Image.new('RGB',(384,320),(40,43,42))
        ImageDraw.Draw(tile).text((10,10),label,fill=(248,240,216))
        tile.paste(scene.crop((8,47,136,143)).convert('RGB').resize((384,288),Image.Resampling.NEAREST),(0,32))
        contact.paste(tile,(i%4*384,i//4*320))
    contact.save(OUT/'contact.png')
    findings={r['name']:r['warnings'] for r in reports}
    assert not any('clipped' in w or 'empty frame' in w for r in reports for w in r['warnings']),findings
    assert [row['clip'] for row in ledger if row['phase']==0]==[0,1,2,3]
    assert all(row['axe_instances']==1 for row in ledger)
    if TRAIL:
        assert max(row['trail_instances'] for row in ledger)==trail_spec['max_trail_sprites']
        assert all(row['trail_instances']==0 for row in ledger if row['clip']!=3 or row['phase']>=orbit['catch_tick'])
    assert spin_frames[orbit['catch_tick']-1]['axe_center']==spin_frames[orbit['catch_tick']]['axe_center']
    (OUT/'review.json').write_text(json.dumps(dict(status=spec['status'],swipe_frames=18,spin_body_frames=8,
        swipe_frame_size=[64,64],spin_body_frame_size=[64,64] if MOMENTUM else [32,32],physical_axe=[20,18],
        starts=combo['starts'],spin_start=combo['spin_start'],orbit_ticks=orbit['flight_ticks'],
        swipe_driven_release=MOMENTUM,pre_orbit_idle_ticks=0 if MOMENTUM else profile['body_ticks'][0],
        trail_enabled=TRAIL,max_trail_sprites=max(row['trail_instances'] for row in ledger),
        axe_self_turns=orbit['weapon_self_turns'],findings=findings,frames=ledger),indent=2)+'\n')
    source=ROOT/'art/source/hero_tor/v005-combo'
    if not MOMENTUM:(source/'provenance.json').write_text(json.dumps(dict(tool='built-in imagegen',prompts='prompts.json',
        sources={name:hashlib.sha256((source/name).read_bytes()).hexdigest() for name in ['swipe1.png','swipe2.png','swipe3.png','swipe-fx.png']},
        processing=['anchored native reduction','shared RGB555 palette','reverse/steeper variants of original swipe FX','approved orbit study composition']),indent=2)+'\n')
    print('Tor complete four-hit attack study:',OUT/'combo-close.gif')

if __name__=='__main__':main()
