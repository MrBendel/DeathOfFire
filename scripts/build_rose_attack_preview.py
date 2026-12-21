"""Animate the original pink-haired heroine's three sword attacks at native scale."""
import json
from PIL import Image,ImageDraw
from hero_art_pipeline import ROOT,build
from build_isometric_preview import project_sprite

OUT=ROOT/'build/hero-rose-attacks'
NAMES=['attack_forehand','attack_backhand','attack_cleave']
LABELS=['FOREHAND','RETURN CUT','HEAVY CLEAVE']
LEAD=12

def pose_at(tick,durations):
    for i,duration in enumerate(durations):
        if tick<duration:return i
        tick-=duration
    return len(durations)-1

def playback(tick,report,only=None):
    tick-=LEAD
    choices=list(enumerate(NAMES)) if only is None else [(only,NAMES[only])]
    if tick<0:return 0,0,'READY',-1
    for i,name in choices:
        clip=report['clips'][name]
        # Chain from follow-through instead of fully returning to guard each hit.
        ticks=clip['ticks_60hz'][:-2] if only is None and i<2 else clip['ticks_60hz']
        duration=sum(ticks)
        if tick<duration:
            pose=pose_at(tick,ticks);return clip['start']+pose,i,LABELS[i],tick
        tick-=duration
    return report['clips'][NAMES[2]]['start']+report['clips'][NAMES[2]]['count']-1,0,'READY',-1

def main():
    report=build(ROOT/'docs/art/hero-rose-attacks.json',OUT)
    fx_report=build(ROOT/'docs/art/swipe.json',OUT/'effects',strict=True)
    body=Image.open(OUT/'hero_rose_attacks.png').convert('RGBA')
    effects=Image.open(OUT/'effects/slash_swipe_candidate.png').convert('RGBA')
    bg=Image.open(ROOT/'graphics/arena_forest_causeway.bmp').convert('RGBA')
    x=(bg.width-240)//2;y=(bg.height-160)//2;background=bg.crop((x,y,x+240,y+160))
    fx_ticks=fx_report['clips']['swipe_e']['ticks_60hz']
    durations=[sum(report['clips'][n]['ticks_60hz'])for n in NAMES]
    combo_duration=sum(sum(report['clips'][n]['ticks_60hz'][:-2] if i<2 else report['clips'][n]['ticks_60hz'])for i,n in enumerate(NAMES))
    def frame(tick,enabled=True,only=None):
        index,attack,label,age=playback(tick,report,only)
        sprite=body.crop((0,index*32,32,(index+1)*32))
        scene=background.copy();d=ImageDraw.Draw(scene);d.ellipse((113,102,128,107),fill=(24,27,30,255))
        layer=Image.new('RGBA',(240,160));start=sum(report['clips'][NAMES[attack]]['ticks_60hz'][:3])
        if enabled and start<=age<start+sum(fx_ticks):
            pose=pose_at(age-start,fx_ticks);swipe=effects.crop((0,pose*64,64,(pose+1)*64))
            if attack==1:
                # Follow the blade from screen-right through the upper arc to left.
                heading=[-20,-80,-140,-170,-180,-180,-180,-180][pose]
                swipe=swipe.transpose(Image.Transpose.FLIP_TOP_BOTTOM)
                projected,offset=project_sprite(swipe,(12,32),heading,.72)
                origin=(120,94)
            else:
                projected,offset=project_sprite(swipe,(12,32),45,.8 if attack==0 else 1.0)
                origin=(126,94)
            layer.alpha_composite(projected,(origin[0]+offset[0],origin[1]+offset[1]))
        # Far side behind torso; near side in front, same ground registration.
        far=layer.copy();far.paste((0,0,0,0),(0,99,240,160));scene.alpha_composite(far)
        scene.alpha_composite(sprite,(104,76))
        near=layer.copy();near.paste((0,0,0,0),(0,0,240,99));scene.alpha_composite(near)
        board=Image.new('RGB',(808,354),(35,34,46));text=ImageDraw.Draw(board)
        text.text((12,8),'SWORD COMBO / '+label,fill=(240,232,208));text.text((12,26),'240 x 160 scene / 2x nearest',fill=(170,184,196))
        board.paste(scene.convert('RGB').resize((480,320),Image.Resampling.NEAREST),(8,34))
        text.text((510,8),'BODY ONLY / 6x pixels',fill=(240,232,208))
        tile=Image.new('RGBA',(48,48),(35,34,46,255));tile.alpha_composite(sprite,(8,8))
        board.paste(tile.convert('RGB').resize((288,288),Image.Resampling.NEAREST),(508,34))
        text.text((510,330),'32x32 / 15 opaque colors / SE study',fill=(170,184,196))
        return board
    # Fixed palette prevents per-frame quantization shimmer in the exported GIF.
    palette_colors=list(dict.fromkeys(tuple(c)for c in report['palette']+fx_report['palette']+[[35,34,46],[240,232,208],[170,184,196]]))
    # Scene is static: reserve the rest of the GIF palette for the background.
    reduced=background.convert('RGB').quantize(colors=210)
    scene_colors=[tuple(reduced.getpalette()[i:i+3])for i in range(0,630,3)]
    colors=(palette_colors+scene_colors)[:256];palette=Image.new('P',(1,1));palette.putpalette([v for c in colors for v in c]+[0]*(768-len(colors)*3))
    def save(name,enabled=True,only=None,slow=False,mobile=False):
        total=LEAD+(combo_duration if only is None else durations[only])+24
        frames=[]
        for t in range(total):
            image=frame(t,enabled,only)
            if mobile:
                # Crop the rendered 2x scene and magnify once more for phone review.
                crop=image.crop((152,134,344,294)).resize((384,320),Image.Resampling.NEAREST)
                image=Image.new('RGB',(384,352),(35,34,46));image.paste(crop,(0,32))
                label=playback(t,report,only)[2];ImageDraw.Draw(image).text((12,10),'REVISED COMBO / '+label,fill=(240,232,208))
            frames.append(image.quantize(palette=palette,dither=Image.Dither.NONE))
        timings=[33 if slow else (20,10,20)[t%3]for t in range(total)]
        frames[0].save(OUT/name,save_all=True,append_images=frames[1:],duration=timings,loop=0,optimize=False,disposal=2)
    save('combo.gif');save('combo-body.gif',False);save('combo-slow.gif',slow=True)
    save('combo-return-sweep.gif');save('combo-return-sweep-slow.gif',slow=True)
    save('combo-return-sweep-mobile.gif',mobile=True);save('combo-return-sweep-mobile-slow.gif',slow=True,mobile=True)
    for i,name in enumerate(['forehand.gif','backhand.gif','cleave.gif']):save(name,only=i)
    frame(LEAD+6).save(OUT/'impact.png')
    (OUT/'index.html').write_text("""<!doctype html><html lang=en><meta charset=utf-8><meta name=viewport content='width=device-width'><title>Rose sword attacks</title><style>body{background:#23222e;color:#f0e8d0;font:16px system-ui;max-width:1000px;margin:28px auto;padding:0 20px}h1{font-size:28px}img{max-width:100%;image-rendering:pixelated}button{padding:12px;margin:4px;background:#384858;color:#f0e8d0;border:1px solid #98a0b0;border-radius:9px;cursor:pointer}p{color:#b9bec9}</style><h1>Pink-red swordswoman / sword combo</h1><p>Forehand → returning cut → heavy cleave. Scene at 2x; body-only view at 6x. Original SE animation study, not installed in the game.</p><nav><button data-src=combo.gif>Full combo</button><button data-src=combo-body.gif>Without slash effects</button><button data-src=combo-slow.gif>Slow motion</button><button data-src=forehand.gif>Forehand</button><button data-src=backhand.gif>Return cut</button><button data-src=cleave.gif>Heavy cleave</button></nav><img id=preview src=combo.gif alt='Animated native sword combo, scene and enlarged body view'><p>Revised cross-body return slash. Straight-forward recovery drawings are omitted; the combo links directly from follow-through. Source edge/omitted-cell findings remain; native frames have no canvas-clipping findings. Effects reuse the original separate game swipe. Final directional poses and gameplay timing are still to be built.</p><script>document.querySelectorAll('[data-src]').forEach(b=>b.onclick=()=>document.getElementById('preview').src=b.dataset.src)</script></html>""",encoding='utf-8')
    print('Rose attack review:',OUT/'index.html')

if __name__=='__main__':main()
