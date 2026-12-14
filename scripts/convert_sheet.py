#!/usr/bin/env python3
"""Turn a hand-drawn PNG sprite sheet into a Butano-ready 16-colour sprite.

Draw frames on a grid (any size, any colours, transparent background), then:

    python scripts/convert_sheet.py my_hero.png --cell 64x64 --size 32x32 --scale 0.5 --name hero

That reads the sheet left-to-right, top-to-bottom in 64x64 cells, shrinks each
cell to half size, centres it bottom-aligned in a 32x32 GBA sprite, reduces the
whole sheet to 15 colours + transparency, and writes art/graphics/hero.bmp and
hero.json. Use --frames to pick/reorder cells (e.g. --frames 0-4,9,12) so the
output matches the frame order in docs/ART_SPEC.md. The build picks files in
art/graphics/ over the stand-ins with the same name.

Needs Pillow (pip install pillow).
"""

from __future__ import annotations

import argparse
import json
import pathlib
import sys

from PIL import Image

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
from gba_bmp import snap555, write_bmp4  # noqa: E402

ROOT = pathlib.Path(__file__).resolve().parent.parent
GBA_SIZES = {(8, 8), (16, 16), (32, 32), (64, 64), (16, 8), (32, 8), (32, 16), (64, 32),
             (8, 16), (8, 32), (16, 32), (32, 64)}


def size_arg(text: str) -> tuple[int, int]:
    w, h = text.lower().split("x")
    return int(w), int(h)


def frames_arg(text: str) -> list[int]:
    out: list[int] = []
    for part in text.split(","):
        if "-" in part:
            a, b = part.split("-")
            out += list(range(int(a), int(b) + 1))
        else:
            out.append(int(part))
    return out


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("sheet", type=pathlib.Path)
    ap.add_argument("--cell", type=size_arg, required=True, help="source cell size on your sheet, e.g. 64x64")
    ap.add_argument("--size", type=size_arg, required=True, help="GBA sprite size, e.g. 32x32")
    ap.add_argument("--scale", type=float, default=1.0, help="shrink factor applied to each cell (nearest neighbour)")
    ap.add_argument("--frames", type=frames_arg, help="cells to keep, in output order, e.g. 0-4,9")
    ap.add_argument("--align", choices=("bottom", "center"), default="bottom")
    ap.add_argument("--name", required=True, help="output name; must match the game's sprite name")
    ap.add_argument("--out", type=pathlib.Path, default=ROOT / "art" / "graphics")
    args = ap.parse_args()

    if args.size not in GBA_SIZES:
        ap.error(f"{args.size[0]}x{args.size[1]} is not a GBA sprite size: {sorted(GBA_SIZES)}")

    sheet = Image.open(args.sheet).convert("RGBA")
    cw, ch = args.cell
    cols, rows = sheet.width // cw, sheet.height // ch
    cells = [sheet.crop((c * cw, r * ch, (c + 1) * cw, (r + 1) * ch)) for r in range(rows) for c in range(cols)]
    picks = args.frames if args.frames is not None else list(range(len(cells)))

    tw, th = args.size
    frames = []
    for i in picks:
        cell = cells[i]
        if args.scale != 1.0:
            cell = cell.resize((max(1, round(cw * args.scale)), max(1, round(ch * args.scale))), Image.NEAREST)
        box = cell.getbbox()
        canvas = Image.new("RGBA", (tw, th), (0, 0, 0, 0))
        if box:
            art = cell.crop(box)
            if art.width > tw or art.height > th:
                print(f"warning: cell {i} is {art.width}x{art.height} after scaling, cropped to {tw}x{th}")
            x = (tw - art.width) // 2
            y = th - art.height - 1 if args.align == "bottom" else (th - art.height) // 2
            canvas.alpha_composite(art, (max(x, 0), max(y, 0)))
        frames.append(canvas)

    strip = Image.new("RGBA", (tw, th * len(frames)), (0, 0, 0, 0))
    for n, f in enumerate(frames):
        strip.alpha_composite(f, (0, n * th))

    # Reduce the opaque pixels of the whole strip to 15 colours; index 0 is transparent.
    alpha = strip.getchannel("A")
    rgb = strip.convert("RGB")
    opaque = Image.new("RGB", strip.size, (0, 0, 0))
    opaque.paste(rgb, mask=alpha.point(lambda a: 255 if a >= 128 else 0))
    quant = opaque.quantize(colors=15, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE)
    qpal = quant.getpalette()[:45]
    palette = [(255, 0, 255)] + [snap555(tuple(qpal[i:i + 3])) for i in range(0, len(qpal), 3)]
    qpx = list(quant.tobytes())
    apx = list(alpha.tobytes())
    pixels = [0 if a < 128 else q + 1 for q, a in zip(qpx, apx)]

    args.out.mkdir(parents=True, exist_ok=True)
    write_bmp4(args.out / f"{args.name}.bmp", tw, th * len(frames), pixels, palette)
    meta = {"type": "sprite", "height": th, "bpp_mode": "bpp_4"}
    if tw != th:
        meta["width"] = tw
    (args.out / f"{args.name}.json").write_text(json.dumps(meta, indent=4) + "\n")
    print(f"wrote {args.out / (args.name + '.bmp')}: {len(frames)} frames of {tw}x{th}, {len(palette)} colours")


if __name__ == "__main__":
    main()
