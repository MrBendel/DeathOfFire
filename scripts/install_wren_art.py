"""Install original Wren body, camp idle, baked arrows and bounded green snaps."""
import json,hashlib,subprocess,sys
from PIL import Image,ImageDraw
from hero_art_pipeline import ROOT,build,palette_colors
from install_sai_art import save
from wren_green_flashes import load_study,MANIFEST as FX_MANIFEST

OUT=ROOT/'build/wren-runtime'
MANIFEST=ROOT/'docs/art/hero-wren.json'

def main():
    OUT.mkdir(parents=True,exist_ok=True)
    base=json.loads(MANIFEST.read_text());reports=[]
    def convert(name,source,grid,cells,**extra):
        image=Image.open(ROOT/source)
        spec=dict(base,name=name,source='../../'+source,grid=grid,
                  source_anchor=[.5,.93],target_anchor=[16,29],frame_size=[32,32],
                  scale=32/(image.height/grid[1]),
                  clips=[dict(name='all',cells=cells,ticks_60hz=[1]*len(cells),loop=False)])
        spec.update(extra)
        report=build(MANIFEST,OUT/name,spec_override=spec);reports.append(report)
        atlas=Image.open(OUT/name/(name+'.png')).convert('RGBA')
        return [atlas.crop((0,i*32,32,(i+1)*32)) for i in range(len(cells))]
    source='art/source/hero_wren/v008-runtime/'
    locomotion=convert('wren_locomotion',source+'locomotion.png',[4,6],list(range(24)),alpha_threshold=200)
    # Semitransparent source gutters disappear during native reduction. Ensure
    # that no gutter or cross-cell pixel survives at the actual sprite border.
    for tile in locomotion:
        assert all(tile.getpixel((x,y))[3]==0 for x in range(32) for y in range(32)
                   if x in (0,31) or y in (0,31)), 'Native locomotion gutter bleed'
    utility=convert('wren_utility',source+'utility.png',[4,3],list(range(12)),
                    scale=30/(Image.open(ROOT/source/'utility.png').height/3))
    single=convert('wren_single','art/source/hero_wren/v002-shots/single.png',[3,2],list(range(6)),source_anchor=[.54,.93])
    jump=convert('wren_jump','art/source/hero_wren/v007-jump-fan/fan.png',[3,2],list(range(6)),
                 clips=[dict(name='all',cells=list(range(6)),ticks_60hz=[1]*6,
                    source_anchors=[[.5,y] for y in [.93,.916,.881,.901,.93,.93]])])
    rear=convert('wren_rear',source+'rear-shots.png',[3,4],list(range(12)))
    frames=locomotion[:2]+locomotion[4:10]+locomotion[10:16]+locomotion[2:4]+locomotion[16:22]
    frames+=utility[4:6]+utility[:4]+locomotion[22:24]+single+rear[:6]+jump+rear[6:]
    assert len(frames)==54
    palette=palette_colors(base)
    atlas=Image.new('RGBA',(32,len(frames)*32))
    for i,tile in enumerate(frames):atlas.alpha_composite(tile,(0,i*32))
    save('hero_wren',atlas,palette,32)
    camp=Image.new('RGBA',(32,6*32))
    for i,tile in enumerate(utility[6:]):camp.alpha_composite(tile,(0,i*32))
    save('camp_hero_wren',camp,palette,32)
    # The preview builder already performs the approved physical-arrow reduction.
    subprocess.run([sys.executable,str(ROOT/'scripts/build_wren_attack_preview.py'),'--jump-fan'],check=True)
    arrow=Image.open(ROOT/'build/hero-wren-shots/wren_arrow.png').convert('RGBA').crop((0,32,16,48))
    atlas=Image.new('RGBA',(16,64*16))
    for i in range(64):atlas.alpha_composite(arrow.rotate(i*360/64,resample=Image.Resampling.NEAREST),(0,i*16))
    save('wren_arrow',atlas,palette,16)
    study=load_study(FX_MANIFEST.with_name('vfx-wren-green-snap.json'))
    # Bake whole symmetric pairs at each D-pad angle; split into two legal
    # 64x32 sprites. No affine matrices or rotating projectile sprites needed.
    directions=[153,90,27,180,0,207,270,333]
    effects=[]
    for variant in study['variants'].values():
        for angle in directions:
            for tile in variant['frames']:
                pair=Image.new('RGBA',(64,64));top=32-variant['gap']-variant['tip_anchor'][1]
                x=(64-tile.width)//2;bottom=64-(top+tile.height-1)
                pair.alpha_composite(tile,(x,top))
                pair.alpha_composite(tile.transpose(Image.Transpose.FLIP_TOP_BOTTOM),(x,bottom))
                effects.append(pair.rotate(angle,resample=Image.Resampling.NEAREST))
    for half in range(2):
        atlas=Image.new('RGBA',(64,len(effects)*32))
        for i,frame in enumerate(effects):atlas.alpha_composite(frame.crop((0,half*32,64,(half+1)*32)),(0,i*32))
        save('wren_snap_'+str(half),atlas,study['palette'],32)
    board=Image.new('RGB',(9*96,6*104),(48,52,48));draw=ImageDraw.Draw(board)
    for i,tile in enumerate(frames):
        x=i%9*96;y=i//9*104;board.paste(tile.resize((96,96),Image.Resampling.NEAREST),(x,y),tile.resize((96,96),Image.Resampling.NEAREST));draw.text((x,y+94),str(i),fill='white')
    board.save(OUT/'body-contact.png')
    findings={r['name']:r['warnings'] for r in reports}
    (OUT/'review.json').write_text(json.dumps(dict(body_frames=54,body_live_tiles=16,
        max_arrows=12,arrow_tiles_per_frame=4,snap_live_tiles=64,snap_optional=True,
        palette_banks=2,findings=findings),indent=2)+'\n')
    p=ROOT/source
    (p/'provenance.json').write_text(json.dumps(dict(tool='built-in imagegen',prompts='prompts.json',
        sources={name:hashlib.sha256((p/name).read_bytes()).hexdigest() for name in ['locomotion.png','utility.png','rear-shots.png']}),indent=2)+'\n')
    assert not any('clipped' in w or 'empty frame' in w for r in reports for w in r['warnings']),findings
    print('Installed Wren:54 body frames,6 camp frames,64 baked arrow angles,8 directional green snaps.')

if __name__=='__main__':main()
