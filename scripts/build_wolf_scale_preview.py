"""Review the latest original wolf at native GBA scale, without installing it."""
from pathlib import Path
from PIL import Image,ImageDraw
from hero_art_pipeline import ROOT,build

OUT=ROOT/'build/wolf-duelist-sky-blue'

def main():
    report=build(ROOT/'docs/art/wolf-duelist-sky-blue.json',OUT)
    strip=Image.open(OUT/'hero_wolf_sky_blue_se.png').convert('RGBA')
    wolf=strip.crop((0,0,32,32))
    raccoon=Image.open(ROOT/'build/raccoon-thief/hero_raccoon_se.png').convert('RGBA').crop((0,0,32,32)) if (ROOT/'build/raccoon-thief/hero_raccoon_se.png').exists() else None
    bg=Image.open(ROOT/'graphics/arena_forest_causeway.bmp').convert('RGBA')
    x=(bg.width-240)//2;y=(bg.height-160)//2;scene=bg.crop((x,y,x+240,y+160))
    if raccoon:scene.alpha_composite(raccoon,(75,74))
    scene.alpha_composite(wolf,(132,74))
    board=Image.new('RGB',(720,370),(35,34,46));d=ImageDraw.Draw(board)
    d.text((14,12),'32 x 32 / 15 opaque colors / forest mockup at 2x',fill=(240,232,208))
    board.paste(scene.resize((480,320),Image.Resampling.NEAREST),(12,36))
    d.text((526,40),'Wolf / 4x pixels',fill=(240,232,208));large=wolf.resize((128,128),Image.Resampling.NEAREST);board.paste(large,(530,65),large)
    d.text((526,216),'Actual 32 x 32',fill=(240,232,208));board.paste(wolf,(576,241),wolf)
    d.text((526,302),'Scale/color study',fill=(170,180,190));d.text((526,320),'Atlas cleanup pending',fill=(170,180,190))
    board.save(OUT/'in-scene.png')
    print('Scale proof saved. Source atlas findings:',len(report['warnings']))

if __name__=='__main__':main()
