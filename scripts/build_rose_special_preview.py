"""Review grounded sword-spin combos and a separate knife throw; no ROM install."""
import json,math,shutil
from PIL import Image,ImageDraw
from hero_art_pipeline import ROOT,build
from build_isometric_preview import project_sprite
from rose_chain_knife import assets as chain_assets, render as chain_render, CATCH
from build_rose_attack_preview import pose_at

OUT=ROOT/'build/hero-rose-specials'
LEAD=12

def main():
    special=build(ROOT/'docs/art/hero-rose-specials.json',OUT)
    attack=build(ROOT/'docs/art/hero-rose-attacks.json',ROOT/'build/hero-rose-attacks')
    fx=build(ROOT/'docs/art/swipe.json',OUT/'effects',strict=True)
    bodies=Image.open(OUT/'hero_rose_specials.png').convert('RGBA')
    cuts=Image.open(ROOT/'build/hero-rose-attacks/hero_rose_attacks.png').convert('RGBA')
    effects=Image.open(OUT/'effects/slash_swipe_candidate.png').convert('RGBA')
    weapon,chain=chain_assets(special['palette'],OUT)
    bg=Image.open(ROOT/'graphics/arena_forest_causeway.bmp').convert('RGBA');x=(bg.width-240)//2;y=(bg.height-160)//2;background=bg.crop((x,y,x+240,y+160))
    first=attack['clips']['attack_forehand'];second=attack['clips']['attack_backhand']
    first_ticks=first['ticks_60hz'][:-2];second_ticks=second['ticks_60hz'][:-2]
    prefix=sum(first_ticks)+sum(second_ticks)
    spin=special['clips']['attack_spin'];throw=special['clips']['attack_knife']
    fx_ticks=fx['clips']['swipe_e']['ticks_60hz']
    def body_at(tick,mode):
        age=tick-LEAD
        if age<0:return bodies.crop((0,0,32,32)),'READY',-1,-1
        if mode=='combo' and age<prefix:
            i=0 if age<sum(first_ticks) else 1
            local=age if i==0 else age-sum(first_ticks)
            clip=first if i==0 else second;ticks=first_ticks if i==0 else second_ticks
            index=clip['start']+pose_at(local,ticks)
            return cuts.crop((0,index*32,32,(index+1)*32)),['SLASH','RETURN CUT'][i],local,i
        local=age-prefix if mode=='combo' else age
        clip=throw if mode=='knife' else spin
        if local>=sum(clip['ticks_60hz']):return bodies.crop((0,0,32,32)),'READY',local,-1
        index=clip['start']+pose_at(local,clip['ticks_60hz'])
        return bodies.crop((0,index*32,32,(index+1)*32)),'CHAIN KNIFE'if mode=='knife'else'SWORD SPIN',local,3 if mode=='knife'else 2
    def faded(image,alpha):
        result=image.copy();result.putalpha(result.getchannel('A').point(lambda a:round(a*alpha)));return result
    def render(tick,mode='combo',show_fx=True,mobile=True):
        body,label,age,kind=body_at(tick,mode)
        scene=background.copy();ImageDraw.Draw(scene).ellipse((113,102,128,107),fill=(24,27,30,255))
        layer=Image.new('RGBA',(240,160))
        if show_fx and kind in (0,1):
            clip=first if kind==0 else second;start=sum(clip['ticks_60hz'][:3])
            if start<=age<start+sum(fx_ticks):
                phase=pose_at(age-start,fx_ticks);swipe=effects.crop((0,phase*64,64,(phase+1)*64))
                if kind==1:
                    heading=[-20,-80,-140,-170,-180,-180,-180,-180][phase];swipe=swipe.transpose(Image.Transpose.FLIP_TOP_BOTTOM);origin=(120,94)
                else:heading=45;origin=(126,94)
                projected,offset=project_sprite(swipe,(12,32),heading,.72 if kind else .8);layer.alpha_composite(projected,(origin[0]+offset[0],origin[1]+offset[1]))
        if show_fx and kind==2 and 5<=age<15:
            elapsed=age-5;phase=[0,1,2,2,2,3,3,4,5,6][elapsed];swipe=effects.crop((0,phase*64,64,(phase+1)*64));heading=180+elapsed*36
            for trail,opacity in [(2,.2),(1,.45),(0,1)]:
                if elapsed<trail:continue
                projected,offset=project_sprite(faded(swipe,opacity),(12,32),heading-trail*55,.70)
                layer.alpha_composite(projected,(120+offset[0],94+offset[1]))
        far=layer.copy();far.paste((0,0,0,0),(0,98,240,160));scene.alpha_composite(far)
        scene.alpha_composite(body,(104,76))
        near=layer.copy();near.paste((0,0,0,0),(0,0,240,98));scene.alpha_composite(near)
        # Steel projectile and real chain share the moving right-hand attachment.
        if mode=='knife':
            throw_age=tick-LEAD
            if throw_age<9:hand=(132,90)
            elif throw_age<29:hand=(127,94)
            elif throw_age<32:hand=(122,95)
            else:hand=(120,90)
            scene.alpha_composite(chain_render(scene.size,throw_age,hand,weapon,chain))
        if mobile:
            crop=scene.crop((88,48,216,144)if mode=='knife'else(64,48,192,144)).convert('RGB').resize((384,288),Image.Resampling.NEAREST)
            board=Image.new('RGB',(384,320),(35,34,46));board.paste(crop,(0,32));ImageDraw.Draw(board).text((12,10),('RANGED / 'if mode=='knife'else'COMBO / ')+label,fill=(240,232,208))
        else:
            board=Image.new('RGB',(808,354),(35,34,46));d=ImageDraw.Draw(board);d.text((12,10),'SWORDSWOMAN / '+label,fill=(240,232,208));board.paste(scene.convert('RGB').resize((480,320),Image.Resampling.NEAREST),(8,34))
            tile=Image.new('RGBA',(48,48),(35,34,46,255));tile.alpha_composite(body,(8,8));board.paste(tile.convert('RGB').resize((288,288),Image.Resampling.NEAREST),(508,34));d.text((510,10),'BODY ONLY / 6x',fill=(240,232,208))
        return board
    colors=list(dict.fromkeys(tuple(c)for c in attack['palette']+fx['palette']+[[35,34,46],[240,232,208]]))
    sample=background.convert('RGB').quantize(colors=200);colors.extend(tuple(sample.getpalette()[i:i+3])for i in range(0,600,3));colors=colors[:256]
    palette=Image.new('P',(1,1));palette.putpalette([v for c in colors for v in c]+[0]*(768-len(colors)*3))
    def save(name,mode='combo',show_fx=True,slow=False,mobile=True):
        total=LEAD+(prefix+sum(spin['ticks_60hz'])if mode=='combo'else sum((throw if mode=='knife'else spin)['ticks_60hz']))+24
        frames=[render(t,mode,show_fx,mobile).quantize(palette=palette,dither=Image.Dither.NONE)for t in range(total)]
        frames[0].save(OUT/name,save_all=True,append_images=frames[1:],duration=[33 if slow else(20,10,20)[t%3]for t in range(total)],loop=0,optimize=False,disposal=2)
    save('sword-spin-combo.gif');save('sword-spin-combo-slow.gif',slow=True);save('spin-only.gif',mode='spin');save('knife-throw.gif',mode='knife');save('knife-throw-slow.gif',mode='knife',slow=True)
    save('knife-chain-recall.gif',mode='knife');save('knife-chain-recall-slow.gif',mode='knife',slow=True)
    save('spin-body.gif',mode='spin',show_fx=False,mobile=False);save('sword-spin-wide.gif',mobile=False)
    render(LEAD+prefix+10).save(OUT/'spin-impact.png');render(LEAD+20,mode='knife').save(OUT/'knife-release.png');render(LEAD+27,mode='knife').save(OUT/'knife-recall.png')
    page="""<!doctype html><html lang=en><meta charset=utf-8><meta name=viewport content='width=device-width'><title>Rose spin and knife</title><style>body{background:#23222e;color:#f0e8d0;font:16px system-ui;max-width:850px;margin:25px auto;padding:0 20px}img{max-width:100%;image-rendering:pixelated}button{padding:12px;margin:4px;background:#384858;color:#f0e8d0;border:1px solid #98a0b0;border-radius:8px}p{color:#b9bec9}</style><h1>Sword spin + knife throw</h1><p>Slash → return cut → grounded spin. The steel knife extends on a visible repeating chain and reels back into her throwing hand; her sword stays in the other hand. Native 32x32 body study, not installed in the game.</p><nav><button data-src=sword-spin-combo.gif>Spin combo</button><button data-src=sword-spin-combo-slow.gif>Slow combo</button><button data-src=spin-only.gif>Spin only</button><button data-src=spin-body.gif>Spin body</button><button data-src=knife-throw.gif>Chain knife</button><button data-src=knife-throw-slow.gif>Slow recall</button></nav><img id=preview src=sword-spin-combo.gif alt='Pink-haired swordswoman spin combo'><script>document.querySelectorAll('[data-src]').forEach(b=>b.onclick=()=>document.getElementById('preview').src=b.dataset.src)</script></html>"""
    (OUT/'index.html').write_text(page,encoding='utf-8')
    # Keep the existing localhost review address useful; phone previews remain inline GIFs.
    review=ROOT/'build/hero-rose-attacks'
    for name in ['sword-spin-combo.gif','sword-spin-combo-slow.gif','spin-only.gif','spin-body.gif','knife-throw.gif','knife-throw-slow.gif','knife-chain-recall.gif','knife-chain-recall-slow.gif']:
        shutil.copy2(OUT/name,review/name)
    (review/'specials.html').write_text(page,encoding='utf-8')
    (OUT/'review.json').write_text(json.dumps({'body_frame_size':[32,32],'body_anchor':[16,29],'spin_ticks':spin['ticks_60hz'],'spin_ground_travel':[0,0],'spin_jump_height':0,'knife_release_tick':8,'knife_outward_ticks':12,'knife_hold_ticks':3,'knife_recall_tick':23,'knife_catch_tick':CATCH,'knife_launch':[132,90],'knife_farthest':[186,117],'knife_sprite':'rose_chain_knife.bmp','chain_sprite':'rose_chain_links.bmp','chain_attachment':'right hand to hilt ring; repeated links clipped at both ends','knife_afterimages':False,'combo_prefix_ticks':prefix,'body_palette':special['palette'],'status':'preview only; no ROM installation'},indent=2)+'\n')
    print('Special previews:',OUT)

if __name__=='__main__':main()
