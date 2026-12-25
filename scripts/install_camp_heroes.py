"""Four-frame weapon-free activities, one shared palette per playable hero."""
import json
from PIL import Image
from hero_art_pipeline import ROOT,build
from install_sai_art import save


def main():
    base=json.loads((ROOT/'docs/art/hero-sai-combo.json').read_text())
    with Image.open(ROOT/'graphics/hero_ash.bmp') as image:
        sky=['#%02x%02x%02x'%tuple(image.getpalette()[i*3:i*3+3]) for i in range(16)]
    palettes=[sky,base['palette'],json.loads((ROOT/'docs/art/hero-rose.json').read_text())['palette']]
    for row,name in enumerate(['sky','sai','rose']):
        spec=dict(base,name='camp_'+name,source='../../art/source/camp_heroes/v002-activities/activities.png',
                  grid=[4,3],source_anchor=[.5,.9],palette=palettes[row],
                  clips=[dict(name='idle',cells=list(range(row*4,row*4+4)),ticks_60hz=[24]*4)])
        out=ROOT/'build/camp-heroes'/name
        report=build(ROOT/'docs/art/hero-sai-combo.json',out,spec_override=spec)
        save('camp_hero_'+name,Image.open(out/('camp_'+name+'.png')).convert('RGBA'),report['palette'],32)
    print('Installed camp hand-warming, whittling and reading activities.')


if __name__=='__main__': main()
