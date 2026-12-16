#!/usr/bin/env python3
"""Eight-angle perspective study; does not change gameplay or source sprites."""
import json
import math
from pathlib import Path
from PIL import Image,ImageDraw
from build_attack_preview import effect_pose,hero_tick,pose_at,strip_frame,main as build_attacks
from hero_art_pipeline import ROOT,encode_png


def project_vector(x,y,degrees):
    angle=math.radians(degrees)
    return (math.cos(angle)*x-math.sin(angle)*y,
            .5*(math.sin(angle)*x+math.cos(angle)*y))


def project_sprite(image,pivot,degrees,scale):
    """Apply D(1,.5) * R(world heading), preserving the emission pivot."""
    px,py=pivot
    corners=[project_vector((x-px)*scale,(y-py)*scale,degrees)
             for x,y in [(0,0),(image.width,0),(0,image.height),(image.width,image.height)]]
    left,top=math.floor(min(p[0]for p in corners)),math.floor(min(p[1]for p in corners))
    right,bottom=math.ceil(max(p[0]for p in corners)),math.ceil(max(p[1]for p in corners))
    a=math.radians(degrees);c,s=math.cos(a),math.sin(a)
    # Inverse: R(-heading) * D(1,2), then convert back to source pixels.
    coeff=(c/scale,2*s/scale,px+(c*left+2*s*top)/scale,
           -s/scale,2*c/scale,py+(-s*left+2*c*top)/scale)
    output=image.transform((right-left,bottom-top),Image.Transform.AFFINE,coeff,Image.Resampling.NEAREST)
    return output,(left,top)


def render(tick,facing,data,hero_image,fx_image):
    hero,fx,timing=data['hero'],data['fx'],data['timing']
    board=Image.new('RGB',(240,160),(54,48,60));draw=ImageDraw.Draw(board)
    for x in range(-160,400,32):
        draw.line((x,0,x+320,160),fill=(65,59,72));draw.line((x,0,x-320,160),fill=(65,59,72))
    clip=hero['clips'][facing['clip']];t=hero_tick(tick,timing)
    if t>=sum(clip['ticks_60hz']):clip=hero['clips']['idle_'+facing['clip'][7:]];t=0
    body=strip_frame(hero_image,hero,clip,pose_at(clip,t))
    if facing['flip']:body=body.transpose(Image.Transpose.FLIP_LEFT_RIGHT)
    ax,ay=hero['anchor'];board.paste(body,(120-ax,100-ay),body)
    swipe=fx['clips']['swipe_e'];pose=effect_pose(swipe,tick,timing['effect_start_tick'])
    if pose is not None:
        image=strip_frame(fx_image,fx,swipe,pose)
        image,offset=project_sprite(image,fx['anchor'],facing['world_angle'],timing['effect_scale'])
        ox,oy=project_vector(6.7,0,facing['world_angle'])
        board.paste(image,(round(120+ox+offset[0]),round(88+oy+offset[1])),image)
    return board


def main():
    build_attacks()
    out=ROOT/'build/isometric-angles';out.mkdir(parents=True,exist_ok=True)
    data=json.loads((ROOT/'build/attack-art/attack.json').read_text())
    hero=data['hero'];fx=data['fx']
    with Image.open(ROOT/'graphics/hero_ash.bmp') as image:indices=image.tobytes();size=image.size
    body=Image.new('RGBA',size);body.putdata([tuple(hero['palette'][i])+(255,)if i else(0,0,0,0)for i in indices])
    with Image.open(ROOT/'build/attack-art/slash_swipe_candidate.png') as image:effect=image.convert('RGBA')
    payload=dict(data,projection='iso',hero_image='data:image/png;base64,'+encode_png(body),fx_image='data:image/png;base64,'+encode_png(effect))
    template=(ROOT/'scripts/templates/attack_preview.html').read_text(encoding='utf-8')
    template=template.replace('Directional sword attacks','Isometric attack angles').replace('The body, blade and grand swipe face the same target. North uses a full back view.','Perspective study: equal world reach, projected onto the same 2:1 plane as the floor. Gameplay still uses the earlier projection.')
    template=template.replace('href="/attack.gif"','href="/angles.gif"')
    (out/'review.html').write_text(template.replace('__PAYLOAD__',json.dumps(payload).replace('</','<\\/')),encoding='utf-8')
    palette_colors=list(dict.fromkeys(tuple(c)for c in hero['palette']+fx['palette']+[[54,48,60],[65,59,72],[240,248,232],[35,34,46]]))
    palette=Image.new('P',(1,1));palette.putpalette([v for color in palette_colors for v in color]+[0]*(768-len(palette_colors)*3))
    layout=[['NW','N','NE'],['W',None,'E'],['SW','S','SE']]
    boards=[]
    for tick in range(60):
        board=Image.new('RGB',(576,432),(35,34,46))
        for row,keys in enumerate(layout):
            for col,key in enumerate(keys):
                if key is None:
                    text=ImageDraw.Draw(board)
                    text.text((col*192+20,row*144+30),'SAME WORLD REACH',fill=(240,248,232))
                    text.text((col*192+20,row*144+52),'2:1 floor projection',fill=(240,248,232))
                    text.text((col*192+20,row*144+82),'N / S: 50%',fill=(240,248,232))
                    text.text((col*192+20,row*144+99),'E / W: 100%',fill=(240,248,232))
                    text.text((col*192+20,row*144+116),'Diagonals: 79%',fill=(240,248,232))
                    continue
                facing=data['facings'][key]
                card=render(tick,facing,data,body,effect).crop((24,12,216,156))
                ratio=math.hypot(*project_vector(1,0,facing['world_angle']))
                ImageDraw.Draw(card).text((10,8),f'{key} - {round(ratio*100)}%',fill=(240,248,232))
                board.paste(card,(col*192,row*144))
        if tick==7:board.resize((1152,864),Image.Resampling.NEAREST).save(out/'angles.png')
        boards.append(board.resize((1152,864),Image.Resampling.NEAREST).quantize(palette=palette,dither=Image.Dither.NONE))
    boards[0].save(out/'angles.gif',save_all=True,append_images=boards[1:],duration=[20,10,20]*20,loop=0,optimize=False,disposal=2)
    (out/'projection.json').write_text(json.dumps({'scope':'preview only; gameplay unchanged','matrix':'diag(1,0.5) * rotation(world_heading)','relative_reach':{k:math.hypot(*project_vector(1,0,v['world_angle']))for k,v in data['facings'].items()}},indent=2)+'\n')
    print(f'Isometric comparison: {out / "angles.gif"}')


if __name__=='__main__':main()
