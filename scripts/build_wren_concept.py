"""Native32px silhouette study; writes build/ only and installs no ROM art."""
import json
from PIL import Image, ImageDraw
from hero_art_pipeline import ROOT,build

def native_frame(name):
    image=Image.open(ROOT/'graphics'/(name+'.bmp'))
    colors=image.getpalette();frame=image.crop((0,0,32,32))
    result=Image.new('RGBA',(32,32))
    result.putdata([tuple(colors[i*3:i*3+3])+(255,) if i else (0,0,0,0) for i in frame.getdata()])
    return result

def main():
    out=ROOT/'build/hero-wren';manifest=ROOT/'docs/art/hero-wren.json'
    report=build(manifest,out/'native')
    strip=Image.open(out/'native/hero_wren_concept.png').convert('RGBA')
    figures=[('SKY',native_frame('hero_ash')),('SAI',native_frame('hero_sai')),
             ('ROSE',native_frame('hero_rose')),('WREN / READY',strip.crop((0,0,32,32))),
             ('WREN / DRAW',strip.crop((0,32,32,64)))]
    board=Image.new('RGB',(600,160),(66,72,64));draw=ImageDraw.Draw(board)
    draw.text((10,8),'32px NATIVE SPRITES / 3x NEAREST / CONCEPT COMPARISON',fill=(240,224,192))
    for index,(name,frame) in enumerate(figures):
        draw.text((index*120+10,32),name,fill=(240,224,192))
        tile=frame.resize((96,96),Image.Resampling.NEAREST)
        board.paste(tile,(index*120+12,52),tile)
    board.save(out/'warrior-comparison.png')
    expected=[w for w in report['warnings'] if w.startswith('unused cell 2 ') or w.startswith('unused cell 3 ')]
    (out/'review.json').write_text(json.dumps(dict(status='concept_only_not_playable',
        findings=[w for w in report['warnings'] if w not in expected],
        intentional_source_findings=expected),indent=2)+'\n')
    print('Original archer scale study:',out/'warrior-comparison.png')

if __name__=='__main__':main()
