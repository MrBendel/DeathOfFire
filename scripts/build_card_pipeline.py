#!/usr/bin/env python3
"""Build modular painted card backs, front templates and artwork for the GBA.

Source art stays in art/source; this converter only crops, registers, reduces
and indexes that art. It never generates replacement illustrations or frames.
"""
import argparse
import json
from pathlib import Path
from PIL import Image,ImageDraw
from gba_bmp import write_bmp4,snap555
from hero_art_pipeline import ROOT,index_frame
from build_throw_art import rgba

OUT=ROOT/'build/card-art'


def colors(values):
    result=[snap555(tuple(bytes.fromhex(c.lstrip('#'))))for c in values]
    if len(result)!=16 or len(set(result))!=16:
        raise ValueError('A sheet needs sixteen distinct colors including transparency')
    return result


def source_cells(spec,base):
    path=(base/spec['path']).resolve()
    if not path.is_relative_to(ROOT/'art/source'):
        raise ValueError('Card sources must be original art under art/source')
    with Image.open(path)as original:
        if 'A'not in original.getbands():raise ValueError('Source needs genuine transparency')
        image=original.convert('RGBA')
    if image.getchannel('A').getextrema()[0]==255:raise ValueError('Opaque source background')
    columns,rows=spec['grid']
    xs=spec.get('column_edges',[round(i*image.width/columns)for i in range(columns+1)])
    ys=spec.get('row_edges',[round(i*image.height/rows)for i in range(rows+1)])
    if len(xs)!=columns+1 or xs[0]!=0 or xs[-1]!=image.width or any(a>=b for a,b in zip(xs,xs[1:])):
        raise ValueError('Invalid source column boundaries')
    if len(ys)!=rows+1 or ys[0]!=0 or ys[-1]!=image.height or any(a>=b for a,b in zip(ys,ys[1:])):
        raise ValueError('Invalid source row boundaries')
    cells=[]
    for row in range(rows):
        for col in range(columns):
            cell=image.crop((xs[col],ys[row],xs[col+1],ys[row+1]))
            alpha=cell.getchannel('A');mask=alpha.point(lambda a:255 if a>=128 else 0)
            box=mask.getbbox()
            if not box:raise ValueError(f'Empty source cell {len(cells)}')
            if box[0]==0 or box[1]==0 or box[2]==cell.width or box[3]==cell.height:
                raise ValueError(f'Artwork crosses cell {len(cells)} boundary; check registration')
            # Remove translucent atmospheric pixels from generated cutouts.
            cell.putalpha(alpha.point(lambda a:a if a>=128 else 0))
            cells.append(cell.crop(box))
    return cells


def indexed(image,palette,allowed=None):
    search=palette if allowed is None else [c if i in allowed else palette[1]for i,c in enumerate(palette)]
    pixels,_=index_frame(image,search,128)
    result=Image.new('P',image.size);result.putdata(pixels)
    result.putpalette([v for c in palette for v in c]+[0]*720)
    return result


def fit_art(image,size,safe,palette):
    scale=min(safe[0]/image.width,safe[1]/image.height)
    dims=(max(1,round(image.width*scale)),max(1,round(image.height*scale)))
    tile=Image.new('RGBA',size)
    tile.alpha_composite(image.resize(dims,Image.Resampling.BOX),((size[0]-dims[0])//2,(size[1]-dims[1])//2))
    return indexed(tile,palette)


def card_frame(image,size,box,palette,window=None,tier=None):
    tile=Image.new('RGBA',size)
    # A box may reach past the tile (the Ultra-rare crown): the rest is cut off.
    tile.paste(image.resize((box[2]-box[0],box[3]-box[1]),Image.Resampling.BOX),tuple(box[:2]))
    allowed=None if tier is None else {1,2,3,14,15,4+tier*2,5+tier*2}
    result=indexed(tile,palette,allowed)
    if tier is not None:
        # Preserve painted material shading, but assign neutral rim tones to
        # the rarity ramp so pastel source colors cannot quantize back to grey.
        inner=(8,7,24,23)if size[0]==32 else(4,4,12,11)
        px=result.load()
        for y in range(size[1]):
            for x in range(size[0]):
                if not(inner[0]<=x<inner[2]and inner[1]<=y<inner[3]):
                    if px[x,y]==3:px[x,y]=5+tier*2
                    elif px[x,y]==15:px[x,y]=4+tier*2
    if window:
        # This is the layout's reserved dark backing under the separate artwork.
        result.paste(2,tuple(window))
    return result


def shine_frames(base,window=None):
    """Palette-index animation of existing artwork, with sparse native glints."""
    frames=list(base)
    for tier in range(2,5):
        for phase in range(8):
            tile=base[tier].copy();px=tile.load();original=base[tier].load()
            band=-12+phase*8
            for y in range(32):
                for x in range(32):
                    if not original[x,y]or window and window[0]<=x<window[2]and window[1]<=y<window[3]:continue
                    gap=x+y-band
                    if 0<=gap<2:px[x,y]=14
                    elif 2<=gap<4 and original[x,y]!=1:px[x,y]=4+tier*2
            glints=[]
            if tier==2 and phase==3:glints=[(5,7,0)]
            if tier==3 and phase in (2,6):glints=[(4,7,1)]if phase==2 else[(27,24,1)]
            if tier==4 and phase in (1,4,6):glints={1:[(5,5,1)],4:[(27,24,2)],6:[(26,5,1),(5,25,1)]}[phase]
            for x,y,radius in glints:
                for distance in range(-radius,radius+1):
                    for gx,gy in [(x+distance,y),(x,y+distance)]:
                        if 0<=gx<32 and 0<=gy<32:px[gx,gy]=14 if distance==0 else 4+tier*2
            frames.append(tile)
    return frames


def frame_index(tier,tick,spec):
    phase=(int(tick)%spec['shine']['period_ticks'])//spec['shine']['ticks_per_frame']
    return 5+(tier-2)*8+phase if tier>=2 and phase<8 else tier


def save_sheet(folder,name,tiles,palette):
    width,height=tiles[0].size
    atlas=Image.new('P',(width,height*len(tiles)))
    atlas.putpalette([v for c in palette for v in c]+[0]*720)
    for index,tile in enumerate(tiles):
        if tile.size!=(width,height):raise ValueError('Inconsistent native frame size')
        if not tile.getbbox():raise ValueError('Empty native frame')
        atlas.paste(tile,(0,index*height))
    write_bmp4(folder/f'{name}.bmp',width,atlas.height,list(atlas.tobytes()),palette)
    (folder/f'{name}.json').write_text(json.dumps({'type':'sprite','width':width,'height':height,'bpp_mode':'bpp_4'},indent=2)+'\n')
    rgba(atlas).save(folder/f'{name}.png')
    return atlas


def preview(spec,sheets,out):
    backs,faces,art,ground=[rgba(sheets[name])for name in ['card_back','card_face','card_icons','card']]
    frames=[faces.crop((0,t*32,32,(t+1)*32))for t in range(5)]
    with Image.open(ROOT/'graphics/arena_forest_brook.bmp')as im:bg=im.convert('RGBA').crop((440,176,680,336))
    bg.save(out/'background.png')
    # Every card kind at every tier, plus the reusable backs and empty frames.
    board=Image.new('RGBA',(400,32+40*(len(spec['cards'])+3)),(35,30,40,255));draw=ImageDraw.Draw(board)
    for tier,title in enumerate(spec['tiers']):draw.text((132+tier*56-draw.textlength(title)/2,8),title,fill=(240,232,208,255))
    for row,label in enumerate(['Back','Front template',*spec['cards'],'Ground']):
        y=30+row*40;draw.text((3,y+12),label,fill=(240,232,208,255))
        for tier in range(5):
            tile=Image.new('RGBA',(32,32))
            if row==0:tile=backs.crop((0,tier*32,32,(tier+1)*32))
            elif row==1:tile=frames[tier]
            elif row==len(spec['cards'])+2:tile.alpha_composite(ground.crop((0,tier*16,16,(tier+1)*16)),(8,8))
            else:
                tile=frames[tier].copy();kind=row-2
                tile.alpha_composite(art.crop((0,kind*16,16,(kind+1)*16)),(8,7))
            board.alpha_composite(tile,(116+tier*56,y))
    board.convert('RGB').resize((1200,board.height*3),Image.Resampling.NEAREST).save(out/'gallery.png')
    # A native-resolution reveal review on actual forest art.
    animation=[]
    hold=spec['reveal']['back_hold_ticks'];half=spec['reveal']['turn_half_ticks']
    reveal=hold+half;opened=reveal+half
    for tick in range(100):
        image=bg.copy()
        for tier in range(5):
            age=max(0,tick-tier*3)
            back=age<reveal
            width=32 if age<hold or age>=opened else max(2,round(32*(reveal-age)/half))if back else max(2,round(32*(age-reveal)/half))
            index=frame_index(tier,age if back else age-reveal,spec)
            atlas=backs if back else faces
            tile=atlas.crop((0,index*32,32,(index+1)*32))
            if not back:tile.alpha_composite(art.crop((0,4*16,16,5*16)),(8,7))
            tile=tile.resize((width,32),Image.Resampling.NEAREST)
            image.alpha_composite(tile,(24+tier*40-width//2,65))
        animation.append(image.convert('RGB').resize((720,480),Image.Resampling.NEAREST))
    animation[0].save(out/'reveal.gif',save_all=True,append_images=animation[1:],duration=[20 if i%3!=1 else 10 for i in range(100)],loop=0,disposal=2)
    data=json.dumps({'cards':spec['cards'],'tiers':spec['tiers'],'reveal':spec['reveal'],'shine':spec['shine']})
    (out/'index.html').write_text('''<!doctype html><meta charset="utf-8"><meta name="viewport" content="width=device-width"><title>Card art studio</title><style>body{background:#231e28;color:#f0e8d0;font:16px system-ui;max-width:1100px;margin:24px auto;padding:0 20px}img,canvas{max-width:100%;image-rendering:pixelated}canvas{width:720px}button,select{background:#403848;color:#f0e8d0;border:1px solid #908078;padding:8px;margin:4px}a{color:#a0c8d0}</style><h1>Card art studio</h1><p>Rarity backs, reusable front frames, and interchangeable artwork.</p><select id="kind"></select><select id="tier"></select><button id="side">Show back</button><button id="flip">Flip</button><br><canvas id="canvas" width="240" height="160"></canvas><h2>All kinds and rarities</h2><img src="/cards/gallery.png" alt="Five rarity backs, front templates, ten artworks and ground drops"><h2>Reveal timing</h2><img src="/cards/reveal.gif" alt="Five rarity backs flipping into illustrated fronts"><script>
const data=DATA;let back=false,start=0,animating=false;const ctx=canvas.getContext('2d');ctx.imageSmoothingEnabled=false;
data.cards.forEach((v,i)=>kind.add(new Option(v,i)));data.tiers.forEach((v,i)=>tier.add(new Option(v,i)));
const images={};Promise.all(['card_back','card_face','card_icons','background'].map(name=>new Promise(resolve=>{const im=new Image;im.onload=()=>{images[name]=im;resolve()};im.src='/cards/'+name+'.png'}))).then(()=>requestAnimationFrame(draw));
side.onclick=()=>{back=!back;side.textContent=back?'Show front':'Show back'};flip.onclick=()=>{start=performance.now();animating=true};
function draw(now){ctx.drawImage(images.background,0,0);let showBack=back,scale=1;if(animating){const age=(now-start)*60/1000,hold=data.reveal.back_hold_ticks,half=data.reveal.turn_half_ticks,reveal=hold+half,opened=reveal+half;if(age>=opened){animating=false;back=false;side.textContent='Show back'}else{showBack=age<reveal;scale=age<hold?1:Math.max(.08,Math.abs(age-reveal)/half)}}const frame=document.createElement('canvas');frame.width=frame.height=32;const f=frame.getContext('2d');f.imageSmoothingEnabled=false;const rarity=+tier.value,tick=Math.floor(now*60/1000),phase=Math.floor((tick%data.shine.period_ticks)/data.shine.ticks_per_frame),index=rarity>=2&&phase<8?5+(rarity-2)*8+phase:rarity;f.drawImage(showBack?images.card_back:images.card_face,0,index*32,32,32,0,0,32,32);if(!showBack)f.drawImage(images.card_icons,0,+kind.value*16,16,16,8,7,16,16);let w=Math.max(2,Math.round(32*scale));ctx.drawImage(frame,0,0,32,32,120-Math.floor(w/2),56,w,32);requestAnimationFrame(draw)}
</script>'''.replace('DATA',data),encoding='utf-8')


def build(spec_path,out=OUT,install=False):
    spec=json.loads(spec_path.read_text());out.mkdir(parents=True,exist_ok=True)
    fp,ap=colors(spec['frame_palette']),colors(spec['art_palette'])
    frame_sources=source_cells(spec['sources']['frames'],spec_path.parent)
    artwork=source_cells(spec['sources']['artwork'],spec_path.parent)
    if len(frame_sources)!=10 or len(artwork)!=len(spec['cards']):raise ValueError('Source/card counts do not match')
    # The Ultra-rare frame has a crown and a tip: its own box lets them stick
    # out, so the card's body is as tall as every other rarity's.
    box=lambda name,t:spec['crowned_boxes'][name]if t==4 else spec[name]
    backs=[card_frame(im,spec['frame_size'],box('card_box',t),fp,tier=t)for t,im in enumerate(frame_sources[:5])]
    faces=[card_frame(im,spec['frame_size'],box('card_box',t),fp,spec['art_window'],t)for t,im in enumerate(frame_sources[5:])]
    icons=[fit_art(im,spec['icon_size'],spec['icon_safe_size'],ap)for im in artwork]
    ground=[card_frame(im,spec['ground_size'],box('ground_box',t),fp,tier=t)for t,im in enumerate(frame_sources[:5])]
    backs=shine_frames(backs);faces=shine_frames(faces,spec['art_window'])
    sheets={name:save_sheet(out,name,tiles,palette)for name,tiles,palette in [('card_back',backs,fp),('card_face',faces,fp),('card_icons',icons,ap),('card',ground,fp)]}
    masters=out/'masters';masters.mkdir(exist_ok=True)
    for name,image in zip(spec['cards'],artwork):image.save(masters/(name.lower().replace(' ','_')+'.png'))
    for tier,name in enumerate(spec['tiers']):
        for side,index in [('back',tier),('front',tier+5)]:frame_sources[index].save(masters/(side+'_'+name.lower()+'.png'))
    preview(spec,sheets,out)
    report={'status':'installed'if install else 'candidate','tiers':spec['tiers'],'cards':spec['cards'],'frame_palette':fp,'art_palette':ap,'art_window':spec['art_window'],'raw_tile_bytes':sum(im.width*im.height//2 for im in sheets.values()),'sheets':{name:{'size':list(im.size),'frame_height':16 if name in ['card','card_icons']else 32}for name,im in sheets.items()}}
    (out/'manifest.json').write_text(json.dumps(report,indent=2)+'\n')
    if install:
        (ROOT/'docs/art/card-art.png').write_bytes((out/'gallery.png').read_bytes())
        for name,atlas in sheets.items():
            palette=ap if name=='card_icons'else fp
            write_bmp4(ROOT/f'graphics/{name}.bmp',atlas.width,atlas.height,list(atlas.tobytes()),palette)
            (ROOT/f'graphics/{name}.json').write_text((out/f'{name}.json').read_text())
        hold=spec['reveal']['back_hold_ticks'];half=spec['reveal']['turn_half_ticks']
        (ROOT/'include/dof_card_art.h').write_text(
            '// Generated by scripts/build_card_pipeline.py.\n#ifndef DOF_CARD_ART_H\n#define DOF_CARD_ART_H\n'
            'namespace dof::card_art {\n'
            f'constexpr int back_hold_ticks = {hold};\nconstexpr int turn_half_ticks = {half};\n'
            f'constexpr int reveal_tick = {hold+half};\nconstexpr int opened_tick = {hold+2*half};\n'
            f'constexpr int show_ticks = {spec["reveal"]["show_ticks"]};\n'
            f'constexpr int shine_period = {spec["shine"]["period_ticks"]};\n'
            f'constexpr int shine_step = {spec["shine"]["ticks_per_frame"]};\n'
            'constexpr int frame(int tier, int tick) {\n'
            '    int phase = (tick % shine_period) / shine_step;\n'
            '    return tier >= 2 && phase < 8 ? 5 + (tier - 2) * 8 + phase : tier;\n'
            '}\n}\n#endif\n')
    print(f"Card art: five backs, five front templates, {len(icons)} artworks; {report['raw_tile_bytes']} raw tile bytes; {report['status']}.")
    return report


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--install',action='store_true',help='Install validated exports into graphics/')
    args=parser.parse_args()
    build(ROOT/'docs/art/cards.json',install=args.install)


if __name__=='__main__':main()
