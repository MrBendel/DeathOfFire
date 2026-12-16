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
    # Separate code-native projectile, matching the stone ramp in the body art.
    rock=Image.new('P',(16,16));draw=ImageDraw.Draw(rock)
    draw.polygon([(3,3),(9,1),(13,4),(14,10),(10,14),(4,13),(1,8)],fill=3,outline=1)
    draw.polygon([(3,4),(8,2),(11,4),(8,7),(3,8)],fill=10)
    draw.line([(3,4),(7,3),(9,4)],fill=11,width=1)
    draw.polygon([(9,8),(13,5),(13,10),(10,13),(6,12)],fill=2)
    draw.line([(4,9),(7,7),(10,8)],fill=1)
    sheet=Image.new('P',(16,64))
    for frame in range(4):sheet.paste(rock.rotate(frame*90),(0,frame*16))
    save_sprite('cairn_stone',sheet,palette,16)
