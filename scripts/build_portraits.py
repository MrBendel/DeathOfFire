#!/usr/bin/env python3
"""Build multi-fidelity character portraits from painted masters.

Input : art/source/portraits/<name>/v001/portrait.png  (square bust on flat #FF00FF)
Output:
  art/source/portraits/<name>/out/<name>_256.png   hi-fi transparent PNG (docs / web / store art)
  art/source/portraits/<name>/out/<name>_128.png   hi-fi transparent PNG
  graphics/portrait_<name>_64.bmp/.json             GBA 4bpp 16-color, dialogue/profile portrait
  graphics/portrait_<name>_32.bmp/.json             GBA 4bpp 16-color, menu avatar / roster
  graphics/portrait_<name>_16.bmp/.json             GBA 4bpp 16-color, HUD / party icon
  build/portraits/portrait_sheet.png                review contact sheet

Each GBA size gets its own 15-color palette (index 0 = transparent magenta),
snapped to 5-bit GBA color, with a tighter crop as the size shrinks so faces
stay readable.
"""
import argparse
import json
import os

from PIL import Image, ImageDraw, ImageFilter

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, "art", "source", "portraits")
GFX = os.path.join(ROOT, "graphics")

CHARACTERS = ["sky", "sai", "rose", "wren", "tor", "bram", "pip", "vesper"]

# Crop windows (fractions of the master square: left, top, right, bottom).
# Smaller sizes zoom in toward the face so it survives the downscale.
CROPS = {
    256: (0.00, 0.00, 1.00, 1.00),
    128: (0.00, 0.00, 1.00, 1.00),
    64:  (0.06, 0.02, 0.94, 0.90),
    32:  (0.10, 0.02, 0.90, 0.82),
    16:  (0.15, 0.03, 0.85, 0.73),   # whole head + hair silhouette reads best at 16px
}
GBA_SIZES = (64, 32, 16)
KEY = (255, 0, 255)


def key_magenta(im):
    """Flat magenta background -> alpha (tolerant of slight anti-aliasing)."""
    im = im.convert("RGBA")
    px = im.load()
    w, h = im.size
    for y in range(h):
        for x in range(w):
            r, g, b, a = px[x, y]
            # magenta-ish: high red & blue, low green
            if r > 170 and b > 170 and g < 110 and abs(r - b) < 70:
                px[x, y] = (0, 0, 0, 0)
            elif r > 140 and b > 140 and g < 140 and (r + b) / 2 - g > 80:
                # fringe: soften and de-tint
                px[x, y] = (min(r, g + 60), g, min(b, g + 60), 110)
    return im


def crop_frac(im, frac):
    w, h = im.size
    l, t, r, b = frac
    box = (int(l * w), int(t * h), int(r * w), int(b * h))
    c = im.crop(box)
    s = max(c.size)
    sq = Image.new("RGBA", (s, s), (0, 0, 0, 0))
    sq.paste(c, ((s - c.width) // 2, (s - c.height) // 2))
    return sq


def premul_resize(im, size):
    """Alpha-correct downscale (avoids dark/magenta halos)."""
    r, g, b, a = im.split()
    rgb = Image.merge("RGB", (r, g, b))
    # premultiply
    black = Image.new("RGB", im.size, (0, 0, 0))
    pre = Image.composite(rgb, black, a)
    pre_s = pre.resize((size, size), Image.LANCZOS)
    a_s = a.resize((size, size), Image.LANCZOS)
    out = Image.new("RGBA", (size, size))
    pp, ap, op = pre_s.load(), a_s.load(), out.load()
    for y in range(size):
        for x in range(size):
            al = ap[x, y]
            if al <= 0:
                op[x, y] = (0, 0, 0, 0)
            else:
                cr, cg, cb = pp[x, y]
                op[x, y] = (min(255, cr * 255 // al), min(255, cg * 255 // al), min(255, cb * 255 // al), al)
    return out


def to_gba_indexed(im, colors=15, alpha_cut=110, sharpen=0):
    """RGBA -> 16-color P image: index 0 = #FF00FF transparent, 1..15 = 5-bit GBA colors."""
    rgba = im.copy()
    if sharpen:
        rgb = rgba.convert("RGB").filter(ImageFilter.UnsharpMask(radius=1, percent=sharpen, threshold=1))
        rgba = Image.merge("RGBA", (*rgb.split(), rgba.split()[3]))
    w, h = rgba.size
    px = rgba.load()
    opaque = []
    for y in range(h):
        for x in range(w):
            r, g, b, a = px[x, y]
            if a >= alpha_cut:
                opaque.append((r, g, b))
    strip = Image.new("RGB", (max(1, len(opaque)), 1))
    strip.putdata(opaque or [(0, 0, 0)])
    try:
        q = strip.quantize(colors=colors, method=Image.Quantize.LIBIMAGEQUANT, dither=Image.Dither.NONE)
    except Exception:
        q = strip.quantize(colors=colors, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE)
    qp = q.getpalette()[: colors * 3]
    pal = [KEY]
    for i in range(colors):
        r, g, b = qp[i * 3: i * 3 + 3]
        # snap to GBA 5-bit and back to 8-bit
        pal.append(tuple(((c >> 3) * 255) // 31 for c in (r, g, b)))
    while len(pal) < 16:
        pal.append((0, 0, 0))

    out = Image.new("P", (w, h), 0)
    flat = []
    for c in pal:
        flat.extend(c)
    out.putpalette(flat + [0] * (768 - len(flat)))
    op = out.load()
    for y in range(h):
        for x in range(w):
            r, g, b, a = px[x, y]
            if a < alpha_cut:
                continue
            best, bd = 1, 1 << 30
            for i in range(1, 16):
                pr, pg, pb = pal[i]
                d = (r - pr) ** 2 * 3 + (g - pg) ** 2 * 4 + (b - pb) ** 2 * 2
                if d < bd:
                    best, bd = i, d
            op[x, y] = best
    return out


def build(name, out_sheet_rows):
    master_path = os.path.join(SRC, name, "v001", "portrait.png")
    if not os.path.exists(master_path):
        print("  missing master:", master_path)
        return None
    master = key_magenta(Image.open(master_path))
    out_dir = os.path.join(SRC, name, "out")
    os.makedirs(out_dir, exist_ok=True)

    row = {"name": name, "master": master}
    for size in (256, 128):
        img = premul_resize(crop_frac(master, CROPS[size]), size)
        img.save(os.path.join(out_dir, f"{name}_{size}.png"))
        row[size] = img

    for size in GBA_SIZES:
        small = premul_resize(crop_frac(master, CROPS[size]), size)
        if size == 16:
            # Tiny icons need punchier values so eyes & hair edges survive
            from PIL import ImageEnhance
            a = small.split()[3]
            rgb = ImageEnhance.Contrast(small.convert("RGB")).enhance(1.25)
            rgb = ImageEnhance.Color(rgb).enhance(1.05)
            small = Image.merge("RGBA", (*rgb.split(), a))
        sharpen = {64: 40, 32: 60, 16: 110}[size]
        colors = {64: 15, 32: 15, 16: 11}[size]   # fewer colors at 16px = cleaner, less noisy pixel clusters
        ind = to_gba_indexed(small, colors=colors, sharpen=sharpen, alpha_cut={64: 110, 32: 100, 16: 100}[size])
        base = os.path.join(GFX, f"portrait_{name}_{size}")
        ind.save(base + ".bmp")
        with open(base + ".json", "w") as f:
            json.dump({"type": "sprite", "width": size, "height": size, "bpp_mode": "bpp_4"}, f, indent=4)
        ind.save(os.path.join(out_dir, f"{name}_{size}_gba.png"))
        row[size] = ind.convert("RGBA")
        # make index-0 transparent in preview
        px = row[size].load()
        ip = ind.load()
        for y in range(size):
            for x in range(size):
                if ip[x, y] == 0:
                    px[x, y] = (0, 0, 0, 0)
    out_sheet_rows.append(row)
    return row


def contact_sheet(rows, path):
    navy = (24, 40, 64, 255)
    cell = 140
    cols = [("Master", 128, 1), ("Hi-fi 128", 128, 1), ("GBA 64 (x2)", 64, 2),
            ("GBA 32 (x4)", 32, 4), ("GBA 16 (x8)", 16, 8), ("1:1 in game", None, 1)]
    W = 90 + cell * len(cols)
    H = 30 + cell * len(rows)
    sheet = Image.new("RGBA", (W, H), (12, 16, 26, 255))
    d = ImageDraw.Draw(sheet)
    for ci, (label, _, _) in enumerate(cols):
        d.text((90 + ci * cell + 6, 8), label, fill=(248, 224, 160, 255))
    for ri, row in enumerate(rows):
        y0 = 30 + ri * cell
        d.text((8, y0 + cell // 2 - 6), row["name"].capitalize(), fill=(240, 240, 248, 255))
        for ci, (label, size, scale) in enumerate(cols):
            x0 = 90 + ci * cell
            d.rectangle((x0 + 4, y0 + 4, x0 + cell - 4, y0 + cell - 4), fill=navy)
            if label == "Master":
                img = row["master"].resize((128, 128), Image.LANCZOS)
            elif size is None:
                # native pixels side by side: 64, 32, 16
                xx = x0 + 8
                for s in (64, 32, 16):
                    sheet.alpha_composite(row[s], (xx, y0 + (cell - s) // 2))
                    xx += s + 4
                continue
            else:
                img = row[size]
                if scale > 1:
                    img = img.resize((size * scale, size * scale), Image.NEAREST)
            sheet.alpha_composite(img, (x0 + (cell - img.width) // 2, y0 + (cell - img.height) // 2))
    sheet.save(path)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--sheet", default=os.path.join(ROOT, "build", "portraits", "portrait_sheet.png"))
    ap.add_argument("names", nargs="*", default=CHARACTERS)
    args = ap.parse_args()
    os.makedirs(os.path.dirname(args.sheet), exist_ok=True)
    rows = []
    for n in args.names:
        print("building", n)
        build(n, rows)
    if rows:
        contact_sheet(rows, args.sheet)
        print("sheet:", args.sheet)


if __name__ == "__main__":
    main()
