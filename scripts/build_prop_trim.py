"""Cut the empty columns out of the tall prop art so it takes less sprite memory.

The GBA has 1024 sprite tiles. The colossal redwoods and sandstone columns
(prop_redwood, prop_pillar: three 64x64 frames stacked into a 192px prop)
are mostly transparent in the middle frame, where only the trunk shows. This
writes a narrow copy of that frame with the same pixels and the same palette
(Butano shares the palette, so it costs nothing):

    graphics/prop_redwood_trunk.bmp   32x64   prop_redwood frame 1, columns 16..47
    graphics/prop_pillar_trunk.bmp    32x64   prop_pillar frame 1, columns 16..47

That saves 32 tiles in every room with redwoods or columns. The source files
stay the art to edit; rerun this after changing them:

    python scripts/build_prop_trim.py          (npm run art:props)

It refuses to write a copy that would cut off opaque pixels.
"""
import json
import os
import sys

from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
GFX = os.path.join(ROOT, "graphics")


def load(name):
    im = Image.open(os.path.join(GFX, name + ".bmp"))
    if im.mode != "P":
        sys.exit(f"{name}.bmp is not an indexed bitmap")
    return im


def opaque_columns(im, box):
    x0, y0, x1, y1 = box
    px = im.load()
    return [x for x in range(x0, x1) if any(px[x, y] != 0 for y in range(y0, y1))]


def check_inside(im, frame_box, keep_x0, keep_x1, what):
    cols = opaque_columns(im, frame_box)
    if cols and (min(cols) < keep_x0 or max(cols) >= keep_x1):
        sys.exit(f"{what}: opaque pixels in columns {min(cols)}..{max(cols)}, "
                 f"outside {keep_x0}..{keep_x1 - 1}; widen the cut")


def new_like(src, w, h):
    im = Image.new("P", (w, h), 0)
    im.putpalette(src.getpalette())
    return im


def save(im, name, width, height):
    im.save(os.path.join(GFX, name + ".bmp"))
    with open(os.path.join(GFX, name + ".json"), "w", newline="\n") as f:
        json.dump({"type": "sprite", "width": width, "height": height, "bpp_mode": "bpp_4"}, f, indent=4)
        f.write("\n")


def trunk(name):
    src = load(name)
    frame = (0, 64, 64, 128)                      # frame 1: the middle of the stack
    check_inside(src, frame, 16, 48, f"{name} frame 1")
    out = new_like(src, 32, 64)
    out.paste(src.crop((16, 64, 48, 128)), (0, 0))
    save(out, name + "_trunk", 32, 64)


def main():
    trunk("prop_redwood")
    trunk("prop_pillar")
    print("wrote graphics/prop_redwood_trunk and graphics/prop_pillar_trunk")


if __name__ == "__main__":
    main()
