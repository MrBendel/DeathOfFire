"""Collision outlines for the run's painted rooms, and the data the game reads.

Each room is described by polygons traced over its 512x512 art (art pixels,
origin top-left):
  bounds  the playable area; outside it is wall
  floors  walkable areas (a point is floor if it is in any of them...)
  cuts    ...and in none of these: holes in the floor
  solids  walls inside the bounds (pillars, raised blocks); never dashable
Anything inside the bounds that is not floor and not solid is pit: you can
dash over it but not stand on it.

From these the script writes include/dof_room_shapes.h:
  * edges, in world units, between floor, pit and wall. Each edge has the
    open side on its left (its normal points into the open side). Ledges
    (floor | pit) are solid while walking, open while dashing; walls are
    always solid.
  * a bucket grid over the edges, so a mover only tests nearby ones.
  * a 128x128 tile grid (4 px a cell) of floor/pit/wall for point checks.

Usage:
  python scripts/room_shapes.py            write the header
  python scripts/room_shapes.py --preview  also draw build/collide/shapes_*.png
"""
import math
import sys
from pathlib import Path

from PIL import Image, ImageDraw

sys.path.insert(0, str(Path(__file__).resolve().parent))
import room_masks  # noqa: E402  (rooms/<room>.collision.png, where painted)

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "include" / "dof_room_shapes.h"
ART = ["arena", "arena_sandstone", "arena_sanctum", "arena_forest_ravine", "arena_forest_shrine", "arena_forest_river", "arena_forest_boss", "arena_forest_brook", "arena_forest_causeway", "arena_sandstone_chasm", "arena_ember_causeway", "arena_cavern_gorge", "arena_desert_boss", "arena_cavern_boss", "arena_marsh_mist", "arena_marsh_boss", "arena_frost_span", "arena_frost_boss"]

WALL, FLOOR, PIT = 0, 1, 2
GRID = 256           # tile grid cells a side
CELL = 512 // GRID   # art pixels a cell
BUCKET = 32          # world units a bucket side
REACH = 16           # largest mover radius a bucket must cover
PIECE = 6            # art pixels: edges are split this fine to classify them


def mirror_x(poly, axis):
    return [(axis * 2 - x, y) for x, y in reversed(poly)]


# --------------------------------------------------------------------- rooms

FOREST = {
    # Mossy stone borders frame a wide clearing with chamfered corners.
    "bounds": [(80, 18), (432, 18), (494, 80), (494, 432), (432, 494), (80, 494), (18, 432), (18, 80)],
    "floors": None,
    "cuts": [],
    "solids": [],
}

# Twin Bridges: two sunlit terraces joined by two arched bridges over chasms.
# Starting from Codex's traced 64-grid polygons (8 px units).
SANDSTONE = {
    "bounds": [(12, 12), (500, 12), (500, 500), (12, 500)],
    "floors": [
        [(x * 8, y * 8) for x, y in poly] for poly in (
            # upper-left terrace
            [(1, 1), (28, 1), (42, 8), (34, 14), (37, 16), (30, 20), (26, 17), (16, 23),
             (20, 27), (14, 31), (10, 35), (4, 37), (1, 35)],
            # upper-right bridge deck
            [(33, 14), (55, 24), (50, 28), (29, 18)],
            # lower-left bridge deck
            [(10, 30), (16, 31), (36, 43), (30, 48), (8, 35)],
            # lower-right terrace
            [(53, 24), (62, 22), (62, 62), (38, 62), (34, 57), (22, 49), (28, 45), (34, 44),
             (39, 43), (47, 36), (43, 33), (48, 28)],
        )
    ],
    "cuts": [],
    "solids": [],
}

# Sanctum Ring: an octagonal hall; four lava moats with low curbs around a
# central altar. Everything paved is walkable; the moats (curbs included)
# are pits.
_WEST_MOAT = [(26, 188), (82, 160), (170, 208), (118, 236), (118, 292), (166, 312), (88, 350), (26, 322)]
SANCTUM = {
    "bounds": [(144, 30), (368, 30), (482, 144), (482, 368), (368, 482), (144, 482), (30, 368), (30, 144)],
    "floors": None,
    "cuts": [
        [(196, 95), (324, 95), (396, 136), (318, 184), (200, 184), (124, 138)],      # north
        [(124, 378), (200, 332), (318, 332), (396, 380), (324, 421), (196, 421)],    # south
        _WEST_MOAT,
        mirror_x(_WEST_MOAT, 260),                                                  # east
    ],
    "solids": [],
}

# Mossy Ravine: two broad forest clearings split by a diagonal rocky brook
# (dashable pit!) crossed by two sturdy gnarled-root and flagstone bridges.
FOREST_RAVINE = {
    "bounds": [(64, 32), (430, 32), (484, 96), (484, 424), (420, 486), (86, 486), (26, 420), (26, 100)],
    "floors": [
        # Upper-left sunlit clearing
        [(26, 32), (440, 32), (440, 88), (350, 152), (242, 200), (144, 274), (26, 354)],
        # Lower-right sunlit clearing
        [(484, 154), (484, 486), (138, 486), (186, 404), (268, 344), (358, 256), (440, 186)],
        # Upper-right root & flagstone bridge (overlaps cleanly into both plateaus)
        [(220, 174), (308, 130), (434, 206), (354, 272)],
        # Lower-left root & flagstone bridge (overlaps cleanly into both plateaus)
        [(100, 274), (176, 236), (300, 326), (222, 386)],
    ],
    "cuts": [],
    "solids": [],
}

# Overgrown Shrine: wide octagonal mossy clearing with a central carved
# leaf-and-sun limestone diamond plaza and ruined woodland corners.
FOREST_SHRINE = {
    "bounds": [(108, 38), (404, 38), (476, 118), (476, 396), (400, 478), (112, 478), (36, 396), (36, 118)],
    "floors": None,
    "cuts": [],
    "solids": [],
}

# Riverbank Crossing: sunlit riverbanks split by a deep teal river &
# foaming rapids (dashable pit!) crossed by two weathered timber plank bridges.
FOREST_RIVER = {
    "bounds": [(56, 36), (434, 36), (484, 96), (484, 424), (420, 484), (90, 484), (28, 418), (28, 96)],
    "floors": [
        # Upper-left sunlit riverbank clearing
        [(28, 36), (414, 36), (344, 114), (272, 174), (176, 250), (28, 344)],
        # Lower-right sunlit riverbank clearing
        [(484, 168), (484, 484), (138, 484), (218, 392), (314, 326), (414, 240)],
        # Upper-right wooden plank footbridge
        [(226, 178), (286, 144), (436, 232), (378, 278)],
        # Lower-left wooden plank footbridge
        [(74, 304), (134, 268), (284, 360), (226, 404)],
    ],
    "cuts": [],
    "solids": [],
}

# Forest Boss Zone (Grove Ring): huge wide-open 2:1 isometric forest clearing
# framed by staggered diagonal mossy limestone ruin walls with an elliptical center ring.
FOREST_BOSS = {
    "bounds": [(174, 48), (338, 48), (484, 152), (484, 360), (324, 466), (188, 466), (28, 360), (28, 152)],
    "floors": None,
    "cuts": [],
    "solids": [],
}

# Brook Crossing: custom hand-painted 64x32 tilemap level (collision read from rooms/arena_forest_brook.collision.png)
FOREST_BROOK = {
    "bounds": [(60, 120), (452, 120), (452, 392), (60, 392)],
    "floors": None,
    "cuts": [],
    "solids": [],
}

FOREST_CAUSEWAY = {
    "bounds": [(60, 120), (964, 120), (964, 392), (60, 392)],
    "floors": None,
    "cuts": [],
    "solids": [],
}

SANDSTONE_CHASM = {
    "bounds": [(60, 120), (964, 120), (964, 392), (60, 392)],
    "floors": None,
    "cuts": [],
    "solids": [],
}

EMBER_CAUSEWAY = {
    "bounds": [(60, 120), (964, 120), (964, 392), (60, 392)],
    "floors": None,
    "cuts": [],
    "solids": [],
}

CAVERN_GORGE = {
    "bounds": [(60, 120), (964, 120), (964, 392), (60, 392)],
    "floors": None,
    "cuts": [],
    "solids": [],
}

DESERT_BOSS = {
    "bounds": [(60, 120), (452, 120), (452, 392), (60, 392)],
    "floors": None,
    "cuts": [],
    "solids": [],
}

CAVERN_BOSS = {
    "bounds": [(60, 120), (452, 120), (452, 392), (60, 392)],
    "floors": None,
    "cuts": [],
    "solids": [],
}

MARSH_MIST = {
    "bounds": [(60, 120), (964, 120), (964, 392), (60, 392)],
    "floors": None,
    "cuts": [],
    "solids": [],
}

MARSH_BOSS = {
    "bounds": [(60, 120), (452, 120), (452, 392), (60, 392)],
    "floors": None,
    "cuts": [],
    "solids": [],
}

FROST_SPAN = {
    "bounds": [(60, 120), (964, 120), (964, 392), (60, 392)],
    "floors": None,
    "cuts": [],
    "solids": [],
}

FROST_BOSS = {
    "bounds": [(60, 120), (452, 120), (452, 392), (60, 392)],
    "floors": None,
    "cuts": [],
    "solids": [],
}

ROOMS = [FOREST, SANDSTONE, SANCTUM, FOREST_RAVINE, FOREST_SHRINE, FOREST_RIVER, FOREST_BOSS, FOREST_BROOK, FOREST_CAUSEWAY, SANDSTONE_CHASM, EMBER_CAUSEWAY, CAVERN_GORGE, DESERT_BOSS, CAVERN_BOSS, MARSH_MIST, MARSH_BOSS, FROST_SPAN, FROST_BOSS]


# ------------------------------------------------------------------ geometry

def inside(x, y, poly):
    hit = False
    j = len(poly) - 1
    for i in range(len(poly)):
        xi, yi = poly[i]
        xj, yj = poly[j]
        if (yi > y) != (yj > y) and x < (xj - xi) * (y - yi) / (yj - yi) + xi:
            hit = not hit
        j = i
    return hit


def classify(room, x, y):
    if not inside(x, y, room["bounds"]) or any(inside(x, y, p) for p in room["solids"]):
        return WALL
    floors = room["floors"] or [room["bounds"]]
    if any(inside(x, y, p) for p in floors) and not any(inside(x, y, p) for p in room["cuts"]):
        return FLOOR
    return PIT


def to_world(px, py, w=512, h=512):
    # Art pixel -> world point. Inverse of project(): sx = wx - wy, sy = (wx + wy) / 2 + 8,
    # with the art centred on screen (0, 0).
    sx, sy = px - w / 2, py - h / 2
    total = (sy - 8) * 2
    return (total + sx) / 2, (total - sx) / 2


def polygons(room):
    yield room["bounds"]
    yield from room["floors"] or []
    yield from room["cuts"]
    yield from room["solids"]


def edges(room):
    """Edges between regions, as (ax, ay, bx, by, kind) in art pixels, open side on the left."""
    out = []
    for poly in polygons(room):
        for i in range(len(poly)):
            (ax, ay), (bx, by) = poly[i], poly[(i + 1) % len(poly)]
            length = math.hypot(bx - ax, by - ay)
            steps = max(1, math.ceil(length / PIECE))
            nx, ny = -(by - ay) / length, (bx - ax) / length   # left normal
            for s in range(steps):
                x0, y0 = ax + (bx - ax) * s / steps, ay + (by - ay) * s / steps
                x1, y1 = ax + (bx - ax) * (s + 1) / steps, ay + (by - ay) * (s + 1) / steps
                mx, my = (x0 + x1) / 2, (y0 + y1) / 2
                left = classify(room, mx + nx * 1.5, my + ny * 1.5)
                right = classify(room, mx - nx * 1.5, my - ny * 1.5)
                if left == right:
                    continue
                # Point the open side left: floor beats pit beats wall.
                rank = {FLOOR: 2, PIT: 1, WALL: 0}
                if rank[left] < rank[right]:
                    x0, y0, x1, y1 = x1, y1, x0, y0
                    left, right = right, left
                kind = "ledge" if (left, right) == (FLOOR, PIT) else "wall"
                out.append((x0, y0, x1, y1, kind))
    return merge(out)


def merge(pieces):
    """Joins collinear neighbouring pieces of the same kind back into longer edges."""
    merged = []
    for piece in pieces:
        if merged:
            ax, ay, bx, by, kind = merged[-1]
            cx, cy, dx, dy, k2 = piece
            cross = (bx - ax) * (dy - cy) - (by - ay) * (dx - cx)
            if k2 == kind and abs(cross) < 1e-3:
                if abs(bx - cx) < 1e-6 and abs(by - cy) < 1e-6:     # continues forwards
                    merged[-1] = (ax, ay, dx, dy, kind)
                    continue
                if abs(dx - ax) < 1e-6 and abs(dy - ay) < 1e-6:     # continues backwards
                    merged[-1] = (cx, cy, bx, by, kind)
                    continue
        merged.append(piece)
    return merged


def tile_grid(room):
    return [classify(room, (gx + 0.5) * CELL, (gy + 0.5) * CELL) for gy in range(GRID) for gx in range(GRID)]


# -------------------------------------------------------------------- output

def room_size(index):
    name = ART[index]
    if room_masks.has_mask(name):
        _grid, w, h = room_masks.load_sized(name)
        return w, h
    return 512, 512


def room_edges(index):
    """A room's edges in art pixels: from its painted mask when it has one,
    else from the outline polygons above."""
    name = ART[index]
    if room_masks.has_mask(name):
        grid, w, h = room_masks.load_sized(name)
        return room_masks.trace(grid, w, h)
    return edges(ROOMS[index])


def room_tiles(index):
    name = ART[index]
    if room_masks.has_mask(name):
        grid, w, h = room_masks.load_sized(name)
        return room_masks.tiles(grid, CELL, w, h)
    return tile_grid(ROOMS[index])


def packed(tiles):
    """Four 2-bit cells a byte, first cell in the low bits."""
    return [tiles[i] | tiles[i + 1] << 2 | tiles[i + 2] << 4 | tiles[i + 3] << 6 for i in range(0, len(tiles), 4)]


def world_edges(index):
    w, h = room_size(index)
    result = []
    for ax, ay, bx, by, kind in room_edges(index):
        wa, wb = to_world(ax, ay, w, h), to_world(bx, by, w, h)
        result.append((wa, wb, kind))
    return result


def buckets(world):
    xs = [p[0] for e in world for p in e[:2]]
    ys = [p[1] for e in world for p in e[:2]]
    x0 = math.floor((min(xs) - REACH) / BUCKET) * BUCKET
    y0 = math.floor((min(ys) - REACH) / BUCKET) * BUCKET
    cols = math.ceil((max(xs) + REACH - x0) / BUCKET)
    rows = math.ceil((max(ys) + REACH - y0) / BUCKET)
    cells = [[] for _ in range(cols * rows)]
    for index, ((ax, ay), (bx, by), _) in enumerate(world):
        lo_x, hi_x = min(ax, bx) - REACH, max(ax, bx) + REACH
        lo_y, hi_y = min(ay, by) - REACH, max(ay, by) + REACH
        for row in range(max(0, int((lo_y - y0) // BUCKET)), min(rows, int((hi_y - y0) // BUCKET) + 1)):
            for col in range(max(0, int((lo_x - x0) // BUCKET)), min(cols, int((hi_x - x0) // BUCKET) + 1)):
                # Keep only edges that really pass near this bucket.
                cx, cy = x0 + (col + 0.5) * BUCKET, y0 + (row + 0.5) * BUCKET
                if segment_distance(cx, cy, ax, ay, bx, by) <= BUCKET * 0.7072 + REACH:
                    cells[row * cols + col].append(index)
    return x0, y0, cols, rows, cells


def segment_distance(px, py, ax, ay, bx, by):
    dx, dy = bx - ax, by - ay
    length2 = dx * dx + dy * dy or 1
    t = max(0, min(1, ((px - ax) * dx + (py - ay) * dy) / length2))
    return math.hypot(px - ax - dx * t, py - ay - dy * t)


def fixed(v):
    return int(round(v * 4096))


def write_header():
    lines = [
        "#ifndef DOF_ROOM_SHAPES_H",
        "#define DOF_ROOM_SHAPES_H",
        "",
        "// Generated by scripts/room_shapes.py from the rooms' painted collision masks",
        "// (rooms/*.collision.png, see scripts/room_masks.py) or, for a room without",
        "// one yet, outline polygons traced over its art.",
        "// Do not edit by hand.",
        "",
        "#include <cstdint>",
        "",
        "namespace dof::room_shapes",
        "{",
        "    // An edge between floor, pit and wall or low solid, in world units (20.12 fixed point).",
        "    // The open side is on the left: (nx, ny) points into it. (ux, uy) is the",
        "    // unit direction from a to b and length its length.",
        "    struct edge",
        "    {",
        "        int32_t ax, ay, ux, uy, nx, ny, length;",
        "        bool ledge;     // floor | pit: solid while walking, open while dashing",
        "    };",
        "",
        "    struct room",
        "    {",
        "        const edge* edges;",
        "        int edge_count;",
        "        int bucket_x, bucket_y, bucket_cols, bucket_rows;   // world units, buckets",
        "        const uint16_t* bucket_start;   // bucket_cols * bucket_rows + 1 offsets",
        "        const uint16_t* bucket_edges;",
        "        const uint8_t* tiles;           // (map_w/cell_px) x (map_h/cell_px) cells, 2 bits each,",
        "                                        // four a byte, low bits first: 0 wall, 1 floor, 2 pit, 3 low",
        "        int map_w, map_h;               // art dimensions in pixels (512x512 or 1024x512 etc.)",
        "    };",
        "",
        f"    constexpr int grid = {GRID};",
        f"    constexpr int cell_px = {CELL};",
        f"    constexpr int bucket_size = {BUCKET};",
        f"    constexpr int max_radius = {REACH};",
        "",
    ]
    names = []
    for index, room in enumerate(ROOMS):
        world = world_edges(index)
        x0, y0, cols, rows, cells = buckets(world)
        name = ART[index]
        names.append(name)
        lines.append(f"    inline constexpr edge {name}_edges[] = {{")
        for (ax, ay), (bx, by), kind in world:
            length = math.hypot(bx - ax, by - ay)
            ux, uy = (bx - ax) / length, (by - ay) / length
            values = [fixed(ax), fixed(ay), fixed(ux), fixed(uy), fixed(-uy), fixed(ux), fixed(length)]
            lines.append("        { " + ", ".join(map(str, values)) + f", {'true' if kind == 'ledge' else 'false'} }},")
        lines.append("    };")
        starts, flat = [0], []
        for cell in cells:
            flat.extend(cell)
            starts.append(len(flat))
        lines.append(f"    inline constexpr uint16_t {name}_bucket_start[] = {{ {', '.join(map(str, starts))} }};")
        lines.append(f"    inline constexpr uint16_t {name}_bucket_edges[] = {{ {', '.join(map(str, flat or [0]))} }};")
        mw, mh = room_size(index)
        gw, gh = mw // CELL, mh // CELL
        tiles = packed(room_tiles(index))
        lines.append(f"    inline constexpr uint8_t {name}_tiles[] = {{")
        per_row = gw // 4
        for row in range(gh):
            lines.append("        " + ",".join(str(v) for v in tiles[row * per_row:(row + 1) * per_row]) + ",")
        lines.append("    };")
        lines.append("")
        room["_buckets"] = (x0, y0, cols, rows, mw, mh)
        print(f"{name} ({mw}x{mh}): {len(world)} edges, {cols}x{rows} buckets, "
              f"{max(len(c) for c in cells)} edges in the fullest bucket")

    lines.append("    inline constexpr room rooms[] = {")
    for index, name in enumerate(names):
        x0, y0, cols, rows, mw, mh = ROOMS[index]["_buckets"]
        lines.append(f"        {{ {name}_edges, int(sizeof({name}_edges) / sizeof(edge)), {x0}, {y0}, {cols}, {rows},")
        lines.append(f"          {name}_bucket_start, {name}_bucket_edges, {name}_tiles, {mw}, {mh} }},")
    lines += ["    };", "}", "", "#endif", ""]
    _write("\n".join(lines))


def _write(text):
    # Only when it changes, so make doesn't rebuild the game every time.
    if not OUT.exists() or OUT.read_text() != text:
        OUT.write_text(text, newline="\n")
        print("wrote", OUT)


def write_error(message):
    """Make the build fail with a mask problem (see scripts/merge_art.py)."""
    text = message.replace("\\", "/").replace('"', "'")
    _write(f'#error "room collision mask: {text}"\n')


COLORS = {WALL: (40, 110, 245, 90), FLOOR: (40, 220, 90, 30), PIT: (240, 40, 40, 90)}


def draw_grid(index, size):
    """The tile grid and edges as an overlay (ledges orange, walls cyan)."""
    room = ROOMS[index]
    overlay = Image.new("RGBA", size, (0, 0, 0, 0))
    draw = ImageDraw.Draw(overlay)
    tiles = tile_grid(room)
    for gy in range(GRID):
        for gx in range(GRID):
            draw.rectangle([gx * CELL, gy * CELL, gx * CELL + CELL - 1, gy * CELL + CELL - 1],
                           fill=COLORS[tiles[gy * GRID + gx]])
    for ax, ay, bx, by, kind in edges(room):
        draw.line([(ax, ay), (bx, by)], fill=(255, 150, 0, 255) if kind == "ledge" else (0, 255, 255, 255))
    return overlay


def preview():
    out = ROOT / "build" / "collide"
    out.mkdir(parents=True, exist_ok=True)
    for index, name in enumerate(ART):
        art = Image.open(ROOT / "graphics" / f"{name}.bmp").convert("RGBA")
        Image.alpha_composite(art, draw_grid(index, art.size)).convert("RGB").save(out / f"shapes_{name}.png")
    print("wrote previews to", out)


if __name__ == "__main__":
    write_header()
    if "--preview" in sys.argv:
        preview()
