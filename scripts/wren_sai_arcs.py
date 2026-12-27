"""Reuse approved original Sai frames, without generating or repainting effects."""
import hashlib
import json
from PIL import Image
from hero_art_pipeline import ROOT

MANIFEST=ROOT/'docs/art/vfx-wren-sai-arcs.json'
OUT=ROOT/'build/hero-wren-sai-arcs'

def rgba_sheet(path):
    indexed=Image.open(path)
    palette=indexed.getpalette()
    result=Image.new('RGBA',indexed.size)
    result.putdata([tuple(palette[i*3:i*3+3])+(255,) if i else (0,0,0,0) for i in indexed.getdata()])
    return result

def load_study(releases):
    spec=json.loads(MANIFEST.read_text())
    paths=[(MANIFEST.parent/spec[key]).resolve() for key in ['back_source','front_source']]
    back,front=[rgba_sheet(path) for path in paths]
    raw_palette=Image.open(paths[0]).getpalette()
    palette=[tuple(raw_palette[i:i+3]) for i in range(0,48,3)]
    count=spec['side_frames'];width,height=spec['source_frame_size']
    assert back.size==front.size==(width,height*count*2)
    clips={}
    for side,offset in [('left',0),('right',count)]:
        frames=[]
        for index in range(count):
            box=(0,(offset+index)*height,width,(offset+index+1)*height)
            tile=Image.new('RGBA',(width,height*2))
            tile.alpha_composite(back.crop(box),(0,0))
            tile.alpha_composite(front.crop(box),(0,height))
            frames.append(tile)
        clips[side]=frames
    events=[]
    for release,side in zip(releases[:3],spec['single_sides']):
        events.append(dict(tick=release['tick'],side=side,volley=release['volley']))
    for event in spec['fan_events']:
        events.append(dict(tick=releases[3]['tick']+event['delay_ticks'],side=event['side'],volley=3))
    OUT.mkdir(parents=True,exist_ok=True)
    (OUT/'review.json').write_text(json.dumps(dict(status=spec['status'],events=events,
        center=spec['fixed_arc_center'],side_ticks=spec['side_ticks_60hz'],
        transform=spec['transform'],source_hashes=[dict(file=str(path.relative_to(ROOT)),
            sha256=hashlib.sha256(path.read_bytes()).hexdigest()) for path in paths],
        terminal_frames_transparent={side:frames[-1].getbbox() is None for side,frames in clips.items()},
        max_arc_layers=2,max_parts=4,max_effect_tiles=128,
        allocation_note='Same two64x32 halves per arc as Sai; estimate only for Wren, not a ROM integration test.'),indent=2)+'\n')
    return dict(spec,clips=clips,events=events,palette=palette)

def layer_at(study,tick,size):
    layer=Image.new('RGBA',size)
    durations=study['side_ticks_60hz'];center=study['fixed_arc_center']
    for side in ['left','right']:
        eligible=[e for e in study['events'] if e['side']==side and e['tick']<=tick]
        if not eligible:continue
        age=tick-eligible[-1]['tick']
        if age>=sum(durations):continue
        pose=0
        while age>=durations[pose]:age-=durations[pose];pose+=1
        layer.alpha_composite(study['clips'][side][pose],(center[0]-32,center[1]-32))
    return layer
