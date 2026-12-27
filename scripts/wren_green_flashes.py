"""Original green cuts, mirrored exactly and translated straight beside aim."""
import json
from PIL import Image
from hero_art_pipeline import ROOT,palette_colors,index_frame
from gba_bmp import write_bmp4

MANIFEST=ROOT/'docs/art/vfx-wren-green-flashes.json'
OUT=ROOT/'build/hero-wren-green-flashes'

def load_study(manifest=MANIFEST):
    spec=json.loads(manifest.read_text());palette=palette_colors(spec)
    source=Image.open(manifest.parent/spec['source']).convert('RGBA')
    output=ROOT/'build'/spec.get('output_directory','hero-wren-green-flashes')
    output.mkdir(parents=True,exist_ok=True)
    variants={};reports=[]
    cols,rows=spec['grid']
    for variant in spec['variants']:
        width,height=variant['frame_size'];frames=[];indices=[];counts=[]
        for cell in range(6):
            col,row=cell%cols,cell//cols
            tile=source.crop((round(col*source.width/cols),round(row*source.height/rows),
                round((col+1)*source.width/cols),round((row+1)*source.height/rows)))
            top,bottom=spec['source_y_window']
            tile=tile.crop((0,round(top*tile.height),tile.width,round(bottom*tile.height)))
            tile=tile.resize((width,height),Image.Resampling.BOX)
            px,native=index_frame(tile,palette,spec['alpha_threshold'])
            cutoff=round(width*spec['tail_clear_progress'][cell])
            if cell>=3:
                px=[0 if i%width<cutoff else value for i,value in enumerate(px)]
                native.putdata([palette[i]+(255,) if i else (0,0,0,0) for i in px])
            frames.append(native);indices+=px;counts.append(sum(i!=0 for i in px))
        assert all(counts),f'{variant["name"]}: every green flash phase must remain readable'
        order=variant.get('frame_order',range(6))
        frames=[frames[i] for i in order]
        counts=[counts[i] for i in order]
        indices=[palette.index(tuple(pixel[:3])) if pixel[3] else 0 for frame in frames for pixel in frame.get_flattened_data()]
        atlas=Image.new('RGBA',(width,height*6))
        for i,tile in enumerate(frames):atlas.alpha_composite(tile,(0,i*height))
        name='wren_green_'+variant['name'];atlas.save(output/(name+'.png'))
        write_bmp4(output/(name+'.bmp'),width,height*6,indices,palette)
        (output/(name+'.json')).write_text(json.dumps(dict(type='sprite',width=width,height=height,
            bpp_mode='bpp_4',tiles_compression='none',palette_compression='none'),indent=2)+'\n')
        variants[variant['name']]=dict(variant,frames=frames)
        reports.append(dict(name=name,size=[width,height],opaque_pixels=counts,ticks=variant['ticks_60hz'],
            shared_pair_tiles=width*height//64,raw_bytes=width*height*6//2))
    (output/'review.json').write_text(json.dumps(dict(status=spec['status'],effects=reports,
        motion='Both copies translate only along +X; no rotation or orbit.',
        symmetry='Lower copy is an exact vertical mirror across the shot axis, including integer-pixel placement.',
        instances=2,shared_graphics_per_pair=True,additional_fx_palette_banks=1),indent=2)+'\n')
    return dict(spec,variants=variants,palette=palette)

def pose_at(age,ticks):
    for index,duration in enumerate(ticks):
        if age<duration:return index
        age-=duration
    return len(ticks)-1

def pair_at(study,tick,releases):
    event=next((release for release in reversed(releases) if release['tick']<=tick),None)
    if not event:return None
    variant=study['variants']['fan' if event['volley']==3 else 'single']
    age=tick-event['tick']
    if age>=sum(variant['ticks_60hz']):return None
    tile=variant['frames'][pose_at(age,variant['ticks_60hz'])]
    x=study['origin'][0]+study['arrow_tip_offset']-variant['tip_anchor'][0]+age*variant.get('speed_pixels_per_tick',study['speed_pixels_per_tick'])
    upper_y=study['origin'][1]-variant['gap']-variant['tip_anchor'][1]
    # Reflection of each world pixel y about origin.y; the +1 adjustment for
    # even-size tiles avoids the common off-by-one asymmetry of a simple flip.
    lower_y=2*study['origin'][1]-(upper_y+tile.height-1)
    return tile,(x,upper_y),(x,lower_y)

def layer_at(study,tick,releases,size):
    result=Image.new('RGBA',size);pair=pair_at(study,tick,releases)
    if pair:
        tile,upper,lower=pair
        result.alpha_composite(tile,upper)
        result.alpha_composite(tile.transpose(Image.Transpose.FLIP_TOP_BOTTOM),lower)
    return result
