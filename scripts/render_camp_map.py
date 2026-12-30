#!/usr/bin/env python3
"""Render full 512x256 overview maps of the Home Base (Camp) across tiers & skins.

Outputs PNG previews to the specified output directory (default: build/camp_maps/).
"""
import argparse
import json
import os
from PIL import Image, ImageDraw

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
GFX = os.path.join(ROOT, "graphics")

# Exact 4-skin 16-color GBA RGB555 palettes from src/dof_menus.cpp
SKIN_NAMES = ["Woodland", "Autumn", "Winter", "Volcanic"]
SKIN_PALETTES_555 = {
    1: [
        (0,0,0), (4,2,3), (6,3,3), (8,4,4), (10,5,4), (12,6,4), (14,7,4), (15,8,5),
        (17,9,5), (18,11,6), (19,12,6), (21,13,7), (22,15,8), (24,17,9), (25,19,11), (27,22,14),
    ],
    2: [
        (0,0,0), (2,3,6), (4,5,9), (5,7,11), (7,9,13), (8,11,15), (10,13,17), (12,15,19),
        (14,17,21), (16,19,23), (18,21,25), (20,23,26), (22,24,27), (24,26,28), (26,28,30), (29,30,31),
    ],
    3: [
        (0,0,0), (2,1,3), (3,2,4), (5,3,5), (6,4,6), (7,5,7), (8,6,8), (10,7,9),
        (11,8,10), (13,9,10), (15,10,10), (17,11,10), (19,12,10), (21,13,10), (24,15,10), (27,17,11),
    ],
}

# Exact 4 rearrangeable plot geometries from src/dof_menus.cpp
# (bld_x, bld_y, npc_x, npc_y, p1_x, p1_y, p2_x, p2_y, brz_x, brz_y, brl_x, brl_y)
CAMP_PLOTS = [
    (-116, -38,  -86, -12, -124,  -6,  -62, -20,  -56, -36, -148,  -8),  # 0: NW (Bram's Forge)
    ( 116, -38,   86, -12,  124,  -6,   62, -20,   56, -36,  148,  -8),  # 1: NE (Pip's Bazaar)
    (-116,  62,  -80,  64,  -56,  56, -144,  74,  -60,  78, -148,  56),  # 2: SW (Vesper's Sanctum)
    ( 116,  62,   80,  64,   56,  56,  144,  74,   60,  78,  148,  56),  # 3: SE (Warrior Lodge)
]

# Seated heroes around the campfire (sx, sy, sprite_name, flip_x)
HERO_SEATS = [
    (-30,  26, "camp_hero_sky",  False),
    ( 30,  26, "camp_hero_sai",  True),
    ( 26,  -4, "camp_hero_rose", True),
    (-30, -10, "camp_hero_wren", False),
    ( 58,  10, "camp_hero_tor",  True),
]


def load_sprite_frame(name, frame_idx=0, flip_x=False):
    bmp_path = os.path.join(GFX, f"{name}.bmp")
    json_path = os.path.join(GFX, f"{name}.json")
    im = Image.open(bmp_path)
    w, h = im.size
    fh = h
    if os.path.exists(json_path):
        with open(json_path, "r") as f:
            meta = json.load(f)
        if "height" in meta:
            fh = int(meta["height"])
    y0 = frame_idx * fh
    crop = im.crop((0, y0, w, y0 + fh))
    # Index 0 is GBA transparent key
    rgba = crop.convert("RGBA")
    idx_px = crop.load()
    out_px = rgba.load()
    for y in range(fh):
        for x in range(w):
            if idx_px[x, y] == 0:
                out_px[x, y] = (0, 0, 0, 0)
    if flip_x:
        rgba = rgba.transpose(Image.FLIP_LEFT_RIGHT)
    return rgba


def load_camp_bg(skin=0):
    bg = Image.open(os.path.join(GFX, "arena_camp.bmp")).copy()
    if skin in SKIN_PALETTES_555:
        pal = list(bg.getpalette())
        for i, (r5, g5, b5) in enumerate(SKIN_PALETTES_555[skin]):
            pal[i * 3 + 0] = min(255, (r5 * 255) // 31)
            pal[i * 3 + 1] = min(255, (g5 * 255) // 31)
            pal[i * 3 + 2] = min(255, (b5 * 255) // 31)
        bg.putpalette(pal)
    return bg.convert("RGBA")


def render_camp(tier=3, skin=0, layout=(0, 1, 2, 3), show_active_hero=True):
    """Render full 512x256 Home Base at given visual tier (0..3) and skin (0..3)."""
    canvas = load_camp_bg(skin)
    cx, cy = canvas.size[0] // 2, canvas.size[1] // 2  # (256, 128)

    # Collect (sort_y, z_bias, rgba_sprite, screen_x, screen_y)
    # Note: in GBA engine, project(camp_screen_to_world(sx, sy), lift) == (sx, sy - lift)
    sprites = []

    def place(name, frame, sx, sy, lift=13, flip_x=False, z_bias=0):
        spr = load_sprite_frame(name, frame, flip_x=flip_x)
        sprites.append((sy, z_bias, spr, sx, sy - lift))

    # Always-present Campfire, North Gate, starter barrel
    place("camp_fire", 0, 0, 14, lift=10)
    place("door_forest", 1, 0, -82, lift=24, z_bias=-2)
    place("destructibles", 0, -48, -14, lift=13)

    # Active hero standing south of campfire
    if show_active_hero:
        place("hero", 0, 0, 42, lift=14)

    has_vesper = (tier >= 1)
    has_bram = (tier >= 1)
    has_pip = (tier >= 2)
    has_kael = (tier >= 3)

    # 0. Bram's Card Forge
    if has_bram:
        bx, by, nx, ny, p1x, p1y, p2x, p2y, bzx, bzy, brlx, brly = CAMP_PLOTS[layout[0]]
        place("camp_npcs", 0, nx, ny, lift=13)
        place("camp_stations", 0, p1x, p1y, lift=13)
        if tier >= 2:
            place("camp_buildings", 0, bx, by, lift=28)
            place("camp_stations", 1, p2x, p2y, lift=13)
        if tier >= 3:
            place("destructibles", 0, brlx, brly, lift=13)
            place("props", 0, bzx, bzy, lift=14)

    # 1. Pip's Gem Bazaar
    if has_pip:
        bx, by, nx, ny, p1x, p1y, p2x, p2y, bzx, bzy, brlx, brly = CAMP_PLOTS[layout[1]]
        place("camp_npcs", 2, nx, ny, lift=13)
        place("camp_stations", 2, p1x, p1y, lift=13)
        if tier >= 2:
            place("camp_buildings", 1, bx, by, lift=28)
        if tier >= 3:
            place("destructibles", 0, brlx, brly, lift=13)
            place("props", 0, bzx, bzy, lift=14)

    # 2. Vesper's Ember Sanctum
    if has_vesper:
        bx, by, nx, ny, p1x, p1y, p2x, p2y, bzx, bzy, brlx, brly = CAMP_PLOTS[layout[2]]
        place("camp_npcs", 4, nx, ny, lift=13)
        place("camp_stations", 3, p1x, p1y, lift=13)
        if tier >= 2:
            place("camp_buildings", 2, bx, by, lift=28)
        if tier >= 3:
            place("props", 0, bzx, bzy, lift=14)

    # 3. Warrior's Sparring Lodge
    if has_kael:
        bx, by, nx, ny, p1x, p1y, p2x, p2y, bzx, bzy, brlx, brly = CAMP_PLOTS[layout[3]]
        place("camp_stations", 4, p1x, p1y, lift=13)
        if tier >= 2:
            place("camp_buildings", 3, bx, by, lift=28)
            place("camp_stations", 5, p2x, p2y, lift=13)
        if tier >= 3:
            place("props", 0, bzx, bzy, lift=14)

    # Growing campfire seating ring
    place("camp_seating", 0, -30, 12, lift=13)
    if tier >= 1:
        place("camp_seating", 1,  28, 10, lift=13)
        place("camp_seating", 1, -22, -4, lift=13)
    if tier >= 2:
        place("camp_seating", 2,  22, -4, lift=13)
        place("camp_seating", 2,  30, 26, lift=13)
    if tier >= 3:
        place("camp_seating", 3,   0, -10, lift=13)
        place("camp_seating", 2, -30,  26, lift=13, flip_x=True)

    # North Expedition Gate twin braziers at max tier
    if tier >= 3:
        place("props", 0, -46, -68, lift=14)
        place("props", 0,  46, -68, lift=14)

    # Seated playable warriors (skip Sky when active_hero is Sky standing south of fire)
    for idx, (hx, hy, hname, hflip) in enumerate(HERO_SEATS):
        if show_active_hero and idx == 0:
            continue
        place(hname, 0, hx, hy, lift=13, flip_x=hflip, z_bias=1)

    # Depth-sort top-to-bottom (higher sy draws on top)
    sprites.sort(key=lambda item: (item[0], item[1]))
    for _, _, spr, sx, sy in sprites:
        sw, sh = spr.size
        px = int(round(cx + sx - sw / 2))
        py = int(round(cy + sy - sh / 2))
        canvas.alpha_composite(spr, (px, py))

    return canvas


def label_strip(im, text):
    out = Image.new("RGBA", (im.width, im.height + 22), (18, 24, 38, 255))
    out.paste(im, (0, 22))
    draw = ImageDraw.Draw(out)
    draw.text((8, 5), text, fill=(248, 224, 160, 255))
    return out


def make_grid(images, cols=2, pad=8):
    w, h = images[0].size
    rows = (len(images) + cols - 1) // cols
    grid = Image.new("RGBA", (cols * w + (cols + 1) * pad, rows * h + (rows + 1) * pad), (10, 14, 22, 255))
    for i, im in enumerate(images):
        r, c = divmod(i, cols)
        grid.paste(im, (pad + c * (w + pad), pad + r * (h + pad)))
    return grid


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", default=os.path.join(ROOT, "build", "camp_maps"))
    args = ap.parse_args()
    os.makedirs(args.out, exist_ok=True)

    # 1. Full Grand Camp (2x upscale = 1024x512)
    full = render_camp(tier=3, skin=0)
    full_2x = full.resize((full.width * 2, full.height * 2), Image.NEAREST)
    full_2x.save(os.path.join(args.out, "camp_map_full_lv4.png"))

    # 2. All 4 Expansion Tiers (2x2 grid)
    tier_labels = [
        "Tier 1 (Lv 1): Starter Clearing - 1 Seat",
        "Tier 2 (Lv 2-3): Bram & Vesper Rescued - 3 Seats",
        "Tier 3 (Lv 4-6): Bespoke Buildings & Pip - 5 Seats",
        "Tier 4 (Lv 7-10): Grand Camp - All 4 Buildings, 7 Seats & Braziers",
    ]
    tiers = [label_strip(render_camp(tier=t, skin=0), tier_labels[t]) for t in range(4)]
    make_grid(tiers, cols=2).save(os.path.join(args.out, "camp_map_tiers.png"))

    # 3. All 4 Unlockable Camp Skins at Grand Camp (2x2 grid)
    skins = [label_strip(render_camp(tier=3, skin=s), f"Skin {s+1}: {SKIN_NAMES[s]}") for s in range(4)]
    make_grid(skins, cols=2).save(os.path.join(args.out, "camp_map_skins.png"))

    print("Saved camp maps to", args.out)


if __name__ == "__main__":
    main()
