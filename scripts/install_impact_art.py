"""Bake original impact masters into palette-bound, uncompressed GBA sheets.

Private high-resolution sources are optional for builds: graphics/ is the
checked-in production output. Conversion is resampling and palette mapping only.
"""
import hashlib
import json
from pathlib import Path
from PIL import Image, ImageDraw
from gba_bmp import write_bmp4

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / 'art/source/impact/v001'
OUT = ROOT / 'build/impact-art'
ASSETS = [
    ('contact_needle', 'impact_needle', 'hero_ash', 16, [1,3,13,15]),
    ('contact_cross', 'impact_cross', 'hero_sai', 16, [1,2,14,15,6]),
    ('contact_edge', 'impact_edge', 'hero_rose', 16, [1,8,10,6]),
    ('material_chips', 'impact_chips', 'cairn_hurler', 16, [1,3,10,11,12]),
    ('death_chunks', 'impact_chunks', 'cairn_hurler', 32, [1,3,10,11,12]),
]


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    clips, report = [], []
    for source, name, binding, size, roles in ASSETS:
        path = SOURCE / (source + '.png')
        image = Image.open(path).convert('RGBA')
        raw = Image.open(ROOT / 'graphics' / (binding + '.bmp')).getpalette()
        palette = [tuple(raw[i:i+3]) for i in range(0,48,3)]
        sheet = Image.new('RGBA', (size, size*6))
        pixels, counts, frames = [], [], []
        for index in range(6):
            x,y = index%3,index//3
            tile = image.crop((round(x*image.width/3),round(y*image.height/2),
                               round((x+1)*image.width/3),round((y+1)*image.height/2)))
            tile = tile.resize((size,size),Image.Resampling.BOX)
            indexed = []
            for r,g,b,a in tile.getdata():
                indexed.append(0 if a < 128 else min(roles,key=lambda i:
                    2*(r-palette[i][0])**2+4*(g-palette[i][1])**2+(b-palette[i][2])**2))
            counts.append(sum(i!=0 for i in indexed))
            if not counts[-1] and index != 5:
                raise ValueError(f'{name}: empty native frame {index}; review source instead of inventing pixels')
            native = Image.new('RGBA',(size,size))
            native.putdata([palette[i]+(255,) if i else (0,0,0,0) for i in indexed])
            frames.append(native)
            sheet.alpha_composite(native,(0,index*size))
            pixels.extend(indexed)
        write_bmp4(ROOT/'graphics'/(name+'.bmp'),size,size*6,pixels,palette)
        (ROOT/'graphics'/(name+'.json')).write_text(json.dumps({
            'type':'sprite','width':size,'height':size,'bpp_mode':'bpp_4',
            'tiles_compression':'none','palette_compression':'none'
        },indent=2)+'\n')
        sheet.save(OUT/(name+'.png'))
        clips.append(frames)
        report.append(dict(source=source,asset=name,binding=binding,size=size,
                           terminal_frame_transparent=counts[-1]==0,
                           opaque_pixels=counts,sha256=hashlib.sha256(path.read_bytes()).hexdigest()))
    # Readable at native cluster size on a phone, with all five clips side by side.
    sequence=[]
    labels=['DAGGER','SAI','SWORD','STONE HIT','STONE BREAK']
    ticks=[[1,1,2,2,2,2]]*3+[[1,2,2,2,3,3],[1,2,2,3,3,3]]
    for tick in range(48):
        board=Image.new('RGB',(600,144),(42,44,48)); draw=ImageDraw.Draw(board)
        for col,(frames,timing) in enumerate(zip(clips,ticks)):
            draw.text((col*120+8,10),labels[col],fill=(232,224,204))
            t=tick%48; frame=0
            while frame<6 and t>=timing[frame]: t-=timing[frame];frame+=1
            if frame<6:
                tile=frames[frame].resize((frames[frame].width*3,frames[frame].height*3),Image.Resampling.NEAREST)
                board.paste(tile,(col*120+(120-tile.width)//2,36+(96-tile.height)//2),tile)
        sequence.append(board)
    sequence[0].save(OUT/'starter-kit.gif',save_all=True,append_images=sequence[1:],
                     duration=[20,20,10]*16,loop=0,disposal=2)
    (OUT/'review.json').write_text(json.dumps(report,indent=2)+'\n')
    (SOURCE/'provenance.json').write_text(json.dumps(dict(tool='built-in imagegen',
        prompt_file='prompts.json',masters=report,conversion='3x2 grid, BOX, alpha128, fixed center, existing palette roles'),indent=2)+'\n')
    print('Installed five original impact sheets, 30 frames; existing palette bindings.')


if __name__ == '__main__':
    main()
