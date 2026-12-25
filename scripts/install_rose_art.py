"""Install original swordswoman, directional kit, grounded spin and steel knife."""
import json
from PIL import Image
from hero_art_pipeline import ROOT, build
from install_sai_art import save
from build_isometric_preview import project_sprite
from build_rose_attack_preview import pose_at
from rose_chain_knife import assets

OUT = ROOT/'build/rose-runtime'


def main():
    data = {}
    for key, name in [('base','hero-rose.json'),('attacks','hero-rose-attacks.json'),('specials','hero-rose-specials.json')]:
        r = build(ROOT/'docs/art'/name,OUT/key)
        data[key] = (r,Image.open(OUT/key/(r['name']+'.png')).convert('RGBA'))
    spec = json.loads((ROOT/'docs/art/hero-rose.json').read_text())
    kit = dict(spec,name='rose_directions',source='../../art/source/hero_rose/v006-runtime-poses/directions.png',
               source_anchor=[.5,.90625],clips=[dict(name='all',cells=list(range(32)),ticks_60hz=[1]*32)])
    r = build(ROOT/'docs/art/hero-rose.json',OUT/'directions',spec_override=kit)
    direction = Image.open(OUT/'directions/rose_directions.png').convert('RGBA')
    def raw(image, index): return image.crop((0,index*32,32,(index+1)*32))
    def clip(key,name):
        report,image = data[key]; c=report['clips'][name]
        return [raw(image,c['start']+i) for i in range(c['count'])]
    def eight(frames): return (frames+[frames[-1]]*8)[:8]
    idle=clip('base','idle_se'); run=clip('base','run_se'); death=clip('base','death_se')
    throw=clip('specials','attack_knife')
    frames=idle+run+[raw(direction,i) for i in range(6)]+[raw(direction,i) for i in [6,7]]
    frames += [raw(direction,i) for i in range(8,16)]
    frames += [death[i] for i in [0,2,4,5]]+[throw[i] for i in [2,4,6]]+[idle[0]]
    frames += eight(clip('attacks','attack_forehand'))+[raw(direction,i) for i in range(16,24)]
    frames += clip('specials','attack_spin')+eight(clip('attacks','attack_backhand'))
    frames += [raw(direction,i) for i in range(24,32)]+eight(clip('attacks','attack_cleave'))
    frames += [raw(direction,i) for i in range(16,24)]
    assert len(frames)==88
    palette=data['base'][0]['palette']
    atlas=Image.new('RGBA',(32,88*32))
    for i,tile in enumerate(frames): atlas.alpha_composite(tile,(0,i*32))
    save('hero_rose',atlas,palette,32)
    fx=build(ROOT/'docs/art/swipe.json',OUT/'swipe',strict=True)
    source=Image.open(OUT/'swipe/slash_swipe_candidate.png').convert('RGBA')
    layers=[]
    for tick in range(19):
        layer=Image.new('RGBA',(64,64))
        if tick>=4:
            phase=tick-4
            pose=pose_at(phase,fx['clips']['swipe_e']['ticks_60hz'])
            tile=source.crop((0,pose*64,64,(pose+1)*64))
            heading=45+360*min(1,phase/9)
            for angle in [heading,heading+180]:
                projected,offset=project_sprite(tile,(12,32),angle,.6)
                layer.alpha_composite(projected,(32+offset[0],32+offset[1]))
        layers.append(layer)
    for back in [True,False]:
        atlas=Image.new('RGBA',(64,19*32))
        for i,layer in enumerate(layers):
            y=0 if back else 32
            atlas.alpha_composite(layer.crop((0,y,64,y+32)),(0,i*32))
        save('rose_ring_back' if back else 'rose_ring_front',atlas,fx['palette'],32)
    assets(palette,OUT)
    knife=Image.open(OUT/'rose_chain_knife.png').convert('RGBA')
    atlas=Image.new('RGBA',(16,32)); atlas.alpha_composite(knife,(0,0)); atlas.alpha_composite(knife,(0,16))
    save('rose_weapon',atlas,palette,16)
    print('Installed swordswoman body, directional art, grounded blue spin and knife.')


if __name__=='__main__': main()
