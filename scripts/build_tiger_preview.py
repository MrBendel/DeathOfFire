"""Preview the original tiger hybrid's claw combo and launchable gauntlet."""
import json,math
from PIL import Image,ImageDraw
from hero_art_pipeline import ROOT,build,index_frame
from gba_bmp import write_bmp4
from build_throw_art import rgba
from build_rose_attack_preview import pose_at
from rose_chain_knife import render as chain_render

OUT=ROOT/'build/hero-tiger'
LEAD=12

def export(name,image,palette,height):
    pixels,result=index_frame(image,palette,128);write_bmp4(OUT/(name+'.bmp'),*image.size,pixels,palette)
    (OUT/(name+'.json')).write_text(json.dumps({'type':'sprite','width':image.width,'height':height,'bpp_mode':'bpp_4'},indent=2)+'\n');result.save(OUT/(name+'.png'));return result

def main():
    spec=json.loads((ROOT/'docs/art/hero-tiger.json').read_text());report=build(ROOT/'docs/art/hero-tiger.json',OUT)
    body=Image.open(OUT/'hero_tiger_se.png').convert('RGBA');palette=report['palette']
    source=Image.open(ROOT/'art/source/hero_tiger/v001-claw-fighter/tiger-se.png').convert('RGBA')
    # Source transparency cleanup is the same alpha cutoff used by the native pipeline.
    source.putalpha(source.getchannel('A').point(lambda a:a if a>=128 else 0))
    cw,ch=source.width/8,source.height/4
    item=source.crop((round(cw*7),round(ch*3),source.width,source.height));item=item.crop(item.getbbox())
    tile=Image.new('RGBA',(16,16));tile.alpha_composite(item.resize((14,10),Image.Resampling.BOX),(1,3));claw=export('tiger_launch_claw',tile,palette,16)
    with Image.open(ROOT/'graphics/vfx_chain.bmp')as im:chain=export('tiger_chain_links',rgba(im),palette,32)
    weapon=Image.new('RGBA',(32,32));weapon.alpha_composite(claw,(15,8))
    bg=Image.open(ROOT/'graphics/arena_forest_causeway.bmp').convert('RGBA');x=(bg.width-240)//2;y=(bg.height-160)//2;floor=bg.crop((x,y,x+240,y+160))
    def frame(tick,mode):
        clip=report['clips'][{'run':'run_se','claws':'attack_claws','launch':'attack_launch'}[mode]];age=tick-LEAD
        index=clip['start']+pose_at(age,clip['ticks_60hz'])if 0<=age<sum(clip['ticks_60hz'])else 0
        scene=floor.copy();ImageDraw.Draw(scene).ellipse((112,102,129,107),fill=(24,27,30,255));sprite=body.crop((0,index*32,32,(index+1)*32));scene.alpha_composite(sprite,(104,76))
        label='READY'
        if 0<=age<sum(clip['ticks_60hz']):label={'run':'RUN','claws':'CLAW COMBO','launch':'CLAW LAUNCH / RECALL'}[mode]
        if mode=='launch':
            hand=(132,90)if age<9 else(130,92)if age<33 else(121,92)
            scene.alpha_composite(chain_render(scene.size,age,hand,weapon,chain))
        crop=scene.crop((88,48,216,144)if mode=='launch'else(64,48,192,144)).convert('RGB').resize((384,288),Image.Resampling.NEAREST)
        board=Image.new('RGB',(384,320),(35,34,46));board.paste(crop,(0,32));ImageDraw.Draw(board).text((12,10),'TIGER HYBRID / '+label,fill=(240,232,208));return board
    colors=list(dict.fromkeys(tuple(c)for c in palette+[[35,34,46],[240,232,208]]));sample=floor.convert('RGB').quantize(colors=220)
    colors.extend(tuple(sample.getpalette()[i:i+3])for i in range(0,660,3));colors=colors[:256];gif_palette=Image.new('P',(1,1));gif_palette.putpalette([v for c in colors for v in c]+[0]*(768-len(colors)*3))
    for mode in ['run','claws','launch']:
        clip=report['clips'][{'run':'run_se','claws':'attack_claws','launch':'attack_launch'}[mode]];total=LEAD+sum(clip['ticks_60hz'])+24
        frames=[frame(t,mode).quantize(palette=gif_palette,dither=Image.Dither.NONE)for t in range(total)]
        for slow in [False,True]if mode=='launch'else[False]:
            name=mode+('-slow'if slow else'')+'.gif';frames[0].save(OUT/name,save_all=True,append_images=frames[1:],duration=[33 if slow else(20,10,20)[t%3]for t in range(total)],loop=0,optimize=False,disposal=2)
    frame(LEAD+20,'launch').save(OUT/'launch-proof.png')
    # One clean concept-scale pose beside the actual native game-size preview.
    concept=source.crop((0,0,round(cw),round(ch)));concept=concept.crop(concept.getbbox());scale=min(300/concept.width,340/concept.height);concept=concept.resize((round(concept.width*scale),round(concept.height*scale)),Image.Resampling.BOX)
    board=Image.new('RGB',(832,424),(35,34,46));d=ImageDraw.Draw(board);d.text((12,12),'ORIGINAL TIGER HYBRID / STEEL CLAWS',fill=(240,232,208));board.paste(concept,(12+(300-concept.width)//2,48),concept)
    scene=floor.copy();idle=body.crop((0,0,32,32));scene.alpha_composite(idle,(104,76));board.paste(scene.convert('RGB').resize((480,320),Image.Resampling.NEAREST),(340,48));d.text((340,22),'32 x 32 / 15 opaque colors / scene at 2x',fill=(170,184,196));d.text((12,398),'Human face + tiger ears, stripes and tail / paired metal claws',fill=(170,184,196));board.save(OUT/'concept-and-scale.png')
    (OUT/'review.json').write_text(json.dumps({'status':'exploratory character candidate; no ROM changes','launch':'mechanical right claw assembly, intact gloved hand','release_tick':8,'recall_tick':23,'catch_tick':33,'native_projectile':[16,16],'native_body':[32,32],'source_findings':report['warnings']},indent=2)+'\n')
    print('Tiger previews:',OUT)

if __name__=='__main__':main()
