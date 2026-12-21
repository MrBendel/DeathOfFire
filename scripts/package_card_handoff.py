"""Export the card workshop skin and a self-contained Claude implementation kit."""
import json, shutil, struct, zipfile
from pathlib import Path
from PIL import Image, ImageDraw
from gba_bmp import write_bmp4
from build_card_menu_preview import main as build_preview
from build_card_pipeline import build as build_art

ROOT=Path(__file__).resolve().parents[1]
OUT=ROOT/'build/card-handoff'
PALETTE=[(248,0,248),(16,24,40),(24,40,64),(48,56,88),(48,64,96),(80,96,136),(104,128,168),(160,184,216),(240,240,248),(88,64,136),(144,112,216),(200,176,248),(48,120,112),(136,224,200),(200,248,224),(248,224,160)]

def tile(size):
    im=Image.new('P',size,0);im.putpalette([v for c in PALETTE for v in c]+[0]*720);return im

def export(name,frames,size):
    atlas=tile((size[0],size[1]*len(frames)))
    for i,im in enumerate(frames):atlas.paste(im,(0,i*size[1]))
    native=OUT/'native';native.mkdir(parents=True,exist_ok=True)
    write_bmp4(native/(name+'.bmp'),*atlas.size,list(atlas.tobytes()),PALETTE)
    (native/(name+'.json')).write_text(json.dumps({'type':'sprite','width':size[0],'height':size[1],'bpp_mode':'bpp_4'},indent=2)+'\n')
    rgba=atlas.convert('RGBA');alpha=Image.new('L',atlas.size);alpha.putdata([0 if index==0 else 255 for index in atlas.tobytes()]);rgba.putalpha(alpha);rgba.save(native/(name+'.png'))
    return rgba

def skin():
    frames=[]
    for fill,edge,light,shadow in [(3,5,6,1),(4,6,7,1),(13,14,14,12),(10,11,11,9),(2,4,5,1)]:
        im=tile((32,32));d=ImageDraw.Draw(im)
        d.rounded_rectangle((1,2,30,31),radius=4,fill=shadow)
        d.rounded_rectangle((1,0,30,28),radius=4,fill=fill,outline=edge)
        d.line((5,1,26,1),fill=light);d.line((4,2,27,2),fill=edge)
        frames.append(im)
    panels=export('card_ui_panels',frames,(32,32))
    symbols=[]
    im=tile((16,16));d=ImageDraw.Draw(im);d.polygon([(8,1),(14,6),(11,12),(8,15),(4,12),(1,6)],fill=9);d.polygon([(8,0),(14,5),(8,13),(1,5)],fill=10);d.polygon([(8,0),(8,5),(1,5)],fill=11);d.polygon([(8,0),(14,5),(8,5)],fill=8);d.polygon([(1,5),(8,5),(8,13)],fill=11);symbols.append(im)
    im=tile((16,16));d=ImageDraw.Draw(im);d.polygon([(8,0),(10,5),(15,8),(10,10),(8,15),(5,10),(0,8),(5,5)],fill=15);d.line((8,3,8,11),fill=8);symbols.append(im)
    im=tile((16,16));d=ImageDraw.Draw(im);d.polygon([(2,7),(8,7),(8,3),(14,9),(8,14),(8,10),(2,10)],fill=1);d.polygon([(2,6),(8,6),(8,2),(14,8),(8,13),(8,9),(2,9)],fill=13);symbols.append(im)
    im=tile((16,16));d=ImageDraw.Draw(im);d.rounded_rectangle((4,1,11,11),radius=4,outline=7,width=2);d.rounded_rectangle((2,6,13,14),radius=2,fill=5,outline=7);d.rectangle((7,9,8,12),fill=1);symbols.append(im)
    icons=export('card_ui_symbols',symbols,(16,16))
    meters=[]
    for fill in [2,13,10,15]:
        im=tile((32,8));d=ImageDraw.Draw(im);d.rounded_rectangle((0,0,31,7),radius=2,fill=1,outline=6);d.rectangle((2,2,29,5),fill=fill)
        if fill!=2:d.line((2,2,29,2),fill=14 if fill==13 else 11 if fill==10 else 8)
        meters.append(im)
    meter=export('card_ui_meter',meters,(32,8))
    board=Image.new('RGBA',(256,152),(24,32,48,255));d=ImageDraw.Draw(board);d.text((8,5),'WORKSHOP UI / ORIGINAL NATIVE SKIN',fill=(240,240,248))
    for i,label in enumerate(['Panel','Button','Enhance','Accent','Disabled']):board.alpha_composite(panels.crop((0,i*32,32,(i+1)*32)),(10+i*48,25));d.text((6+i*48,61),label,fill=(200,216,240))
    for i,label in enumerate(['Gem','Spark','Arrow','Lock']):board.alpha_composite(icons.crop((0,i*16,16,(i+1)*16)),(15+i*61,85));d.text((8+i*61,105),label,fill=(200,216,240))
    for i in range(4):board.alpha_composite(meter.crop((0,i*8,32,(i+1)*8)),(12+i*60,129))
    board.resize((1024,608),Image.Resampling.NEAREST).save(OUT/'ui-skin.png')
    return {'palette':['#'+''.join(f'{c:02x}'for c in rgb)for rgb in PALETTE],'panels':{'frame_size':[32,32],'order':['panel','button','enhance','accent','disabled'],'slice_insets':[8,8,8,8]},'symbols':{'frame_size':[16,16],'order':['gem','spark','arrow','lock']},'meter':{'frame_size':[32,8],'order':['track','mint','lavender','level_flash']}}

def main():
    build_art(ROOT/'docs/art/cards.json');build_preview();OUT.mkdir(parents=True,exist_ok=True);manifest=skin()
    for name in ['card','card_back','card_face','card_icons','dof_font']:
        for ext in ['bmp','json']:shutil.copy2(ROOT/f'graphics/{name}.{ext}',OUT/f'native/{name}.{ext}')
    shutil.copytree(ROOT/'build/card-menu',OUT/'preview/card-menu',dirs_exist_ok=True,ignore=shutil.ignore_patterns('*.jpg'))
    with Image.open(ROOT/'graphics/card_icons.bmp')as source:
        fusion=Image.new('P',(16,16),0);fusion.putpalette(source.getpalette())
        fusion.paste(source.crop((0,64,16,80)).resize((8,14),Image.Resampling.NEAREST),(0,1))
        fusion.paste(source.crop((0,80,16,96)).resize((8,14),Image.Resampling.NEAREST),(8,1))
        palette=[tuple(source.getpalette()[i:i+3])for i in range(0,48,3)]
        write_bmp4(OUT/'native/card_bladesong.bmp',16,16,list(fusion.tobytes()),palette)
        (OUT/'native/card_bladesong.json').write_text(json.dumps({'type':'sprite','width':16,'height':16,'bpp_mode':'bpp_4'},indent=2)+'\n')
        fusion.save(OUT/'native/card_bladesong.png',transparency=0)
    art=OUT/'art';art.mkdir(exist_ok=True)
    for name in ['gallery.png','reveal.gif','rarity-shine.gif']:
        src=ROOT/'build/card-art'/name
        if src.exists():shutil.copy2(src,art/name)
    masters=ROOT/'build/card-art/masters'
    if masters.exists():shutil.copytree(masters,OUT/'masters',dirs_exist_ok=True)
    for name in ['cards.json','CARD_IMPLEMENTATION_HANDOFF.md','CARD_MENU_PROTOTYPE.md','CARD_PIPELINE.md']:
        shutil.copy2(ROOT/'docs/art'/name,OUT/name)
    shutil.copy2(ROOT/'include/dof_card_art.h',OUT/'dof_card_art.h')
    for name in ['mobile-workshop.jpg']:
        src=ROOT/'build/card-menu'/name
        if src.exists():shutil.copy2(src,OUT/name)
    manifest['rarities']=['Common','Uncommon','Rare','Epic','Ultra-rare'];manifest['card_kinds']=json.loads((ROOT/'docs/art/cards.json').read_text())['cards'];manifest['native_verified']=[]
    for path in sorted((OUT/'native').glob('*.bmp')):
        raw=path.read_bytes();assert struct.unpack_from('<H',raw,28)[0]==4
        with Image.open(path)as im:
            assert im.width%8==0 and im.height%8==0 and max(im.tobytes())<16
            manifest['native_verified'].append({'file':path.name,'size':list(im.size),'raw_tile_bytes':im.width*im.height//2})
    for name in ['card_ui_panels','card_ui_symbols','card_ui_meter']:
        with Image.open(OUT/f'native/{name}.bmp')as bmp,Image.open(OUT/f'native/{name}.png')as png:
            assert bmp.getpalette()[:48]==[v for c in PALETTE for v in c]
            assert list(png.getchannel('A').tobytes())==[0 if v==0 else 255 for v in bmp.tobytes()]
    (OUT/'skin.json').write_text(json.dumps(manifest,indent=2)+'\n')
    (OUT/'README.md').write_text('# Card workshop handoff\n\nStart with CARD_IMPLEMENTATION_HANDOFF.md. Native sprites are in native/.\nOriginal painted masters are in masters/. Preview: python -m http.server 8090 --directory preview then open /card-menu/. UI skin preview: ui-skin.png.\nThe prototype is a reference, not a ROM implementation.\n\nRebuild from the game workspace: python scripts/package_card_handoff.py\n',encoding='utf-8')
    archive=ROOT/'build/card-handoff.zip'
    with zipfile.ZipFile(archive,'w',zipfile.ZIP_DEFLATED)as z:
        for path in sorted(OUT.rglob('*')):
            if path.is_file():z.write(path,Path('card-handoff')/path.relative_to(OUT))
    print(f'Handoff: {archive}; {len(manifest["native_verified"])} verified 4bpp sheets; {archive.stat().st_size:,} bytes')

if __name__=='__main__':main()
