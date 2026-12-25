"""Install the original red-haired sai fighter and streamed ring effects."""
import json
from PIL import Image
from hero_art_pipeline import ROOT, build, index_frame
from gba_bmp import write_bmp4
from build_tiger_ring_preview import erase_tail

OUT = ROOT / 'build/sai-runtime'


def save(name, image, palette, frame_height):
    pixels, _ = index_frame(image, palette, 128)
    write_bmp4(ROOT / 'graphics' / (name+'.bmp'), *image.size, pixels, palette)
    (ROOT/'graphics'/(name+'.json')).write_text(json.dumps({
        'type':'sprite','width':image.width,'height':frame_height,'bpp_mode':'bpp_4'
    },indent=2)+'\n')


def main():
    base = json.loads((ROOT/'docs/art/hero-sai-combo.json').read_text())
    utility = dict(base, name='sai_utility', source='../../art/source/hero_sai/v004-runtime-poses/utility.png',
                   grid=[8,4], clips=[dict(name='utility',cells=list(range(32)),ticks_60hz=[1]*32)])
    rear = dict(base, name='sai_rear', source='../../art/source/hero_sai/v004-runtime-poses/combo-up.png')
    parts = []
    reports = []
    for label, path, override in [('utility','hero-sai-combo.json',utility),
                                  ('combo','hero-sai-combo.json',None),
                                  ('rear','hero-sai-combo.json',rear),
                                  ('spin','hero-sai-spin.json',None)]:
        report = build(ROOT/'docs/art'/path, OUT/label, spec_override=override)
        parts.append(Image.open(OUT/label/(report['name']+'.png')).convert('RGBA'))
        reports.append(report)
    palette = reports[0]['palette']
    assert all(r['palette']==palette for r in reports)
    atlas = Image.new('RGBA',(32,sum(p.height for p in parts)))
    y = 0
    for part in parts:
        atlas.alpha_composite(part,(0,y)); y += part.height
    save('hero_sai',atlas,palette,32)

    fx_path = ROOT/'docs/art/vfx-tiger-ring-swipes.json'
    fx_spec = json.loads(fx_path.read_text()); fx_spec['palette']=base['palette']
    fx = build(fx_path,OUT/'effects',spec_override=fx_spec)
    source = Image.open(OUT/'effects/vfx_tiger_ring_swipes.png').convert('RGBA')
    frames = []
    for side in ['left','right']:
        start = fx['clips'][side]['start']
        tiles = [source.crop((0,(start+i)*64,64,(start+i+1)*64)) for i in range(4)]
        frames.extend(tiles[:3]+[erase_tail(tiles[3],side,(i+1)/6) for i in range(6)])
    for back in [True,False]:
        sheet = Image.new('RGBA',(64,len(frames)*32))
        for i,tile in enumerate(frames):
            top = 0 if back else 32
            sheet.alpha_composite(tile.crop((0,top,64,top+32)),(0,i*32))
        save('sai_ring_back' if back else 'sai_ring_front',sheet,palette,32)
    tile = parts[0].crop((0,31*32,32,32*32))
    tile = tile.crop(tile.getbbox())
    weapon = Image.new('RGBA',(16,32))
    scale = min(14/tile.width,12/tile.height)
    tile = tile.resize((round(tile.width*scale),round(tile.height*scale)),Image.Resampling.BOX)
    for y in [0,16]:
        weapon.alpha_composite(tile,((16-tile.width)//2,y+(16-tile.height)//2))
    save('sai_weapon',weapon,palette,16)
    (OUT/'review.json').write_text(json.dumps({'body_frames':56,'streamed_body_tiles':16,
        'ring_frames':18,'tiles_per_ring_half':32,'palette_shared':True,
        'findings':{r['name']:r['warnings'] for r in reports}},indent=2)+'\n')
    print('Installed sai body, two streamed ring halves and returning sai projectile.')


if __name__ == '__main__':
    main()
