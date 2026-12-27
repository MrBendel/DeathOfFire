"""Install original Tor art and bake directional motion without runtime matrices."""
import json,sys,math,subprocess,hashlib
from PIL import Image,ImageDraw
from hero_art_pipeline import ROOT,build,palette_colors,index_frame
from install_sai_art import save

OUT=ROOT/'build/tor-runtime'
SOURCE=ROOT/'art/source/hero_tor/v007-runtime'
MANIFEST=ROOT/'docs/art/hero-tor.json'

def main():
    OUT.mkdir(parents=True,exist_ok=True);base=json.loads(MANIFEST.read_text());palette=palette_colors(base)
    reports=[]
    def convert(name,file,grid,size=(32,32),native_height=32,anchor=(16,29)):
        image=Image.open(SOURCE/file)
        spec=dict(base,name=name,source=str(SOURCE/file),grid=grid,frame_size=list(size),
            source_anchor=[.5,.93],target_anchor=list(anchor),scale=native_height/(image.height/grid[1]),
            clips=[dict(name='all',cells=list(range(grid[0]*grid[1])),ticks_60hz=[1]*(grid[0]*grid[1]),loop=False)])
        r=build(MANIFEST,OUT/name,spec_override=spec);reports.append(r)
        im=Image.open(OUT/name/(name+'.png')).convert('RGBA');w,h=size
        return [im.crop((0,i*h,w,(i+1)*h)) for i in range(grid[0]*grid[1])]
    locomotion=convert('tor_locomotion','locomotion.png',[4,6])
    down=convert('tor_down','down.png',[3,2])
    utility=convert('tor_utility','utility.png',[4,3])
    rear=convert('tor_rear_attacks','rear-attacks.png',[3,6],(64,64),32,(32,53))
    subprocess.run([sys.executable,str(ROOT/'scripts/build_tor_combo_preview.py'),'--axe-trail'],check=True)
    preview=ROOT/'build/hero-tor-combo-trail'
    def frames(path,w,h,count):
        im=Image.open(path).convert('RGBA');return [im.crop((0,i*h,w,(i+1)*h)) for i in range(count)]
    front1=frames(preview/'swipe1/tor_swipe1.png',64,64,6)
    front2=frames(preview/'swipe2/tor_swipe2.png',64,64,6)
    release=frames(preview/'swipe3/tor_swipe3.png',64,64,6)
    # Retain a held-axe third cut when the fourth press was not queued.
    third_spec=json.loads((ROOT/'docs/art/hero-tor-combo.json').read_text());third_spec['palette']=base['palette']
    clip=third_spec['clips'][2];im=Image.open(ROOT/'docs/art'/clip['source'])
    third_spec.update(name='tor_third_normal',source=clip['source'],grid=[3,2],
        scale=third_spec['cell_height_native']/(im.height/2),clips=[clip])
    r=build(ROOT/'docs/art/hero-tor-combo.json',OUT/'third',spec_override=third_spec);reports.append(r)
    third=frames(OUT/'third/tor_third_normal.png',64,64,6)
    spin=frames(preview/'tor_momentum_spin.png',64,64,8)
    def pad(tile):
        result=Image.new('RGBA',(64,64));result.alpha_composite(tile,(16,24));return result
    body=[pad(tile) for tile in locomotion[:4]+locomotion[4:10]+locomotion[12:18]+down+locomotion[22:24]]
    # 0..3 idle,4..21 run,22 hurt,23 dash,24..25 fall,26..29 death,
    # 30 rear catch,31 empty-handed rear recovery.
    body += [pad(tile) for tile in utility[4:6]+utility[:4]+utility[6:8]]
    assert len(body)==32
    rear_normal3=rear[12:16]+[body[2],body[3]]
    body+=front1+front2+third+release+rear[:6]+rear[6:12]+rear[12:18]+rear_normal3+spin
    # Complete the rear-starting turn through front and back views, with a
    # dedicated rear catch rather than a front catch shown while aiming away.
    body+=rear[16:18]+[spin[4],spin[5],spin[1],spin[2],pad(utility[6]),pad(utility[7])]
    assert len(body)==96
    atlas=Image.new('RGBA',(64,96*64))
    for i,tile in enumerate(body):atlas.alpha_composite(tile,(0,i*64))
    save('hero_tor',atlas,palette,64)
    camp=Image.new('RGBA',(32,4*32))
    for i,tile in enumerate(utility[8:]):camp.alpha_composite(tile,(0,i*32))
    save('camp_hero_tor',camp,palette,32)
    orbit_profile=json.loads((ROOT/'docs/art/tor-hand-axe.json').read_text())
    axes=frames(ROOT/orbit_profile['output_directory']/'tor_axe_angles.png',32,32,64)
    sheet=Image.new('RGBA',(32,64*32))
    for i,tile in enumerate(axes):sheet.alpha_composite(tile,(0,i*32))
    save('tor_axe',sheet,palette,32)
    # Share the existing global shadow blend and use progressively muted
    # palette roles. Whole silhouettes avoid a checkerboard motion trail.
    shade={8:7,7:6,6:5,15:14,14:13,13:12,11:10,10:9}
    for level in range(3):
        result=Image.new('RGBA',sheet.size)
        for i,tile in enumerate(axes):
            px,_=index_frame(tile,palette,128)
            for n,value in enumerate(px):
                if value:px[n]=shade.get(value,value) if level==0 else 6 if level==1 else 5
            ghost=Image.new('RGBA',(32,32));ghost.putdata([palette[v]+(255,) if v else (0,0,0,0) for v in px])
            result.alpha_composite(ghost,(0,i*32))
        save('tor_trail_'+str(level),result,palette,32)
    fx=frames(preview/'fx/tor_swipe_fx.png',64,64,6)
    effects=[fx,[x.transpose(Image.Transpose.FLIP_LEFT_RIGHT) for x in fx],
             [x.rotate(-20,resample=Image.Resampling.NEAREST) for x in fx]]
    degrees=[45,90,45,0,0,315,270,315];screen_degrees=[27,90,27,0,0,333,270,333]
    baked=[]
    for cut in effects:
        for direction,degrees_value in enumerate(degrees):
            a=math.radians(degrees_value);c=math.cos(a);s=math.sin(a)
            for tile in cut:
                compact=Image.new('RGBA',(64,64));compact.alpha_composite(tile.resize((48,48),Image.Resampling.NEAREST),(8,8))
                transformed=compact.transform((64,64),Image.Transform.AFFINE,
                    (c,-2*s,32-32*c+64*s,.5*s,c,32-16*s-32*c),resample=Image.Resampling.NEAREST)
                if direction in [0,3,5]:transformed=transformed.transpose(Image.Transpose.FLIP_LEFT_RIGHT)
                baked.append(transformed)
    for half in range(2):
        atlas=Image.new('RGBA',(64,len(baked)*32))
        for i,tile in enumerate(baked):atlas.alpha_composite(tile.crop((0,half*32,64,(half+1)*32)),(0,i*32))
        save('tor_swipe_'+str(half),atlas,palette,32)
    # Rotate the approved isometric floor path in its unflattened plane.
    from tor_momentum_art import profile as momentum_profile,load_study
    settings=momentum_profile()
    combo_spec=json.loads((ROOT/'docs/art/hero-tor-combo.json').read_text());combo_spec['palette']=base['palette']
    _,samples,_,_=load_study(ROOT/'docs/art/hero-tor-combo.json',preview,combo_spec,release)
    paths=[]
    for direction,angle in enumerate(degrees):
        a=math.radians(angle);c=math.cos(a);s=math.sin(a);rows=[]
        for sample in samples:
            x=sample['axe_center'][0]-60;y=(sample['axe_center'][1]-90)*2
            dx=round(x*c+y*s);dy=round((-x*s+y*c)/2)
            frame=(round(sample['rotation']*64/360)+round(screen_degrees[direction]*64/360))%64
            if direction in [0,3,5]:dx=-dx;frame=(32-frame)%64
            rows.append([dx,dy,frame,int(dy<0),sample['pose']])
        paths.append(rows)
    lines=['// Generated by scripts/install_tor_art.py.','#ifndef DOF_TOR_DATA_H','#define DOF_TOR_DATA_H','namespace dof::tor_art {',
        'constexpr int motion[8][39][5] = {']
    for rows in paths:lines.append('{'+','.join('{'+','.join(map(str,row))+'}' for row in rows)+'},')
    lines+=['};','}','#endif']
    (ROOT/'include/dof_tor_data.h').write_text('\n'.join(lines)+'\n')
    board=Image.new('RGB',(12*128,8*136),(48,52,48));d=ImageDraw.Draw(board)
    for i,tile in enumerate(body):
        enlarged=tile.resize((128,128),Image.Resampling.NEAREST);x=i%12*128;y=i//12*136
        board.paste(enlarged,(x,y),enlarged);d.text((x+2,y+124),str(i),fill='white')
    board.save(OUT/'body-contact.png')
    findings={r['name']:r['warnings'] for r in reports}
    (OUT/'review.json').write_text(json.dumps(dict(body_frames=96,body_streamed_tiles=64,
        axe_tiles=16,max_trails=3,trail_tiles=48,max_swipe_tiles=64,palette_banks=1,
        flight_ticks=28,swipe_release_tick=9,findings=findings),indent=2)+'\n')
    (SOURCE/'provenance.json').write_text(json.dumps(dict(tool='built-in imagegen',prompts='prompts.json',
        sources={name:hashlib.sha256((SOURCE/name).read_bytes()).hexdigest() for name in ['locomotion.png','down.png','utility.png','rear-attacks.png']}),indent=2)+'\n')
    assert not any('clipped' in w or 'empty frame' in w for r in reports for w in r['warnings']),findings
    print('Installed Tor body/camp, eight-direction swipe and orbit data, physical axe and bounded native trails.')

if __name__=='__main__':main()
