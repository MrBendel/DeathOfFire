#!/usr/bin/env python3
"""Room collision from painted masks: the single source of truth for where
you can walk, dash and fall.

Every painted room (graphics/<room>.bmp, 512x512) has a collision mask beside
it in rooms/ (or art/rooms/, which wins, for rooms whose art is private):

  rooms/<room>.collision.png   512x512, four flat colours, no blending:
      green  (0, 255, 0)   floor: walk here
      red    (255, 0, 0)   pit: dash over it, fall if you stop on it
      black  (0, 0, 0)     wall: never passable, stops thrown knives too
      blue   (0, 0, 255)   low solid: railings, fences, low rubble; blocks
                           walking and dashing, knives fly over it

How to paint it, in 2:1 isometric:
  * Paint where things meet the ground. A wall's top is drawn higher on
    screen than its foot: the floor ends at the foot. A tree trunk or pillar
    is solid at its base footprint only.
  * Low things the hero walks BEHIND (the near railing of a bridge, a fence
    or parapet on the camera side): paint their whole drawn height as low
    solid. The hero's feet then stop where the railing's top is drawn, so the
    hero sprite never overlaps it and never seems to stand on it.
  * Low things the hero walks in FRONT of (the far railing): paint only a
    thin strip at their foot; the hero is drawn over them, which is right.
  * Bridges: deck floor between the far railing's foot and the near
    railing's top; or a flat bridge with no railings, all floor.
  * Floor the hero can't reach (gaps in a forest canopy) should be wall;
    islands you can dash to across pit are fine.

scripts/room_shapes.py traces the masks into the edges, buckets and tile
grid the game reads (include/dof_room_shapes.h). It runs on every build
(from scripts/merge_art.py), and the build fails on a mask that is the wrong
size or painted with other colours. A room with no mask yet falls back to its
outline polygons in room_shapes.py.

  python scripts/room_masks.py --seed ROOM   write a mask from the room's old
                                             outline polygons, to start from
  python scripts/room_masks.py --preview     draw build/collide/mask_*.png
  python scripts/room_masks.py --check       report each room's floor regions
"""

from __future__ import annotations

import sys
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
SIZE = 512

WALL, FLOOR, PIT, LOW = 0, 1, 2, 3
COLOURS = {WALL: (0, 0, 0), FLOOR: (0, 255, 0), PIT: (255, 0, 0), LOW: (0, 0, 255)}
NAMES = {WALL: "wall", FLOOR: "floor", PIT: "pit", LOW: "low"}
OPEN = {FLOOR, PIT}
SIMPLIFY = 1.5          # art pixels an edge may stray from the painted boundary


class MaskError(Exception):
    pass


def mask_path(room: str, kind: str) -> Path | None:
    for folder in (ROOT / "art" / "rooms", ROOT / "rooms"):
        p = folder / f"{room}.{kind}.png"
        if p.is_file():
            return p
    return None


def has_mask(room: str) -> bool:
    return mask_path(room, "collision") is not None


def load_sized(room: str) -> tuple[list[int], int, int]:
    """The mask as (flat class list, width, height). Supports 512x512 and larger big-BG sizes (e.g. 1024x512)."""
    path = mask_path(room, "collision")
    if path is None:
        raise MaskError(f"{room}: no collision mask (rooms/{room}.collision.png)")
    im = Image.open(path).convert("RGB")
    w, h = im.size
    if w < 256 or h < 256 or (w % 256) != 0 or (h % 256) != 0:
        raise MaskError(f"{path.name}: is {w}x{h}, dimensions must be multiples of 256 (e.g. 512x512 or 1024x512)")
    lookup = {rgb: cls for cls, rgb in COLOURS.items()}
    grid, bad = [], {}
    for i, rgb in enumerate(im.getdata()):
        cls = lookup.get(rgb)
        if cls is None:
            bad.setdefault(rgb, (i % w, i // w))
            cls = WALL
        grid.append(cls)
    if bad:
        sample = ", ".join(f"{rgb} at {xy}" for rgb, xy in list(bad.items())[:4])
        raise MaskError(f"{path.name}: {len(bad)} colours that are not floor/pit/wall/low "
                        f"(paint with flat colours, no smoothing): {sample}")
    if not any(c == FLOOR for c in grid):
        raise MaskError(f"{path.name}: has no floor")
    return grid, w, h


def load(room: str) -> list[int]:
    """The mask as a flat list of classes, row by row."""
    grid, _w, _h = load_sized(room)
    return grid


# ------------------------------------------------------------------ tracing

def _side(a: int, b: int):
    """(kind, a_is_open) for a boundary between classes a and b, or None."""
    if a == b:
        return None
    a_open, b_open = a in OPEN, b in OPEN
    if not a_open and not b_open:
        return None
    if a_open and b_open:
        return ("ledge", a == FLOOR)     # floor is the open side of a ledge
    return ("wall", a_open)


def trace(grid: list[int], w: int = SIZE, h: int = SIZE) -> list[tuple[float, float, float, float, str]]:
    """Edges (ax, ay, bx, by, kind) in art pixels, open side on the left,
    simplified to within SIMPLIFY pixels of the painted boundary."""
    def at(x, y):
        if 0 <= x < w and 0 <= y < h:
            return grid[y * w + x]
        return WALL

    # Unit segments along pixel borders, oriented so the open side is on the
    # left (left normal of direction (dx, dy) is (-dy, dx), y down).
    nxt: dict[tuple, list] = {}
    count = 0
    for y in range(h + 1):
        for x in range(w + 1):
            here = at(x, y)
            # vertical border between (x-1, y) and (x, y)
            if y < h:
                s = _side(at(x - 1, y), here)
                if s:
                    kind, left_open = s
                    seg = ((x, y), (x, y + 1)) if left_open else ((x, y + 1), (x, y))
                    nxt.setdefault((seg[0], kind), []).append(seg[1])
                    count += 1
            # horizontal border between (x, y-1) and (x, y)
            if x < w:
                s = _side(at(x, y - 1), here)
                if s:
                    kind, up_open = s
                    seg = ((x + 1, y), (x, y)) if up_open else ((x, y), (x + 1, y))
                    nxt.setdefault((seg[0], kind), []).append(seg[1])
                    count += 1

    # Starts: points where a chain of this kind begins (no segment of the same
    # kind ends there). Everything else is a closed loop.
    ends: dict[tuple, int] = {}
    for (p, kind), targets in nxt.items():
        for q in targets:
            ends[(q, kind)] = ends.get((q, kind), 0) + 1

    chains = []

    def walk(start, kind):
        pts = [start]
        p = start
        prev_dir = None
        while (p, kind) in nxt and nxt[(p, kind)]:
            options = nxt[(p, kind)]
            if len(options) > 1 and prev_dir is not None:
                # At a pinch point turn left first, so loops stay separate.
                def turn(q):
                    d = (q[0] - p[0], q[1] - p[1])
                    cross = prev_dir[0] * d[1] - prev_dir[1] * d[0]
                    return 0 if cross < 0 else (1 if cross == 0 else 2)
                options.sort(key=turn)
            q = options.pop(0)
            if not options:
                del nxt[(p, kind)]
            prev_dir = (q[0] - p[0], q[1] - p[1])
            pts.append(q)
            p = q
            if p == start:
                break
        return pts

    for key in sorted(nxt, key=lambda k: (k[0][1], k[0][0])):
        p, kind = key
        if key in nxt and ends.get(key, 0) < len(nxt[key]):
            chains.append((walk(p, kind), kind))
    while nxt:
        (p, kind) = next(iter(nxt))
        chains.append((walk(p, kind), kind))

    out = []
    for pts, kind in chains:
        closed = pts[0] == pts[-1]
        if closed:
            # Start a loop at a corner so simplification keeps it.
            corner = max(range(len(pts) - 1), key=lambda i: (pts[i][1], -pts[i][0]))
            pts = pts[corner:-1] + pts[:corner + 1]
        simple = _simplify(pts, SIMPLIFY)
        for a, b in zip(simple, simple[1:]):
            out.append((a[0], a[1], b[0], b[1], kind))
    return out


def _simplify(pts, tol):
    """Douglas-Peucker; keeps the ends."""
    if len(pts) < 3:
        return pts
    keep = [False] * len(pts)
    keep[0] = keep[-1] = True
    stack = [(0, len(pts) - 1)]
    while stack:
        i, j = stack.pop()
        (ax, ay), (bx, by) = pts[i], pts[j]
        dx, dy = bx - ax, by - ay
        length = (dx * dx + dy * dy) ** 0.5
        best, at = -1.0, -1
        for k in range(i + 1, j):
            px, py = pts[k]
            if length == 0:
                d = ((px - ax) ** 2 + (py - ay) ** 2) ** 0.5
            else:
                d = abs(dx * (py - ay) - dy * (px - ax)) / length
            if d > best:
                best, at = d, k
        if best > tol:
            keep[at] = True
            stack += [(i, at), (at, j)]
    return [p for p, k in zip(pts, keep) if k]


def tiles(grid: list[int], cell: int, w: int = SIZE, h: int = SIZE) -> list[int]:
    """Class at the middle of each cell x cell block."""
    nx = w // cell
    ny = h // cell
    half = cell // 2
    return [grid[(gy * cell + half) * w + gx * cell + half] for gy in range(ny) for gx in range(nx)]


# ------------------------------------------------------------------- tools

def seed(room: str) -> Path:
    """Write rooms/<room>.collision.png from the room's old outline polygons."""
    from room_shapes import ART, ROOMS, classify
    poly = ROOMS[ART.index(room)]
    im = Image.new("RGB", (SIZE, SIZE))
    px = im.load()
    for y in range(SIZE):
        for x in range(SIZE):
            px[x, y] = COLOURS[classify(poly, x + 0.5, y + 0.5)]
    out = ROOT / "rooms" / f"{room}.collision.png"
    out.parent.mkdir(exist_ok=True)
    im.save(out)
    return out


def floor_regions(grid: list[int]) -> list[tuple[int, int, int]]:
    """Connected floor areas as (pixels, x, y), largest first. A room should
    have one main area; others are islands you can only dash to."""
    seen = bytearray(SIZE * SIZE)
    regions = []
    for start in range(SIZE * SIZE):
        if grid[start] != FLOOR or seen[start]:
            continue
        seen[start] = 1
        stack, count = [start], 0
        while stack:
            i = stack.pop()
            count += 1
            x, y = i % SIZE, i // SIZE
            for j, ok in ((i + 1, x < SIZE - 1), (i - 1, x > 0), (i + SIZE, y < SIZE - 1), (i - SIZE, y > 0)):
                if ok and not seen[j] and grid[j] == FLOOR:
                    seen[j] = 1
                    stack.append(j)
        regions.append((count, start % SIZE, start // SIZE))
    return sorted(regions, reverse=True)


OVERLAY = {WALL: (20, 40, 120, 150), FLOOR: (0, 0, 0, 0), PIT: (240, 40, 40, 110), LOW: (60, 140, 255, 170)}


def preview(room: str, art_dir: Path = ROOT / "graphics") -> Path:
    from PIL import ImageDraw
    art = Image.open(art_dir / f"{room}.bmp").convert("RGBA")
    grid = load(room)
    shade = Image.new("RGBA", art.size)
    shade.putdata([OVERLAY[c] for c in grid])
    out = Image.alpha_composite(art, shade)
    draw = ImageDraw.Draw(out)
    for ax, ay, bx, by, kind in trace(grid):
        draw.line([(ax, ay), (bx, by)], fill=(255, 170, 0, 255) if kind == "ledge" else (0, 255, 255, 255))
    path = ROOT / "build" / "collide" / f"mask_{room}.png"
    path.parent.mkdir(parents=True, exist_ok=True)
    out.convert("RGB").save(path)
    return path


if __name__ == "__main__":
    sys.path.insert(0, str(Path(__file__).resolve().parent))
    args = sys.argv[1:]
    if "--seed" in args:
        print("wrote", seed(args[args.index("--seed") + 1]))
    if "--check" in args:
        from room_shapes import ART
        for room in ART:
            if not has_mask(room):
                print(f"{room}: no mask yet (outline polygons)")
                continue
            regions = floor_regions(load(room))
            others = ", ".join(f"{n} px at {x},{y}" for n, x, y in regions[1:6])
            print(f"{room}: main floor {regions[0][0]} px" + (f"; islands: {others}" if others else ""))
    if "--preview" in args:
        from room_shapes import ART
        for room in ART:
            if has_mask(room):
                print("wrote", preview(room))
