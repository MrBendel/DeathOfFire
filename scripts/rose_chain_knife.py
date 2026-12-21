"""Native steel knife and repeating chain for the Rose animation candidate."""
import json,math
from PIL import Image,ImageDraw,ImageChops
from hero_art_pipeline import ROOT,index_frame
from gba_bmp import write_bmp4
from build_throw_art import rgba
from chain_art import chain_points

RELEASE=8
OUTWARD=12
HOLD=3
RECALL=10
CATCH=RELEASE+OUTWARD+HOLD+RECALL
LAUNCH=(132,90)
FARTHEST=(186,117)

def geometry(age,hand):
    flight=age-RELEASE
    if flight<0 or age>=CATCH:return None
    returning=flight>=OUTWARD+HOLD
    if flight<OUTWARD:
        p=(flight+1)/OUTWARD;end=(LAUNCH[0]+54*p,LAUNCH[1]+27*p)
    elif not returning:end=FARTHEST
    else:
        p=(flight-OUTWARD-HOLD+1)/RECALL
        end=(FARTHEST[0]*(1-p)+hand[0]*p,FARTHEST[1]*(1-p)+hand[1]*p)
    return end,returning

def export(name,image,palette,out,height):
    pixels,result=index_frame(image,palette,128)
    write_bmp4(out/(name+'.bmp'),*image.size,pixels,palette)
    (out/(name+'.json')).write_text(json.dumps({'type':'sprite','width':image.width,'height':height,'bpp_mode':'bpp_4'},indent=2)+'\n')
    result.save(out/(name+'.png'));return result

def assets(palette,out):
    source=Image.open(ROOT/'art/source/hero_rose/v005-chain-knife/knife.png').convert('RGBA')
    # Discard generated background haze before fitting the opaque steel silhouette.
    alpha=source.getchannel('A');source.putalpha(alpha.point(lambda a:a if a>=240 else 0));bounds=source.getbbox()
    if not bounds:raise ValueError('Knife master has no opaque shape')
    cut=source.crop(bounds)
    # Deliberately broaden the steel at native size so it reads as a blade, not a line.
    dimensions=(14,8)
    tile=Image.new('RGBA',(16,16));tile.alpha_composite(cut.resize(dimensions,Image.Resampling.BOX),((16-dimensions[0])//2,(16-dimensions[1])//2))
    knife=export('rose_chain_knife',tile,palette,out,16)
    with Image.open(ROOT/'graphics/vfx_chain.bmp')as im:original=rgba(im)
    chain=export('rose_chain_links',original,palette,out,32)
    # Hilt ring at (1,8), blade extends right; rotate around the chain attachment.
    weapon=Image.new('RGBA',(32,32));weapon.alpha_composite(knife,(15,8))
    return weapon,chain

def render(size,age,hand,weapon,chain):
    layer=Image.new('RGBA',size);motion=geometry(age,hand)
    if motion is None:return layer
    end,returning=motion;dx=end[0]-hand[0];dy=end[1]-hand[1];length=math.hypot(dx,dy)
    if length<2:return layer
    for x,y,index in chain_points(hand,end,returning):
        tile=chain.crop((0,index*32,32,(index+1)*32));layer.alpha_composite(tile,(round(x)-16,round(y)-16))
    # Clip the repeated texture at both ends, so it grows without stretching links.
    sag=min(5,length/16)if returning else 0
    points=[(round(hand[0]+dx*t/24),round(hand[1]+dy*t/24+4*sag*(t/24)*(1-t/24)))for t in range(25)]
    mask=Image.new('L',size);ImageDraw.Draw(mask).line(points,fill=255,width=5)
    layer.putalpha(ImageChops.multiply(layer.getchannel('A'),mask))
    angle=-math.degrees(math.atan2(dy,dx));rotated=weapon.rotate(angle,resample=Image.Resampling.NEAREST,center=(16,16))
    layer.alpha_composite(rotated,(round(end[0])-16,round(end[1])-16))
    return layer
