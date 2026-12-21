#!/usr/bin/env python3
"""Build a standalone camp-card UI prototype from the committed game art."""
import json,re,shutil
from PIL import Image
from hero_art_pipeline import ROOT
from build_throw_art import rgba


def main():
    out=ROOT/'build/card-menu';out.mkdir(parents=True,exist_ok=True)
    for name in ['card_face','card_back','card_icons']:
        with Image.open(ROOT/f'graphics/{name}.bmp')as im:rgba(im).save(out/f'{name}.png')
    with Image.open(ROOT/'graphics/dof_font.bmp')as im:
        rgba(im).save(out/'font.png')
        mask=Image.new('RGBA',im.size)
        mask.putdata([(255,255,255,255)if index>=3 else(0,0,0,0)for index in im.tobytes()])
        mask.save(out/'font_mask.png')
    with Image.open(ROOT/'graphics/arena_camp.bmp')as im:im.convert('RGBA').crop((8,48,248,208)).save(out/'background.png')
    source=(ROOT/'include/dof_font.h').read_text()
    widths=[int(width)for width in re.findall(r'^\s*(\d+),\s*//',source,re.M)]
    if len(widths)!=95:raise ValueError('Unexpected game font metrics')
    (out/'data.json').write_text(json.dumps({'widths':widths})+'\n')
    for name in ['index.html','app.mjs','model.mjs']:shutil.copy2(ROOT/'web/card-menu'/name,out/name)
    print('Card menu prototype: collection, card feeding, milestone attributes, experimental fusion; /card-menu')


if __name__=='__main__':main()
