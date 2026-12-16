#!/usr/bin/env python3
"""Inventory the private enemy archive and make a local animation study."""
import json
from pathlib import Path
from PIL import Image,ImageDraw

ROOT=Path(__file__).resolve().parents[1]
OUT=ROOT/'build/enemy-study'


def main():
    OUT.mkdir(parents=True,exist_ok=True)
    enemies=[]
    for path in sorted((ROOT/'assets/enemies').glob('*/metadata.json')):
        meta=json.loads(path.read_text(encoding='utf-8'))
        animations=[]
        for anim in meta['animations']:
            animations.append({'index':anim['anim_index'],'frames':anim['frame_count'],
                               'size':[anim['frame_width'],anim['frame_height']],
                               'anchor':anim['anchor'],'sequence_dur_frame':anim['sequence_dur_frame'],
                               'control_or_invalid_pairs':[p for p in anim['sequence_dur_frame']
                                   if p[0]>=128 or not 0<=p[1]<anim['frame_count']]})
        enemies.append({'folder':path.parent.name,'bpp':meta['bpp'],'animations':animations})
    summary={'enemy_sets':len(enemies),'animations':sum(len(e['animations'])for e in enemies),
             'stored_frames':sum(a['frames']for e in enemies for a in e['animations']),
             'note':'Battle pose sequences are not labeled locomotion/attack/death in metadata. Duration control codes are preserved, not interpreted as milliseconds.',
             'enemies':enemies}
    (OUT/'inventory.json').write_text(json.dumps(summary,indent=2)+'\n',encoding='utf-8')
    rows=[('000e_areab000',0),('0139_areab002',0),('0139_areab002',1),
          ('0186_areab046',0),('0186_areab046',1),('00b0_areab003',1)]
    board=Image.new('RGB',(1280,len(rows)*180+40),(32,32,43));draw=ImageDraw.Draw(board)
    draw.text((12,12),'PRIVATE REFERENCE - original animation indices, not production artwork',fill='white')
    for row,(folder,index) in enumerate(rows):
        base=ROOT/'assets/enemies'/folder
        meta=json.loads((base/'metadata.json').read_text())
        anim=next(a for a in meta['animations']if a['anim_index']==index)
        fw,fh=anim['frame_width'],anim['frame_height']
        picks=list(range(anim['frame_count'])) if anim['frame_count']<=8 else [round(i*(anim['frame_count']-1)/7)for i in range(8)]
        y=40+row*180
        draw.text((12,y),f'{folder} / anim {index:03} / {anim["frame_count"]} stored poses / {meta["bpp"]}bpp',fill='white')
        with Image.open(base/anim['file']) as source:
            source=source.convert('RGBA')
            for col,pick in enumerate(picks):
                pose=source.crop((pick*fw,0,(pick+1)*fw,fh))
                scale=min(2,140/fw,135/fh)
                pose=pose.resize((round(fw*scale),round(fh*scale)),Image.Resampling.NEAREST)
                board.paste(pose,(col*158+12,y+25),pose)
                draw.text((col*158+12,y+160),str(pick),fill='white')
    board.save(OUT/'reference-study.png')
    print(f"Enemy study: {summary['enemy_sets']} sets, {summary['animations']} animations, {summary['stored_frames']} stored frames -> {OUT}")


if __name__=='__main__':main()
