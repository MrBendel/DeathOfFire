"""Convert original knight animations and assemble a portable native-art study.

Writes build/ only. This does not install graphics or add an enemy to the ROM.
"""
import json
from PIL import Image, ImageDraw
from hero_art_pipeline import ROOT, build, index_frame
from gba_bmp import write_bmp4

MANIFEST=ROOT/'docs/art/sir-scrape-animation.json'
OUT=ROOT/'build/sir-scrape'


def pose_at(tick,timing):
    for frame,duration in enumerate(timing):
        if tick<duration:return frame
        tick-=duration
    return len(timing)-1


def main():
    spec=json.loads(MANIFEST.read_text());OUT.mkdir(parents=True,exist_ok=True)
    reports,clips=[],[]
    for clip in spec['clips']:
        source=Image.open(MANIFEST.parent/clip['source'])
        cw,ch=source.width/clip['grid'][0],source.height/clip['grid'][1]
        override=dict(spec,name='sir_scrape_'+clip['name'],source=clip['source'],grid=clip['grid'],
                      scale=.75*min(64/cw,64/ch),source_anchor=clip.get('source_anchor',spec['source_anchor']),clips=[clip])
        report=build(MANIFEST,OUT/clip['name'],spec_override=override)
        reports.append(report)
        strip=Image.open(OUT/clip['name']/(report['name']+'.png')).convert('RGBA')
        frames=[strip.crop((0,i*64,64,(i+1)*64)) for i in range(report['frames'])]
        clips.append(frames)
    palette=reports[0]['palette']
    assert all(r['palette']==palette for r in reports)
    all_frames=[f for frames in clips for f in frames]
    atlas=Image.new('RGBA',(64,64*len(all_frames)))
    for i,frame in enumerate(all_frames):atlas.alpha_composite(frame,(0,i*64))
    atlas.save(OUT/'sir_scrape_candidate.png')
    pixels,_=index_frame(atlas,palette,128)
    write_bmp4(OUT/'sir_scrape_candidate.bmp',64,atlas.height,pixels,palette)
    (OUT/'sir_scrape_candidate.json').write_text(json.dumps(dict(type='sprite',width=64,height=64,bpp_mode='bpp_4'),indent=2)+'\n')
    labels=['DRAGGING','AIM / SLAM / DRAG','DEFEAT']
    sequence=[]
    for tick in range(0,180,2):
        board=Image.new('RGB',(624,248),(76,78,64));draw=ImageDraw.Draw(board)
        draw.text((12,8),'SIR SCRAPE / NATIVE ART STUDY',fill=(240,224,184))
        for column,(frames,clip) in enumerate(zip(clips,spec['clips'])):
            x=column*208
            draw.text((x+10,30),labels[column],fill=(240,224,184))
            duration=sum(clip['ticks_60hz'])
            # One-shots play once across the entire study. Restarting attack
            # before the GIF wraps creates a false second sword drop on reset.
            t=tick%duration if clip['loop'] else tick
            if column==1 and t>=duration:
                drag=spec['clips'][0]
                frame=pose_at((t-duration)%sum(drag['ticks_60hz']),drag['ticks_60hz'])
                # After the forward slam he steps away, pulling the blade
                # behind him in its existing ground-facing direction.
                tile=clips[0][frame].transpose(Image.Transpose.FLIP_LEFT_RIGHT)
            else:
                frame=pose_at(t,clip['ticks_60hz'])
                tile=frames[frame]
            tile=tile.resize((192,192),Image.Resampling.NEAREST)
            # Telegraph is UI-only in this study; no hitbox/gameplay is simulated.
            if column==1 and t<48:
                color=(224,184,104) if t<28 else (232,120,104)
                cx,cy=x+8+53*3,48+55*3
                draw.ellipse((cx-15,cy-6,cx+15,cy+6),outline=color,width=2)
                draw.line((cx-21,cy,cx-12,cy),fill=color,width=2)
                draw.line((cx+12,cy,cx+21,cy),fill=color,width=2)
            board.paste(tile,(x+8,48),tile)
        sequence.append(board)
    preview=OUT/spec.get('preview_name','animation-study.gif')
    sequence[0].save(preview,save_all=True,append_images=sequence[1:],
                     duration=[30,30,40]*30,loop=0,disposal=2)
    if preview.name!='animation-study.gif':
        (OUT/'animation-study.gif').write_bytes(preview.read_bytes())
    warnings=[]
    for clip,report in zip(spec['clips'],reports):
        omitted=set(clip.get('omitted_source_cells',[]))
        expected=[w for w in report['warnings'] if any(w.startswith(f'unused cell {cell} contains artwork:') for cell in omitted)]
        warnings.append(dict(clip=clip['name'],warnings=[w for w in report['warnings'] if w not in expected],
                             intentional_omitted_source_findings=expected))
    (OUT/'review.json').write_text(json.dumps(dict(status='animation_candidate_not_runtime',
        frames=len(all_frames),frame_size=[64,64],live_frame_tiles=64,
        raw_tile_bytes=64*64*len(all_frames)//2,warnings=warnings),indent=2)+'\n')
    print(json.dumps(warnings,indent=2))
    print('Native knight animation preview:',preview)


if __name__=='__main__':main()
