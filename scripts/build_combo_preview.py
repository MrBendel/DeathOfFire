#!/usr/bin/env python3
"""Review two unchanged native slashes followed by a jumping spin finisher."""
import json,math,shutil
from functools import lru_cache
from PIL import Image,ImageDraw
from hero_art_pipeline import ROOT,build,index_frame
from build_throw_art import rgba
from build_isometric_preview import project_sprite
from gba_bmp import write_bmp4
from chain_art import chain_points

NORMAL_TICKS=20
SPIN_TICKS=[1,5,1,1,2,2,2,2,2,4,4,6]
LEAD=12
SPIN_START=LEAD+NORMAL_TICKS*2
LOOP=112
HOP_START=6
HOP_LAND=22
HOP_HEIGHT=22
TRAVEL=48
SKID=6
START_GROUND=(84,88)
BODY_SIZE=64
BODY_ANCHOR=(32,55)
HAND_OFFSETS=[(-4, -10), (-8, -20), (14, -20), (12, -23), (10, -22), (-8, -24), (-10, -21), (-11, -22), (-11, -22), (-6, -14), (-3, -11), (-4, -11)]

def ground_travel(tick):
    if tick<0:return (0,0)
    if tick<HOP_START:
        distance=-3*math.sin(math.pi*tick/HOP_START)
    elif tick<HOP_LAND:
        progress=(tick-HOP_START)/(HOP_LAND-HOP_START)
        distance=TRAVEL*(1-(1-progress)**2)
    else:
        progress=min(1,(tick-HOP_LAND)/4)
        distance=TRAVEL+SKID*(1-(1-progress)**2)
    return (round(distance),round(distance*.5))

def orbit_angle(tick):
    progress=max(0,min(1,(tick-HOP_START)/14))
    return -360*progress

def chain_radius(tick):
    if tick<HOP_START or tick>=26:return 0
    if tick<9:return 4+(tick-HOP_START)*16
    if tick<20:return 52
    return 52*(26-tick)/6

def jump_height(tick):
    """A short ballistic hop; the spin and shadow share a fixed floor pivot."""
    if tick<=HOP_START or tick>=HOP_LAND:return 0
    age=tick-HOP_START;duration=HOP_LAND-HOP_START
    return round(HOP_HEIGHT*4*age*(duration-age)/(duration*duration))

def pose_at(tick,ticks):
    for pose,duration in enumerate(ticks):
        if tick<duration:return pose
        tick-=duration
    return len(ticks)-1

def body_tick(tick):return tick-min(max(tick-7,0),2)
def crop(strip,index,size):return strip.crop((0,index*size,strip.width,(index+1)*size))

@lru_cache(maxsize=1)
def chain_assets():
    with Image.open(ROOT/'graphics/vfx_chain.bmp')as image:chain=rgba(image)
    with Image.open(ROOT/'graphics/thief_knife.bmp')as image:knife=crop(rgba(image),1,16)
    return chain,knife

@lru_cache(maxsize=1)
def landing_dust():
    with Image.open(ROOT/'gen/graphics/fx_step_dust.bmp')as image:return rgba(image)

def chain_geometry(tick,ground):
    lift=jump_height(tick);pose=pose_at(tick,SPIN_TICKS)
    hx,hy=HAND_OFFSETS[pose];hand=(ground[0]+hx,ground[1]+hy-lift)
    angle=math.radians(orbit_angle(tick));radius=chain_radius(tick)
    tip=(ground[0]+math.cos(angle)*radius,ground[1]-14-lift+math.sin(angle)*radius*.5)
    returning=max(0,min(1,(tick-20)/6))
    tip=(tip[0]*(1-returning)+hand[0]*returning,tip[1]*(1-returning)+hand[1]*returning)
    dx,dy=tip[0]-hand[0],tip[1]-hand[1];distance=math.hypot(dx,dy)
    unit=(dx/distance,dy/distance)if distance>0 else(1,0)
    hilt=(tip[0]-unit[0]*4,tip[1]-unit[1]*4)if distance>5 else hand
    return hand,hilt,tip,math.degrees(math.atan2(-unit[1],unit[0]))

def chain_layer(tick,ground):
    layer=Image.new('RGBA',(240,160))
    if tick<HOP_START or tick>=26:return layer
    chain,knife=chain_assets();hand,hilt,tip,angle=chain_geometry(tick,ground)
    if math.dist(hand,hilt)>4:
        for x,y,frame in chain_points(hand,hilt,tick>=20):
            layer.alpha_composite(crop(chain,frame,32),(round(x)-16,round(y)-16))
    blade=knife.rotate(angle,resample=Image.Resampling.NEAREST,expand=True)
    layer.alpha_composite(blade,(round(tip[0]-blade.width/2),round(tip[1]-blade.height/2)))
    return layer

def spin_effect(tick,effects):
    layer=Image.new('RGBA',(128,64))
    pose=pose_at(tick,SPIN_TICKS)
    if pose<2 or tick>=26:return layer
    head=min(pose,9)-2
    # The same perspective transform used for the directional normal swipes.
    # Each prior quarter fades into fragments as the head travels around her.
    for trail in range(min(head,5),-1,-1):
        index=min(7,2+trail+max(0,tick-20))
        angle=orbit_angle(tick)+trail*45
        projected,offset=project_sprite(crop(effects,index,64),(12,32),angle,1.1*chain_radius(tick)/52)
        layer.alpha_composite(projected,(64+offset[0],32+offset[1]))
    return layer

def base_scene(lift=0,ground=(120,100)):
    board=Image.new('RGBA',(240,160),(37,33,44,255));draw=ImageDraw.Draw(board)
    for x in range(-160,400,32):
        draw.line((x,0,x+320,160),fill=(48,43,55));draw.line((x,0,x-320,160),fill=(48,43,55))
    radius=round(9-3*lift/HOP_HEIGHT)
    half_height=2 if lift>7 else 3
    x,y=ground
    draw.ellipse((x-radius,y-half_height,x+radius,y+half_height),fill=(22,20,29))
    return board

def render(tick,hero,spin,effects,show_effects=True,show_chain=True):
    spin_age=tick-SPIN_START
    lift=jump_height(spin_age)
    travel=ground_travel(spin_age)
    gx,gy=START_GROUND[0]+travel[0],START_GROUND[1]+travel[1]
    board=base_scene(lift,(gx,gy));draw=ImageDraw.Draw(board)
    if show_effects and HOP_LAND<=spin_age<HOP_LAND+8:
        dust=landing_dust();frame=min((spin_age-HOP_LAND)//2,dust.height//16-1)
        puff=crop(dust,frame,16)
        for dx,dy in [(-4,-2),(-12,-6)]:
            board.alpha_composite(puff,(START_GROUND[0]+TRAVEL+dx-puff.width//2,START_GROUND[1]+TRAVEL//2+dy-12))
    if LEAD<=tick<SPIN_START:
        age=(tick-LEAD)%NORMAL_TICKS
        frame=8+pose_at(body_tick(age),[3,2,1,1,2,3,3,3])
        body=crop(hero,frame,32);anchor=(16,29)
        label='SLASH 1' if tick<LEAD+NORMAL_TICKS else 'SLASH 2'
        layer=Image.new('RGBA',board.size)
        if show_effects and age>=5:
            fx_pose=pose_at(age-5,[1,1,3,2,2,2,2,2])
            projected,offset=project_sprite(crop(effects,fx_pose,64),(12,32),45,.8)
            layer.alpha_composite(projected,(round(gx+6.7/math.sqrt(2)+offset[0]),round(gy-12+6.7/math.sqrt(2)/2+offset[1])))
    elif 0<=spin_age<sum(SPIN_TICKS):
        body=crop(spin,pose_at(spin_age,SPIN_TICKS),BODY_SIZE);anchor=BODY_ANCHOR
        label='COIL' if spin_age<HOP_START else 'CHAIN CYCLONE' if spin_age<HOP_LAND else 'REEL / LAND' if spin_age<26 else 'CATCH'
        layer=Image.new('RGBA',board.size)
        if show_effects:layer.alpha_composite(spin_effect(spin_age,effects),(gx-64,gy-46-lift))
        if show_chain:layer.alpha_composite(chain_layer(spin_age,(gx,gy)))
    else:
        body=crop(hero,8,32);anchor=(16,29);label='READY';layer=Image.new('RGBA',board.size)
    # Far half passes behind her torso; near half crosses in front of her legs.
    plane=gy-14-lift
    back=layer.copy();back.paste((0,0,0,0),(0,plane,240,160))
    front=layer.copy();front.paste((0,0,0,0),(0,0,240,plane))
    board.alpha_composite(back);board.alpha_composite(body,(gx-anchor[0],gy-anchor[1]-lift));board.alpha_composite(front)
    draw=ImageDraw.Draw(board);draw.text((10,10),label,fill=(232,224,200))
    active=0 if tick<LEAD+20 else 1 if tick<SPIN_START else 2
    for i in range(3):
        x=86+i*27;pressed=LEAD<=tick<SPIN_START+sum(SPIN_TICKS) and i<=active
        draw.rounded_rectangle((x,132,x+15,147),radius=3,fill=(72,200,216)if pressed else (56,50,62),outline=(168,232,232)if pressed else(95,86,100))
        draw.text((x+5,134),'A',fill=(24,40,48)if pressed else(190,184,195))
    return board.convert('RGB')

def main():
    out=ROOT/'build/combo-art';report=build(ROOT/'docs/art/hero-chain-spin.json',out,strict=True)
    with Image.open(out/'hero_spin_candidate.bmp')as image:spin=rgba(image)
    with Image.open(ROOT/'graphics/hero_ash.bmp')as image:hero=rgba(image)
    fx_out=ROOT/'build/attack-art'
    if not(fx_out/'slash_swipe_candidate.bmp').exists():build(ROOT/'docs/art/swipe.json',fx_out,strict=True)
    with Image.open(fx_out/'slash_swipe_candidate.bmp')as image:effects=rgba(image);fx_palette=[tuple(image.getpalette()[i*3:i*3+3])for i in range(16)]
    for side in range(2):
        indices=[]
        for tick in range(sum(SPIN_TICKS)):
            effect=spin_effect(tick,effects).crop((side*64,0,(side+1)*64,64));pixels,_=index_frame(effect,fx_palette,128);indices.extend(pixels)
        write_bmp4(out/f'spin_fx_{"lr"[side]}_candidate.bmp',64,64*sum(SPIN_TICKS),indices,fx_palette)
    palette_colors=list(dict.fromkeys(tuple(rgb)for rgb in report['palette']+fx_palette+[[37,33,44],[48,43,55],[22,20,29],[232,224,200],[72,200,216],[168,232,232],[56,50,62],[95,86,100],[24,40,48],[190,184,195]]))
    palette=Image.new('P',(1,1));palette.putpalette([v for rgb in palette_colors for v in rgb]+[0]*(768-len(palette_colors)*3))
    duration=[20 if t%3!=1 else 10 for t in range(LOOP)]
    for name,fx,slow,chain in [('combo',True,False,True),('combo-slow',True,True,True),('combo-chain',False,False,True),('combo-body',False,False,False)]:
        frames=[render(t,hero,spin,effects,fx,chain).resize((720,480),Image.Resampling.NEAREST).quantize(palette=palette,dither=Image.Dither.NONE)for t in range(LOOP)]
        frames[0].save(out/f'{name}.gif',save_all=True,append_images=frames[1:],duration=[d*(2 if slow else 1)for d in duration],loop=0,optimize=False,disposal=2)
    shutil.copyfile(out/'combo.gif',out/'combo-jump.gif')
    shutil.copyfile(out/'combo.gif',out/'combo-chain-cyclone.gif')
    contact=Image.new('RGB',(960,320))
    for i,t in enumerate([18,38,54,59,63,67,72,78]):
        frame=render(t,hero,spin,effects);ImageDraw.Draw(frame).text((10,151),f'tick {t}',fill=(232,224,200));contact.paste(frame,(i%4*240,i//4*160))
    contact.save(out/'combo-contact.png')
    render(SPIN_START+14,hero,spin,effects).resize((720,480),Image.Resampling.NEAREST).save(out/'spin-peak.png')
    poses=Image.new('RGB',(768,408),(37,33,44));draw=ImageDraw.Draw(poses)
    for i in range(12):
        pose=crop(spin,i,BODY_SIZE).resize((192,192),Image.Resampling.NEAREST).crop((24,64,168,184));x=i%4*192;y=i//4*136
        # Enlarge around the same ground pivot; this is a pose review, not a rescaled runtime body.
        poses.paste(pose,(x+24,y),pose);draw.text((x+8,y+122),f'{i}: '+report['clips']['attack_spin']['poses'][i] if 'poses'in report['clips']['attack_spin'] else str(i),fill=(232,224,200))
    poses.save(out/'spin-poses.png')
    timing={'status':'animation_proposal','normal_attacks':2,'normal_ticks':20,'spin_start':SPIN_START,'spin_ticks':SPIN_TICKS,'spin_total':sum(SPIN_TICKS),'active_window':[6,22],'spin_body_anchor':list(BODY_ANCHOR),'spin_body_pixels':27,'fx_projection':'2:1 floor; far half behind body, near half in front','loop_ticks':LOOP,'hop':{'start':HOP_START,'land':HOP_LAND,'height_pixels':HOP_HEIGHT,'lift_by_tick':[jump_height(t)for t in range(sum(SPIN_TICKS))]},'travel_by_tick':[ground_travel(t)for t in range(32)],'hand_offsets':HAND_OFFSETS,'chain':{'release':6,'full_extension':9,'return':20,'catch':26,'radius':52},'inventory':'Grid prototype removed; archived locally in build/inventory-on-hold.zip'}
    (out/'timing.json').write_text(json.dumps(timing,indent=2)+'\n')
    (out/'index.html').write_text('''<!doctype html><meta charset="utf-8"><meta name="viewport" content="width=device-width"><title>Thief combo · chained knife cyclone</title><style>body{background:#25212c;color:#e8e0c8;font:16px system-ui;margin:24px auto;padding:0 20px;max-width:1000px}img{max-width:100%;image-rendering:pixelated}button,a{color:#8de2e4}button{background:#38323e;border:1px solid #685e70;padding:10px 16px;margin:4px;cursor:pointer}small{color:#b5aabd}</style><h1>Slash → slash → chain cyclone</h1><p>Proposed third-hit finisher: two unchanged normal cuts, then a driving aerial turn that whips the knife around on its chain, followed by a skid and catch.</p><p><button onclick="document.querySelector('#combo').src='/combo/cyclone.gif'">Full speed</button><button onclick="document.querySelector('#combo').src='/combo/slow.gif'">Half speed</button><button onclick="document.querySelector('#combo').src='/combo/chain.gif'">Chain without glow</button><button onclick="document.querySelector('#combo').src='/combo/body.gif'">Body only</button></p><img id="combo" src="/combo/cyclone.gif" alt="Two normal slashes followed by the aerial chained knife cyclone"><p><small>Animation proposal at native GBA size, enlarged 3×. A → A → A is the proposed combo input. The spin is being reviewed before combat integration.</small></p><h2>Spin poses</h2><img src="/combo/poses.png" alt="Twelve dynamic chain-spin poses"><p><a href="/combo/contact.png">Combo contact sheet</a> · <a href="/combo/raw">Source pose browser</a></p>''',encoding='utf-8')
    print('Combo preview: existing normal cut x2 + 12-pose / 32-tick aerial chain cyclone. build/combo-art/index.html')

if __name__=='__main__':main()
