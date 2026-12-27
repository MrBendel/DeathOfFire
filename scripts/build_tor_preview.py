"""Original axe-warrior silhouette and grounded spin study; no ROM installation."""
import json,hashlib
from PIL import Image,ImageDraw
from hero_art_pipeline import ROOT,build,palette_colors
from build_wren_concept import native_frame

MANIFEST=ROOT/'docs/art/hero-tor.json'
OUT=ROOT/'build/hero-tor'

def main():
    spec=json.loads(MANIFEST.read_text());OUT.mkdir(parents=True,exist_ok=True)
    report=build(MANIFEST,OUT/'concept');atlas=Image.open(OUT/'concept/hero_tor_concept.png').convert('RGBA')
    poses=[atlas.crop((0,i*64,64,(i+1)*64)) for i in range(4)]
    figures=[]
    for label,name in [('SKY','hero_ash'),('SAI','hero_sai'),('ROSE','hero_rose'),('WREN','hero_wren')]:
        canvas=Image.new('RGBA',(64,64));canvas.alpha_composite(native_frame(name),(16,24));figures.append((label,canvas))
    figures.append(('TOR / AXE',poses[0]))
    board=Image.new('RGB',(960,230),(48,52,48));draw=ImageDraw.Draw(board)
    draw.text((12,9),'NATIVE SCALE / MATCHED FOOT ANCHORS / 3x NEAREST',fill=(248,240,216))
    for i,(label,pose) in enumerate(figures):
        draw.text((i*192+12,29),label,fill=(248,240,216))
        pose=pose.resize((192,192),Image.Resampling.NEAREST);board.paste(pose,(i*192,38),pose)
    board.save(OUT/'warrior-comparison.png')
    reports=[report]
    spin_source=ROOT/'art/source/hero_tor/v002-spin/spin.png'
    if spin_source.exists():
        image=Image.open(spin_source)
        spin_spec=dict(spec,name='hero_tor_spin',source='../../art/source/hero_tor/v002-spin/spin.png',
            grid=[3,2],scale=spec['scale']*615/(image.height/2),source_anchor=[.50,.93],
            clips=[dict(name='spin',cells=list(range(6)),ticks_60hz=[2,2,2,2,2,3],loop=False)])
        r=build(MANIFEST,OUT/'spin',spec_override=spin_spec);reports.append(r)
        strip=Image.open(OUT/'spin/hero_tor_spin.png').convert('RGBA')
        spin=[strip.crop((0,i*64,64,(i+1)*64)) for i in range(6)]
        bg=Image.open(ROOT/'graphics/arena_forest_brook.bmp').convert('RGBA').crop((440,176,680,336))
        frames=[]
        for tick in range(108):
            tile=poses[0]
            if 18<=tick<22:tile=poses[1]
            elif 22<=tick<35:
                age=tick-22;index=0
                for i,duration in enumerate([2,2,2,2,2,3]):
                    index=i
                    if age<duration:break
                    age-=duration
                tile=spin[index]
            scene=bg.copy();ImageDraw.Draw(scene).ellipse((50,103,70,109),fill=(30,36,32,255))
            scene.alpha_composite(tile,(28,53))
            frame=Image.new('RGB',(480,348),(40,43,42));ImageDraw.Draw(frame).text((10,9),'TOR / GROUNDED AXE SPIN STUDY',fill=(248,240,216))
            frame.paste(scene.convert('RGB').resize((480,320),Image.Resampling.NEAREST),(0,28));frames.append(frame)
        colors=list(dict.fromkeys(palette_colors(spec)+[(40,43,42),(248,240,216)]))
        bgp=bg.convert('RGB').quantize(colors=220).getpalette();colors+=list(dict.fromkeys(tuple(bgp[i:i+3]) for i in range(0,660,3)))
        fixed=Image.new('P',(1,1));flat=[c for rgb in colors for c in rgb];fixed.putpalette(flat+[0]*(768-len(flat)))
        frames=[f.quantize(palette=fixed,dither=Image.Dither.NONE) for f in frames]
        for name,mult in [('spin.gif',1),('spin-slow.gif',2)]:
            frames[0].save(OUT/name,save_all=True,append_images=frames[1:],duration=[d*mult for d in [20,10,20]*36],loop=0,disposal=2)
    (OUT/'review.json').write_text(json.dumps(dict(status='concept_and_spin_study_not_runtime',
        native_body_height_approx=28,study_canvas=[64,64],new_gameplay=False,
        findings={r['name']:r['warnings'] for r in reports}),indent=2)+'\n')
    for folder,name in [('v001-concept','concept.png'),('v002-spin','spin.png')]:
        p=ROOT/'art/source/hero_tor'/folder
        if (p/name).exists():
            (p/'provenance.json').write_text(json.dumps(dict(tool='built-in imagegen',source=name,
                sha256=hashlib.sha256((p/name).read_bytes()).hexdigest(),prompt='prompt.json',status='art study only'),indent=2)+'\n')
    assert not any('clipped' in w or 'empty frame' in w for r in reports for w in r['warnings'])
    print('Tor native study:',OUT)

if __name__=='__main__':main()
