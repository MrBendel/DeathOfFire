"""Code-native floor telegraph, sharing the Mauler/Wisp/Glob palette bank."""
import json
from PIL import Image,ImageDraw
from hero_art_pipeline import ROOT,palette_colors
from install_combat_art import save_sprite


def install_marker():
    spec=json.loads((ROOT/'docs/art/mauler.json').read_text())
    palette=palette_colors(spec)
    strip=Image.new('P',(64,32*3))
    for frame in range(3):
        tile=Image.new('P',(64,32));draw=ImageDraw.Draw(tile)
        draw.ellipse((7,3,57,29),outline=15 if frame else 9,width=2 if frame else 1)
        draw.line((27,16,37,16),fill=15)
        draw.line((32,13,32,19),fill=15)
        if frame==2:
            draw.ellipse((12,6,52,26),outline=9,width=2)
            for x,y in [(8,16),(56,16),(32,4),(32,28)]:
                draw.line((x-2,y,x+2,y),fill=12)
        strip.paste(tile,(0,frame*32))
    save_sprite('mauler_mark',strip,palette,32)
