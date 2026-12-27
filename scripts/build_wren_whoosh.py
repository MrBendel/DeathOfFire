"""Reduce original wind masters and bake rear-to-front removal into4bpp frames."""
import json
from PIL import Image
from hero_art_pipeline import ROOT,palette_colors
from gba_bmp import write_bmp4

MANIFEST=ROOT/'docs/art/vfx-wren-whoosh.json'

def build_effects(manifest=MANIFEST):
    spec=json.loads(manifest.read_text())
    palette=palette_colors(json.loads((manifest.parent/spec['palette_from']).read_text()))
    out=ROOT/spec.get('output_dir','build/hero-wren-whoosh')
    out.mkdir(parents=True,exist_ok=True)
    result={};reports=[]
    for effect in spec['effects']:
        source=Image.open(manifest.parent/effect['source']).convert('RGBA')
        width,height=effect['frame_size'];cols,rows=spec['source_grid']
        frames=[];pixels=[];counts=[]
        for cell in range(6):
            col,row=cell%cols,cell//cols
            tile=source.crop((round(col*source.width/cols),round(row*source.height/rows),
                              round((col+1)*source.width/cols),round((row+1)*source.height/rows)))
            if 'source_y_window' in effect:
                top,bottom=effect['source_y_window']
                tile=tile.crop((0,round(top*tile.height),tile.width,round(bottom*tile.height)))
            tile=tile.resize((width,height),Image.Resampling.BOX)
            cutoff=round(effect['anchor'][0]+(width-effect['anchor'][0])*spec['tail_clear_progress'][cell])
            px=[]
            for i,(r,g,b,a) in enumerate(tile.getdata()):
                clear=cell>=3 and i%width<cutoff
                px.append(0 if clear or a<spec['alpha_threshold'] else min(spec['palette_roles'],key=lambda j:
                    2*(r-palette[j][0])**2+4*(g-palette[j][1])**2+(b-palette[j][2])**2))
            counts.append(sum(i!=0 for i in px));pixels+=px
            native=Image.new('RGBA',(width,height))
            native.putdata([palette[j]+(255,) if j else (0,0,0,0) for j in px])
            frames.append(native)
        if any(count==0 for count in counts[:3]):
            raise ValueError(f'{effect["name"]}: early snap/open/peak is empty; review original artwork')
        sheet=Image.new('RGBA',(width,height*6))
        for i,frame in enumerate(frames):sheet.alpha_composite(frame,(0,i*height))
        name='wren_wind_'+effect['name'];sheet.save(out/(name+'.png'))
        write_bmp4(out/(name+'.bmp'),width,height*6,pixels,palette)
        (out/(name+'.json')).write_text(json.dumps(dict(type='sprite',width=width,height=height,
            bpp_mode='bpp_4',tiles_compression='none',palette_compression='none'),indent=2)+'\n')
        result[effect['name']]=dict(effect,frames=frames,variant=spec.get('variant',''))
        reports.append(dict(name=name,frame_size=[width,height],ticks=effect['ticks_60hz'],opaque_pixels=counts,
                            resident_tiles=width*height//64,raw_tile_bytes=width*height*6//2))
    (out/'review.json').write_text(json.dumps(dict(status=spec['status'],palette_shared_with='Wren',
        erasure='baked tail-to-tip X cut; no whole-frame opacity fade',effects=reports),indent=2)+'\n')
    return result

if __name__=='__main__':
    build_effects();print('Original Wren wind effects:',ROOT/json.loads(MANIFEST.read_text()).get('output_dir','build/hero-wren-whoosh'))
