#!/usr/bin/env python3
"""Build original RGBA pose atlases into anchored, fixed-palette GBA candidates.

No generation API or production installation is invoked. Manifest paths are
relative to the manifest file. Reference sprites under assets/ are rejected.
"""
from __future__ import annotations

import argparse
import base64
import io
import json
import math
import html
from pathlib import Path
import sys

from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "scripts"))
from gba_bmp import write_bmp4, snap555

SIZES = {(8,8),(16,16),(32,32),(64,64),(16,8),(32,8),(32,16),(64,32),(8,16),(8,32),(16,32),(32,64)}


def palette_colors(spec: dict) -> list[tuple[int, int, int]]:
    raw = [tuple(bytes.fromhex(c.lstrip("#"))) for c in spec["palette"]]
    if any(len(c) != 3 for c in raw):
        raise ValueError("Palette entries must be six-digit RGB hex colours")
    colors = [snap555(c) for c in raw]
    if len(colors) != 16 or len(set(colors[1:])) != 15:
        raise ValueError("Provide transparency plus exactly 15 distinct GBA-snapped opaque colours")
    return colors


def index_frame(image: Image.Image, palette: list, threshold: int) -> tuple[list[int], Image.Image]:
    cache = {}
    indices = []
    rgba = image.tobytes()
    for r, g, b, a in zip(rgba[0::4], rgba[1::4], rgba[2::4], rgba[3::4]):
        if a < threshold:
            indices.append(0)
            continue
        key = r, g, b
        if key not in cache:
            cache[key] = min(range(1, 16), key=lambda i:
                2*(r-palette[i][0])**2 + 4*(g-palette[i][1])**2 + (b-palette[i][2])**2)
        indices.append(cache[key])
    result = Image.new("RGBA", image.size)
    result.putdata([palette[i] + (255,) if i else (0,0,0,0) for i in indices])
    return indices, result


def encode_png(image: Image.Image) -> str:
    buf = io.BytesIO()
    image.save(buf, format="PNG")
    return base64.b64encode(buf.getvalue()).decode("ascii")


def save_motion_preview(frames: list[Image.Image], clips: dict, palette: list, out: Path) -> None:
    """Portable, looping motion review; derived poses, no JavaScript required."""
    selected = [(name, clip) for name, clip in clips.items()
                if name.split('_')[0] in ('idle', 'run', 'move', 'attack', 'charge', 'sweep', 'stagger', 'death', 'fall')][:8]
    if not selected:
        return
    fw, fh = frames[0].size
    cell_w, cell_h = fw*4+48, fh*4+48
    columns = min(2, len(selected))
    swatches = list(palette) + [(35,34,46), (224,224,224)]
    gif_palette = Image.new('P', (1,1))
    gif_palette.putpalette([v for color in swatches for v in color] + [0]*(768-len(swatches)*3))
    sequence = []
    for sample in range(90):
        board = Image.new('RGB', (cell_w*columns, cell_h*math.ceil(len(selected)/columns)), (35,34,46))
        draw = ImageDraw.Draw(board)
        for panel, (name, clip) in enumerate(selected):
            durations = clip['ticks_60hz']
            total = sum(durations)
            # Repeat one-shots for review, holding their final pose between plays.
            period = total if clip['loop'] else max(60, total+30)
            tick = sample*2 % period
            pose = len(durations)-1
            for index, duration in enumerate(durations):
                if tick < duration:
                    pose = index
                    break
                tick -= duration
            x, y = panel%columns*cell_w, panel//columns*cell_h
            draw.text((x+12,y+10), name.replace('_',' '), fill=(224,224,224))
            image = frames[clip['start']+pose].resize((fw*4,fh*4), Image.Resampling.NEAREST)
            board.paste(image, (x+24,y+30), image)
        sequence.append(board.quantize(palette=gif_palette, dither=Image.Dither.NONE))
    sequence[0].save(out/'motion.gif', save_all=True, append_images=sequence[1:],
                     duration=[30,30,40]*30, loop=0, optimize=False, disposal=2)


def build(manifest_path: Path, out: Path, strict: bool = False, spec_override: dict | None = None) -> dict:
    spec = spec_override if spec_override is not None else json.loads(manifest_path.read_text(encoding="utf-8"))
    fw, fh = spec["frame_size"]
    composite = spec.get('composite_tile')
    logical_composite = composite == [64,64] and (fw,fh) == (128,64)
    if (fw, fh) not in SIZES and not logical_composite:
        raise ValueError("Invalid GBA sprite frame size")
    palette = palette_colors(spec)
    source_path = (manifest_path.parent / spec["source"]).resolve()
    if source_path.is_relative_to(ROOT / "assets"):
        raise ValueError("Reference archive is for study only; use an original source under art/source/")
    with Image.open(source_path) as source:
        if source.mode != "RGBA" and not (source.mode == "P" and "transparency" in source.info):
            raise ValueError("Source must have transparency; export an RGBA PNG")
        source = source.convert("RGBA")
    if source.getchannel("A").getextrema()[0] == 255:
        raise ValueError("Source has no transparent pixels")
    cols, rows = spec["grid"]
    if cols <= 0 or rows <= 0 or cols > source.width or rows > source.height:
        raise ValueError("Grid must contain positive, nonempty cells")
    # Generators may return odd dimensions. Round boundaries, never resize the
    # whole atlas or accumulate truncation error from cell to cell.
    cw, ch = source.width / cols, source.height / rows
    row_edges = spec.get("source_row_edges")
    if row_edges is not None:
        if (len(row_edges) != rows+1 or row_edges[0] != 0 or row_edges[-1] != source.height or
                any(not isinstance(y,int) for y in row_edges) or
                any(a>=b for a,b in zip(row_edges,row_edges[1:]))):
            raise ValueError("source_row_edges must partition the source height into increasing rows")
    scale = float(spec.get("scale", min(fw/cw, fh/ch)))
    if not math.isfinite(scale) or scale <= 0:
        raise ValueError("scale must be finite and positive")
    method = spec.get("resample", "box")
    filters = {"box": Image.Resampling.BOX, "nearest": Image.Resampling.NEAREST, "lanczos": Image.Resampling.LANCZOS}
    if method not in filters:
        raise ValueError("resample must be box, nearest or lanczos")
    target = spec["target_anchor"]
    threshold = spec.get("alpha_threshold", 128)
    if not 1 <= threshold <= 255:
        raise ValueError("alpha_threshold must be in 1..255")
    frames, indices, clips, warnings, measurements = [], [], {}, [], []
    used_cells = set()
    for clip in spec["clips"]:
        name = clip["name"]
        cells = clip["cells"]
        durations = clip["ticks_60hz"]
        if name in clips or not cells or len(cells) != len(durations) or any(not isinstance(t, int) or t < 1 for t in durations):
            raise ValueError(f"{name}: unique clip name, nonempty cells, and one positive integer duration per pose required")
        start = len(frames)
        for n, cell in enumerate(cells):
            if not isinstance(cell, int) or not 0 <= cell < cols*rows:
                raise ValueError(f"{name}: cell {cell} outside atlas")
            used_cells.add(cell)
            col, row = cell % cols, cell // cols
            top = row_edges[row] if row_edges is not None else round(row*ch)
            bottom = row_edges[row+1] if row_edges is not None else round((row+1)*ch)
            pose = source.crop((round(col*cw),top,round((col+1)*cw),bottom))
            source_bbox = pose.getchannel("A").point(lambda a: 255 if a >= threshold else 0).getbbox()
            if source_bbox and (source_bbox[0] == 0 or source_bbox[1] == 0 or source_bbox[2] == pose.width or source_bbox[3] == pose.height):
                warnings.append(f"{name}[{n}] cell {cell}: artwork touches source cell boundary; inspect for cross-cell bleed")
            # Never recenter from bounding boxes: pose motion must survive conversion.
            anchor = clip.get("source_anchors", [spec["source_anchor"]]*len(cells))[n]
            if row_edges is not None:
                # Extraction boundaries can follow real blank gutters while the
                # authored pivot stays in the original nominal-grid coordinates.
                anchor = [anchor[0], (row*ch + anchor[1]*ch - top)/(bottom-top)]
            sw, sh = max(1, round(cw*scale)), max(1, round((bottom-top if row_edges is not None else ch)*scale))
            pose = pose.resize((sw,sh), filters[method])
            ox = round(target[0] - anchor[0]*sw)
            oy = round(target[1] - anchor[1]*sh)
            bbox = pose.getchannel("A").point(lambda a: 255 if a >= threshold else 0).getbbox()
            if bbox and (bbox[0]+ox < 0 or bbox[1]+oy < 0 or bbox[2]+ox > fw or bbox[3]+oy > fh):
                warnings.append(f"{name}[{n}] cell {cell}: opaque pixels clipped; increase canvas or adjust source anchor/scale")
            canvas = Image.new("RGBA", (fw,fh))
            canvas.alpha_composite(pose, (ox,oy))
            px, final = index_frame(canvas, palette, threshold)
            final_bbox = final.getbbox()
            if final_bbox is None:
                warnings.append(f"{name}[{n}] cell {cell}: empty frame")
            if frames and final.tobytes() == frames[-1].tobytes() and n > 0:
                warnings.append(f"{name}[{n}] cell {cell}: identical to previous pose after reduction")
            frames.append(final)
            indices.extend(px)
            measurements.append({"clip": name, "pose": n, "cell": cell, "bbox": final_bbox,
                                 "opaque_pixels": sum(i != 0 for i in px), "opaque_colors": len(set(px)-{0})})
        clips[name] = {"start": start, "count": len(cells), "ticks_60hz": durations,
                       "loop": bool(clip.get("loop", False)), "poses": clip.get("poses", []),
                       "events": clip.get("events", {}), "facing": clip.get("facing", "SE")}
    if not frames:
        raise ValueError("No frames")
    for cell in range(cols*rows):
        if cell not in used_cells:
            col, row = cell % cols, cell // cols
            area = source.crop((round(col*cw),round(row*ch),round((col+1)*cw),round((row+1)*ch))).getchannel("A")
            if area.point(lambda a: 255 if a >= threshold else 0).getbbox():
                warnings.append(f"unused cell {cell} contains artwork: check atlas layout")
    if strict and warnings:
        raise ValueError("Strict validation failed:\n" + "\n".join(warnings))
    out.mkdir(parents=True, exist_ok=True)
    name = spec["name"]
    if not name or any(c not in "abcdefghijklmnopqrstuvwxyz0123456789_" for c in name):
        raise ValueError("name must contain only lowercase ASCII letters, digits and underscores")
    write_bmp4(out / f"{name}.bmp", fw, fh*len(frames), indices, palette)
    (out / f"{name}.json").write_text(json.dumps({"type":"sprite", "width":fw, "height":fh, "bpp_mode":"bpp_4"}, indent=2)+"\n")
    strip = Image.new("RGBA", (fw, fh*len(frames)))
    for n, frame in enumerate(frames):
        strip.paste(frame, (0,n*fh))
    strip.save(out / f"{name}.png")
    report = {"name":name, "display_name":spec.get('display_name','Hero'), "source":str(source_path), "manifest":str(manifest_path.resolve()),
              "status":"candidate_needs_visual_review", "frame_size":[fw,fh], "anchor":target,
              "frames":len(frames), "raw_tile_bytes":fw*fh*len(frames)//2,
              "resample":method, "palette":palette, "clips":clips, "warnings":warnings, "measurements":measurements}
    (out / "animation.json").write_text(json.dumps(report, indent=2)+"\n", encoding="utf-8")
    board = Image.new("RGB", (8*fw*5, math.ceil(len(frames)/8)*(fh*5+24)+60), (35,34,46))
    draw = ImageDraw.Draw(board)
    draw.text((12,10), report['display_name'] + " / 5x nearest preview / shared palette", fill="white")
    for n, frame in enumerate(frames):
        x, y = n%8*fw*5, n//8*(fh*5+24)+50
        preview = frame.resize((fw*5,fh*5), Image.Resampling.NEAREST)
        board.paste(preview,(x,y),preview)
        draw.text((x+4,y+fh*5+2), str(n), fill="white")
    board.save(out / "contact.png")
    save_motion_preview(frames, clips, palette, out)
    # Butano's parser is the authority for the output container format.
    sys.path.insert(0, str(ROOT / "butano" / "butano" / "tools"))
    from bmp import BMP
    BMP(str(out / f"{name}.bmp"))
    payload = json.dumps({"image":"data:image/png;base64,"+encode_png(strip),"report":report})
    document = r'''<!doctype html><meta charset="utf-8"><title>Death of Fire - animation review</title>
<style>body{margin:32px;background:#191923;color:#eee;font:16px system-ui}canvas{image-rendering:pixelated;border:1px solid #666;display:block;margin:18px 0}button,select,input{margin:6px}pre{white-space:pre-wrap}label{display:inline-block}</style>
<h1>__DISPLAY_NAME__ motion and scale review</h1><p>Original candidate. Native viewport is 240 x 160. Check silhouettes, planted feet, attack anticipation and pose-to-pose volume.</p>
<select id="clip"></select><button id="play">Pause</button><label>Frame <input id="frame" type="range" min="0" value="0"></label><label>Zoom <select id="zoom"><option>1</option><option selected>4</option><option>6</option></select></label><label>Background <select id="bg"><option value="#36303c">Plum floor</option><option value="#9c8058">Sandstone</option><option value="#b04020">Lava</option><option value="#101018">Dark</option></select></label><label><input id="anchor" type="checkbox">Show ground pivot</label>
<noscript>This interactive preview needs JavaScript. Open it in a browser, or view motion.gif in this folder.</noscript>
<canvas id="view" width="240" height="160"></canvas><p id="label">Loading character...</p><pre id="warnings"></pre>
<script>const data=PAYLOAD;const report=data.report;const img=new Image();
const el=id=>document.getElementById(id), cv=el('view'),ctx=cv.getContext('2d');let running=true,index=0,elapsed=0,last=0;
for(const name of Object.keys(report.clips))el('clip').add(new Option(name,name));
const runClip=Object.keys(report.clips).find(name=>name.startsWith('run')||name.startsWith('move'));if(runClip)el('clip').value=runClip;
function current(){return report.clips[el('clip').value]}
function reset(){index=0;elapsed=0;last=0;running=true;el('play').textContent='Pause';el('frame').max=current().count-1;el('frame').value=0}
el('clip').onchange=reset;el('frame').oninput=()=>{index=+el('frame').value;elapsed=0;running=false;el('play').textContent='Play'};
el('play').onclick=()=>{running=!running;el('play').textContent=running?'Pause':'Play';if(running&&index===current().count-1){index=0;elapsed=0}};
el('warnings').textContent=report.warnings.length?'Validation findings:\n'+report.warnings.join('\n'):'No automatic validation findings. Visual review still required.';
function draw(t){const dt=last?Math.min(t-last,100):0;last=t;const c=current();if(running){elapsed+=dt;while(elapsed>=c.ticks_60hz[index]*1000/60){elapsed-=c.ticks_60hz[index]*1000/60;if(index+1<c.count)index++;else if(c.loop)index=0;else{running=false;el('play').textContent='Play';break}}}el('frame').value=index;
const z=+el('zoom').value;cv.style.width=240*z+'px';cv.style.height=160*z+'px';ctx.fillStyle=el('bg').value;ctx.fillRect(0,0,240,160);ctx.strokeStyle='#ffffff12';ctx.beginPath();for(let x=-160;x<400;x+=32){ctx.moveTo(x,0);ctx.lineTo(x+320,160);ctx.moveTo(x,0);ctx.lineTo(x-320,160)}ctx.stroke();
const [w,h]=report.frame_size,[ax,ay]=report.anchor;ctx.drawImage(img,0,(c.start+index)*h,w,h,120-ax,100-ay,w,h);if(el('anchor').checked){ctx.fillStyle='#ff6080';ctx.fillRect(118,100,5,1);ctx.fillRect(120,98,1,5)}el('label').textContent=el('clip').value+' / pose '+index+' / '+(c.poses[index]||'')+' / '+c.ticks_60hz[index]+' ticks at 60 Hz';requestAnimationFrame(draw)}reset();let started=false;function start(){if(!started){started=true;requestAnimationFrame(draw)}}img.onload=start;img.onerror=()=>{el('label').textContent='The embedded character image could not load. Open motion.gif for the animation preview.'};img.src=data.image;if(img.complete&&img.naturalWidth>0)start();
</script>'''.replace("PAYLOAD", payload.replace("</", "<\\/")).replace('__DISPLAY_NAME__',html.escape(report['display_name']))
    (out / "review.html").write_text(document, encoding="utf-8")
    print(f"{name}: {len(frames)} frames, {report['raw_tile_bytes']} raw tile bytes, {len(warnings)} findings -> {out}")
    for warning in warnings:
        print("  " + warning)
    return report


if __name__ == "__main__":
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("manifest", type=Path)
    ap.add_argument("--out", type=Path, default=ROOT / "build" / "hero-art")
    ap.add_argument("--strict", action="store_true", help="Fail before writing if any validation finding exists")
    ap.add_argument("--resample", choices=("box", "nearest", "lanczos"), help="Override manifest filter for comparisons")
    args = ap.parse_args()
    spec = json.loads(args.manifest.read_text(encoding="utf-8"))
    if args.resample:
        spec["resample"] = args.resample
    build(args.manifest, args.out, args.strict, spec)
