#!/usr/bin/env python3
"""Native-resolution arcade combat feedback sketch using existing game assets."""
import math,json
from functools import lru_cache
from PIL import Image,ImageDraw,ImageFont,ImageFilter,ImageOps
from hero_art_pipeline import ROOT
from build_throw_art import rgba
import build_combo_preview as combo

OUT=ROOT/'build/feedback-art'
LOOP=280
IVORY=(240,232,208);GOLD=(248,200,88);CYAN=(96,208,216);INK=(24,20,32)
# Exact sampled colors from the visible Brook Trail crop: pale stone through
# stone shade, with the deepest foliage shade defining the silhouette.
STREAK_BANDS=[(226,218,188),(196,188,156),(174,173,145),(162,154,126)]
STREAK_EDGE=(27,40,32)
STREAK_SHADOW=(85,68,45)
FONT={
'0':[14,17,19,21,25,17,14],'1':[4,12,4,4,4,4,14],'2':[14,17,1,2,4,8,31],
'3':[30,1,1,14,1,1,30],'4':[2,6,10,18,31,2,2],'5':[31,16,16,30,1,1,30],
'6':[14,16,16,30,17,17,14],'7':[31,1,2,4,8,8,8],'8':[14,17,17,14,17,17,14],
'9':[14,17,17,15,1,1,14],'A':[14,17,17,31,17,17,17],'B':[30,17,17,30,17,17,30],
'C':[14,17,16,16,16,17,14],'D':[30,17,17,17,17,17,30],'E':[31,16,16,30,16,16,31],
'F':[31,16,16,30,16,16,16],'G':[14,17,16,23,17,17,15],'H':[17,17,17,31,17,17,17],
'I':[14,4,4,4,4,4,14],'J':[7,2,2,2,18,18,12],'K':[17,18,20,24,20,18,17],
'L':[16,16,16,16,16,16,31],'M':[17,27,21,21,17,17,17],'N':[17,25,21,19,17,17,17],
'O':[14,17,17,17,17,17,14],'P':[30,17,17,30,16,16,16],'Q':[14,17,17,17,21,18,13],
'R':[30,17,17,30,20,18,17],'S':[15,16,16,14,1,1,30],'T':[31,4,4,4,4,4,4],
'U':[17,17,17,17,17,17,14],'V':[17,17,17,17,17,10,4],'W':[17,17,17,21,21,21,10],
'X':[17,17,10,4,10,17,17],'Y':[17,17,10,4,4,4,4],'Z':[31,1,2,4,8,16,31],
'!':[4,4,4,4,4,0,4],'+':[0,4,4,31,4,4,0],'×':[0,17,10,4,10,17,0],
' ':[0]*7,'-':[0,0,0,31,0,0,0]}

@lru_cache(maxsize=256)
def label(value,color=IVORY,scale=1,stroke=1):
    value=value.upper();w=(len(value)*6-1)*scale
    mask=Image.new('L',(w,7*scale));draw=ImageDraw.Draw(mask)
    for i,char in enumerate(value):
        for y,bits in enumerate(FONT.get(char,FONT[' '])):
            for x in range(5):
                if bits&(1<<(4-x)):draw.rectangle((i*6*scale+x*scale,y*scale,i*6*scale+(x+1)*scale-1,(y+1)*scale-1),fill=255)
    tile=Image.new('RGBA',(w+stroke*2,7*scale+stroke*2))
    if stroke:
        outline=Image.new('RGBA',tile.size)
        for dx,dy in [(-1,0),(1,0),(0,-1),(0,1),(-1,-1),(1,-1),(-1,1),(1,1)]:
            outline.paste(INK+(255,),(stroke+dx,stroke+dy),mask)
        tile.alpha_composite(outline)
    tile.paste(color+(255,),(stroke,stroke),mask)
    return tile

def text(board,value,x,y,color=IVORY,scale=1,align='left'):
    tile=label(value,color,scale)
    x=round(x-tile.width/2)if align=='center' else round(x-tile.width)if align=='right' else round(x)
    board.alpha_composite(tile,(x,round(y)))
    return (x,round(y),x+tile.width,round(y)+tile.height)

@lru_cache(maxsize=24)
def asset(name):
    with Image.open(ROOT/f'graphics/{name}.bmp')as im:return rgba(im)

@lru_cache(maxsize=1)
def background():
    with Image.open(ROOT/'graphics/arena_forest_brook.bmp')as im:return im.convert('RGBA').crop((440,176,680,336))

ENEMIES=[
 {'name':'bramble','asset':'bramblebeak','ground':(110,96),'kill':19,'death':12,'ticks':[4,4,5,6,7,10],'move':6,'flash':30},
 {'name':'hound','asset':'kiln_hound','ground':(124,112),'kill':64,'death':12,'ticks':[3,4,5,5,6,10],'move':6,'flash':18},
 {'name':'wisp','asset':'censer_wisp','ground':(124,70),'kill':60,'death':12,'ticks':[4,5,5,6,6,10],'move':6,'flash':18},
 {'name':'glob','asset':'ember_glob','ground':(169,96),'kill':67,'death':12,'ticks':[3,4,4,5,6,10],'move':6,'flash':18},
 {'name':'bird','asset':'bramblebeak','ground':(151,127),'kill':70,'death':12,'ticks':[4,4,5,6,7,10],'move':6,'flash':30},
]
HITS=[{'tick':19,'enemy':0,'value':'2','crit':False},
      {'tick':38,'enemy':1,'value':'1','crit':False},
      {'tick':60,'enemy':2,'value':'4!','crit':True},
      {'tick':64,'enemy':1,'value':'2','crit':False},
      {'tick':67,'enemy':3,'value':'2','crit':False},
      {'tick':70,'enemy':4,'value':'2','crit':False}]

def enemy_sprite(enemy,tick):
    age=tick-enemy['kill']
    if age>=sum(enemy['ticks'])+2:return None
    sheet=asset(enemy['asset'])
    if age>=0:frame=enemy['flash']if age<2 else enemy['death']+combo.pose_at(age-2,enemy['ticks'])
    elif enemy['name']=='hound'and 38<=tick<40:frame=enemy['flash']
    else:frame=(tick//7)%enemy['move']
    return combo.crop(sheet,frame,32)

def draw_enemy(board,enemy,tick):
    sprite=enemy_sprite(enemy,tick)
    if sprite is None:return
    x,y=enemy['ground'];draw=ImageDraw.Draw(board)
    if tick<enemy['kill']:draw.ellipse((x-8,y-2,x+8,y+2),fill=(33,42,31,255))
    board.alpha_composite(sprite,(x-16,y-29))

def world(tick):
    board=background().copy();age=tick-combo.SPIN_START;lift=combo.jump_height(age);travel=combo.ground_travel(age)
    gx,gy=combo.START_GROUND[0]+travel[0],combo.START_GROUND[1]+travel[1]
    radius=round(9-3*lift/combo.HOP_HEIGHT);draw=ImageDraw.Draw(board)
    draw.ellipse((gx-radius,gy-2,gx+radius,gy+2),fill=(31,41,30,255))
    for enemy in ENEMIES:
        if enemy['ground'][1]<=gy:draw_enemy(board,enemy,tick)
    effects=asset_fx();layer=Image.new('RGBA',board.size)
    if combo.LEAD<=tick<combo.SPIN_START:
        attack=(tick-combo.LEAD)%20;frame=8+combo.pose_at(combo.body_tick(attack),[3,2,1,1,2,3,3,3])
        body=combo.crop(asset('hero_ash'),frame,32);anchor=(16,29)
        if attack>=5:
            index=combo.pose_at(attack-5,[1,1,3,2,2,2,2,2]);image,offset=combo.project_sprite(combo.crop(effects,index,64),(12,32),45,.8)
            layer.alpha_composite(image,(round(gx+4.74+offset[0]),round(gy-9.63+offset[1])))
    elif 0<=age<32:
        body=combo.crop(spin_body(),combo.pose_at(age,combo.SPIN_TICKS),combo.BODY_SIZE);anchor=combo.BODY_ANCHOR
        layer.alpha_composite(combo.spin_effect(age,effects),(gx-64,gy-46-lift));layer.alpha_composite(combo.chain_layer(age,(gx,gy)))
    else:body=combo.crop(asset('hero_ash'),8,32);anchor=(16,29)
    plane=gy-14-lift;back=layer.copy();back.paste((0,0,0,0),(0,plane,240,160));front=layer.copy();front.paste((0,0,0,0),(0,0,240,plane))
    board.alpha_composite(back);board.alpha_composite(body,(gx-anchor[0],gy-anchor[1]-lift))
    for enemy in ENEMIES:
        if enemy['ground'][1]>gy:draw_enemy(board,enemy,tick)
    board.alpha_composite(front)
    return board

@lru_cache(maxsize=1)
def spin_body():
    with Image.open(ROOT/'build/combo-art/hero_spin_candidate.bmp')as im:return rgba(im)
@lru_cache(maxsize=1)
def asset_fx():
    with Image.open(ROOT/'build/attack-art/slash_swipe_candidate.bmp')as im:return rgba(im)

@lru_cache(maxsize=32)
def streak_label(value):
    # Render shaped italic serif glyphs, then resolve to a small sprite palette.
    # The supersampled source preserves curved bowls and tapered strokes.
    font=ImageFont.truetype('C:/Windows/Fonts/timesbi.ttf',84)
    bounds=font.getbbox(value)
    mask=Image.new('L',(bounds[2]-bounds[0]+16,bounds[3]-bounds[1]+8))
    ImageDraw.Draw(mask).text((8-bounds[0],4-bounds[1]),value,font=font,fill=255)
    mask=mask.resize((round(mask.width/4),round(mask.height/4)),Image.Resampling.LANCZOS)
    mask=mask.point(lambda p:255 if p>=100 else 0)
    box=mask.getbbox();mask=mask.crop(box)
    mask=ImageOps.expand(mask,border=2)
    outline=mask.filter(ImageFilter.MaxFilter(3))
    tile=Image.new('RGBA',mask.size)
    tile.paste(STREAK_SHADOW+(255,),(0,1),outline)
    tile.paste(STREAK_EDGE+(255,),(0,0),outline)
    bands=STREAK_BANDS
    fill=Image.new('RGBA',mask.size)
    draw=ImageDraw.Draw(fill)
    for y in range(mask.height):
        draw.line((0,y,mask.width,y),fill=bands[min(3,y*4//mask.height)]+(255,))
    tile.paste(fill,(0,0),mask)
    return tile


def hud(board,tick):
    heart=asset('heart')
    for i in range(4):board.alpha_composite(combo.crop(heart,0 if i<3 else 1,8),(7+i*10,7))
    board.alpha_composite(combo.crop(asset('ember'),0,8),(210,7));text(board,'87',233,7,GOLD,1,'right')
    kills=sorted(enemy['kill']for enemy in ENEMIES if tick>=enemy['kill'])
    if not kills:return
    age=tick-kills[-1]
    if age>=38:return
    count=9+len(kills)
    # A single anchored pop refreshes on kills, leaving the actors readable.
    travel=combo.ground_travel(tick-combo.SPIN_START)
    x=combo.START_GROUND[0]+travel[0]+29
    y=combo.START_GROUND[1]+travel[1]-45
    bounce=round(4*math.sin(min(age,10)/10*math.pi))
    tile=streak_label(f'{count}X!')
    board.alpha_composite(tile,(round(x-tile.width/2),y-bounce))


def render(tick):
    board=world(tick)
    hud(board,tick)
    return board.convert('RGB')


def main():
    OUT.mkdir(parents=True,exist_ok=True)
    reserved=[IVORY,GOLD,CYAN,INK,STREAK_EDGE,STREAK_SHADOW,*STREAK_BANDS,(65,58,67),(110,92,64),(208,164,72)]
    for name in ['hero_ash','bramblebeak','kiln_hound','censer_wisp','ember_glob','vfx_chain','thief_knife','heart','ember']:
        with Image.open(ROOT/f'graphics/{name}.bmp')as im:
            pal=im.getpalette();reserved.extend(tuple(pal[i*3:i*3+3])for i in range(16))
    with Image.open(ROOT/'build/attack-art/slash_swipe_candidate.bmp')as im:
        pal=im.getpalette();reserved.extend(tuple(pal[i*3:i*3+3])for i in range(16))
    reserved=list(dict.fromkeys(reserved))
    bg=background().convert('RGB').quantize(colors=max(16,256-len(reserved)),method=Image.Quantize.MEDIANCUT)
    colors=reserved+[tuple(bg.getpalette()[i*3:i*3+3])for i in range(256-len(reserved))]
    palette=Image.new('P',(1,1));palette.putpalette([v for c in colors for v in c]+[0]*(768-len(colors)*3))
    duration=[20 if tick%3!=1 else 10 for tick in range(LOOP)]
    frames=[render(t).resize((720,480),Image.Resampling.NEAREST).quantize(palette=palette,dither=Image.Dither.NONE)for t in range(LOOP)]
    for name,multiplier in [('feedback',1),('feedback-slow',2)]:
        frames[0].save(OUT/f'{name}.gif',save_all=True,append_images=frames[1:],duration=[d*multiplier for d in duration],loop=0,optimize=False,disposal=2)
    # Preserve the existing preview URL as an alias of the simplified version.
    (OUT/'feedback-kills.gif').write_bytes((OUT/'feedback.gif').read_bytes())
    overview=Image.new('RGB',(720,180),(24,20,32));draw=ImageDraw.Draw(overview)
    for i,(name,tick)in enumerate([('Kill streak',23),('Cyclone',64),('14X!',76)]):
        frame=render(tick);overview.paste(frame,(i*240,20));draw.text((i*240+8,5),name,fill=IVORY);frame.resize((720,480),Image.Resampling.NEAREST).save(OUT/f'state-{i+1}.png')
    overview.resize((1440,360),Image.Resampling.NEAREST).save(OUT/'states.png')
    render(76).resize((720,480),Image.Resampling.NEAREST).save(OUT/'hero.png')
    (OUT/'layout.json').write_text(json.dumps({'status':'visual_sketch_only','viewport':[240,160],'feedback':'single scene-palette NX! pop; shaded italic serif sprite; foliage outline','palette_source':'graphics/arena_forest_brook.bmp crop [440,176,680,336]','letter_bands':STREAK_BANDS,'outline':STREAK_EDGE,'shadow':STREAK_SHADOW,'visible_ticks_after_kill':38,'initial_chain':9,'final_chain':14,'background_crop':[440,176,680,336]},indent=2)+'\n',encoding='utf-8')
    (OUT/'index.html').write_text('''<!doctype html><meta charset="utf-8"><meta name="viewport" content="width=device-width"><title>Arcade kill streak sketch</title><style>body{background:#181420;color:#f0e8d0;font:16px system-ui;max-width:1100px;margin:24px auto;padding:0 20px}img{max-width:100%;image-rendering:pixelated}button,a{color:#70d0d8}button{background:#302b38;border:1px solid #746048;padding:10px 16px;margin:4px;cursor:pointer}.note{color:#b8aea0}</style><h1>Arcade kill streak</h1><p>RPG numerals using stone highlights and deep foliage shades sampled directly from this scene.</p><p><button onclick="document.querySelector('#preview').src='/feedback.gif'">Play</button><button onclick="document.querySelector('#preview').src='/feedback/slow.gif'">Half speed</button></p><img id="preview" src="/feedback.gif" alt="Animated simple gold kill streak pop"><p class="note">240×160 visual sketch, enlarged 3×. Scripted kills illustrate a streak reaching 14X! Gameplay is unchanged.</p>''',encoding='utf-8')
    print('Arcade feedback sketch: a single scene-palette kill-streak pop.')

if __name__=='__main__':main()
