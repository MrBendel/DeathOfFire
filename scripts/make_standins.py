#!/usr/bin/env python3
"""Generate Death of Fire's original stand-in art and sound effects.

Everything here is drawn procedurally, so the game builds and runs before any
hand-drawn art exists. Each output matches the layout in docs/ART_SPEC.md:
replace a file in art/graphics/ with the same name and layout and the build
uses yours instead (see scripts/merge_art.py).

    python scripts/make_standins.py
"""

from __future__ import annotations

import math
import pathlib
import random
import struct
import sys
import wave

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
from gba_bmp import write_bmp4  # noqa: E402

ROOT = pathlib.Path(__file__).resolve().parent.parent
GFX = ROOT / "graphics"
AUDIO = ROOT / "audio"
PREVIEW = ROOT / "docs" / "standins_preview.png"

# ---------------------------------------------------------------- palettes --
# One shared 16-colour sprite palette (index 0 = transparent).
T, OUT, CLK_D, CLK, CLK_L, SKN_D, SKN, EMB_D, EMB, EMB_L, HOT, BONE, STL, STL_L, ASH, ASH_D = range(16)
SPRITE_PAL = [
    (255, 0, 255), (20, 12, 24), (44, 28, 56), (76, 44, 92),
    (116, 72, 132), (144, 88, 72), (220, 160, 120), (160, 40, 24),
    (232, 104, 32), (248, 192, 64), (248, 244, 216), (204, 192, 168),
    (120, 128, 152), (196, 204, 224), (92, 88, 100), (52, 50, 60),
]

BG_PAL = [
    (8, 4, 8), (24, 16, 20), (48, 36, 40), (80, 64, 64),
    (112, 92, 84), (36, 32, 40), (60, 54, 62), (78, 72, 80),
    (96, 90, 96), (112, 36, 24), (200, 72, 24), (248, 160, 48),
    (64, 26, 22), (44, 38, 46), (28, 24, 30), (248, 232, 176),
]


# ------------------------------------------------------------------ canvas --
class Canvas:
    def __init__(self, w: int, h: int, fill: int = T):
        self.w, self.h = w, h
        self.px = [fill] * (w * h)

    def get(self, x: int, y: int) -> int:
        if 0 <= x < self.w and 0 <= y < self.h:
            return self.px[y * self.w + x]
        return T

    def set(self, x: float, y: float, c: int) -> None:
        x, y = int(round(x)), int(round(y))
        if 0 <= x < self.w and 0 <= y < self.h:
            self.px[y * self.w + x] = c

    def rect(self, x0: int, y0: int, x1: int, y1: int, c: int) -> None:
        for y in range(y0, y1 + 1):
            for x in range(x0, x1 + 1):
                self.set(x, y, c)

    def ellipse(self, cx: float, cy: float, rx: float, ry: float, c: int, shade: tuple | None = None) -> None:
        """Filled ellipse. shade=(light, dark) adds a top-left light / bottom-right dark rim."""
        for y in range(int(cy - ry) - 1, int(cy + ry) + 2):
            for x in range(int(cx - rx) - 1, int(cx + rx) + 2):
                dx, dy = (x - cx) / max(rx, 0.5), (y - cy) / max(ry, 0.5)
                d = dx * dx + dy * dy
                if d <= 1.0:
                    col = c
                    if shade:
                        if d > 0.45 and dx + dy < -0.5:
                            col = shade[0]
                        elif d > 0.45 and dx + dy > 0.5:
                            col = shade[1]
                    self.set(x, y, col)

    def line(self, x0: float, y0: float, x1: float, y1: float, c: int) -> None:
        n = int(max(abs(x1 - x0), abs(y1 - y0))) + 1
        for i in range(n + 1):
            t = i / n
            self.set(x0 + (x1 - x0) * t, y0 + (y1 - y0) * t, c)

    def poly(self, pts: list, c: int) -> None:
        ys = [p[1] for p in pts]
        for y in range(int(min(ys)), int(max(ys)) + 1):
            xs = []
            for i in range(len(pts)):
                (xa, ya), (xb, yb) = pts[i], pts[(i + 1) % len(pts)]
                if (ya <= y < yb) or (yb <= y < ya):
                    xs.append(xa + (y - ya) * (xb - xa) / (yb - ya))
            xs.sort()
            for i in range(0, len(xs) - 1, 2):
                for x in range(int(round(xs[i])), int(round(xs[i + 1])) + 1):
                    self.set(x, y, c)

    def outline(self, colour: int = OUT) -> None:
        src = list(self.px)
        for y in range(self.h):
            for x in range(self.w):
                if src[y * self.w + x] != T:
                    continue
                for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                    nx, ny = x + dx, y + dy
                    if 0 <= nx < self.w and 0 <= ny < self.h and src[ny * self.w + nx] not in (T, colour):
                        self.px[y * self.w + x] = colour
                        break

    def silhouette(self, colour: int) -> "Canvas":
        out = Canvas(self.w, self.h)
        out.px = [T if p == T else colour for p in self.px]
        return out

    def flipped(self) -> "Canvas":
        out = Canvas(self.w, self.h)
        for y in range(self.h):
            for x in range(self.w):
                out.px[y * self.w + x] = self.px[y * self.w + (self.w - 1 - x)]
        return out


def stack(frames: list[Canvas]) -> Canvas:
    """Butano sprite sheets are frames stacked vertically."""
    w, h = frames[0].w, frames[0].h
    out = Canvas(w, h * len(frames))
    for i, f in enumerate(frames):
        out.px[i * w * h:(i + 1) * w * h] = f.px
    return out


def save_sprite(name: str, frames: list[Canvas], extra_json: str = "") -> Canvas:
    sheet = stack(frames)
    write_bmp4(GFX / f"{name}.bmp", sheet.w, sheet.h, sheet.px, SPRITE_PAL)
    (GFX / f"{name}.json").write_text(
        '{\n    "type": "sprite",\n    "height": %d,\n    "bpp_mode": "bpp_4"%s\n}\n' % (frames[0].h, extra_json)
    )
    return sheet


# -------------------------------------------------------------------- hero --
# 32x32 frames, feet at y=29. Directions S, SE, E, NE, N (W-facing = flipped).
DIRS = ["s", "se", "e", "ne", "n"]
WALK = [(0, 0, 0), (-1, 1, 1), (0, 0, 0), (1, -1, 1)]  # (left leg dy, right leg dy, body bob)


def draw_flame(c: Canvas, cx: float, top: float, phase: int, size: float = 1.0) -> None:
    sway = [0, 1, 0, -1][phase % 4]
    c.poly([(cx - 3 * size, top + 6 * size), (cx + sway, top - phase % 2), (cx + 3 * size, top + 6 * size)], EMB)
    c.poly([(cx - 2 * size, top + 6 * size), (cx + sway * 0.5, top + 2 * size), (cx + 2 * size, top + 6 * size)], EMB_L)
    c.set(cx, top + 5 * size, HOT)


TRAIL = {"s": (0, -1), "se": (-1, -1), "e": (-1, 0), "ne": (-1, 1), "n": (0, 1)}


def hero_frame(direction: str, phase: int, walking: bool, dash: bool = False) -> Canvas:
    c = Canvas(32, 32)
    ll, rl, bob = WALK[phase] if walking else (0, 0, 0)
    if dash:
        ll, rl, bob = -2, 1, 1  # long stride, crouched
        tx, ty = TRAIL[direction]
        # cloak flaring out behind the direction of travel
        c.poly([(9, 24), (22, 24), (16 + tx * 12, 25 + ty * 6)], CLK_D)
    # legs
    c.rect(12, 24 + ll, 14, 28 + ll, CLK_D)
    c.rect(17, 24 + rl, 19, 28 + rl, CLK_D)
    c.rect(12, 28 + ll, 14, 28 + ll, ASH_D)
    c.rect(17, 28 + rl, 19, 28 + rl, ASH_D)
    by = bob
    # sword behind body when facing away
    back = direction in ("n", "ne")
    if back:
        c.line(10, 14 + by, 7, 25 + by, STL)
        c.line(9, 14 + by, 6, 25 + by, STL_L)
    # robe
    c.poly([(11, 13 + by), (20, 13 + by), (23, 26 + by), (8, 26 + by)], CLK)
    c.line(11, 13 + by, 8, 26 + by, CLK_L)
    c.line(20, 13 + by, 23, 26 + by, CLK_D)
    c.rect(10, 19 + by, 21, 19 + by, EMB)  # sash
    if direction in ("s", "se"):
        c.set(16, 19 + by, EMB_L)
    # hands
    c.rect(9, 20 + by, 10, 21 + by, SKN)
    c.rect(21, 20 + by, 22, 21 + by, SKN)
    # sword in right hand when facing us
    if not back:
        tip = 30 if direction == "s" else 28
        c.line(22, 13 + by, 22, tip + by - 4, STL_L)
        c.line(23, 13 + by, 23, tip + by - 4, STL)
        c.rect(21, 21 + by, 24, 21 + by, EMB_D)
    # hood
    c.ellipse(16, 9 + by, 6, 5.5, CLK, (CLK_L, CLK_D))
    c.poly([(10, 11 + by), (22, 11 + by), (21, 15 + by), (11, 15 + by)], CLK)
    # face (a shadowed skull with ember eyes)
    face = {"s": 16, "se": 17.5, "e": 19, "ne": 20}.get(direction)
    if face is not None:
        rx = 3.5 if direction in ("s", "se") else 2.5
        c.ellipse(face, 11 + by, rx, 2.5, ASH_D)
        if direction == "s":
            c.set(14, 11 + by, EMB_L), c.set(18, 11 + by, EMB_L)
        elif direction == "se":
            c.set(16, 11 + by, EMB_L), c.set(19, 11 + by, EMB_L)
        elif direction == "e":
            c.set(20, 11 + by, EMB_L)
    else:
        c.line(16, 6 + by, 16, 14 + by, CLK_D)  # hood seam from behind
    draw_flame(c, 16, 0 + by, phase, 0.8)
    if dash:
        tx, ty = TRAIL[direction]
        for i in range(1, 7):  # flame streaming back
            c.set(16 + tx * i * 1.5, 3 + by + ty * i, EMB_L if i < 3 else EMB)
            c.set(16 + tx * i * 1.5 + (ty != 0), 3 + by + ty * i + (tx != 0), EMB if i < 4 else EMB_D)
    c.outline()
    return c


def hero_frames() -> list[Canvas]:
    frames = []
    for d in DIRS:
        frames.append(hero_frame(d, 0, False))
        frames += [hero_frame(d, p, True) for p in range(4)]
    frames.append(hero_frame("s", 0, False).silhouette(HOT))  # 25: hit flash
    # 26-27: burning out (death)
    f = hero_frame("s", 0, False)
    for i in range(0, len(f.px), 3):
        if f.px[i] not in (T, OUT):
            f.px[i] = EMB
    frames.append(f)
    g = Canvas(32, 32)
    g.ellipse(16, 27, 8, 2.5, ASH_D)
    g.ellipse(16, 26, 5, 1.5, ASH)
    draw_flame(g, 16, 18, 1, 0.8)
    g.outline()
    frames.append(g)
    frames += [hero_frame(d, 1, True, dash=True) for d in DIRS]  # 28-32: dash pose per facing
    return frames


# ---------------------------------------------------------------- effects --
def slash_frames() -> list[Canvas]:
    """A crescent swipe pointing right; the game rotates it to face any way."""
    spans = [(-80, -20), (-75, 60), (-40, 80), (20, 80)]
    out = []
    for i, (a0, a1) in enumerate(spans):
        c = Canvas(32, 32)
        for y in range(32):
            for x in range(32):
                dx, dy = x - 13.5, y - 15.5
                r = math.hypot(dx, dy)
                a = math.degrees(math.atan2(dy, dx))
                if a0 <= a <= a1 and 8 <= r <= 15:
                    band = (r - 8) / 7
                    if i == 3 and (x + y) % 2:
                        continue
                    c.set(x, y, HOT if band > 0.7 else EMB_L if band > 0.4 else EMB)
        out.append(c)
    return out


def small(draw, frames: int, size: int = 8, outline: bool = True) -> list[Canvas]:
    res = []
    for f in range(frames):
        c = Canvas(size, size)
        draw(c, f)
        if outline:
            c.outline()
        res.append(c)
    return res


def fireball(c: Canvas, f: int) -> None:
    c.ellipse(3.5, 3.5, 2.6 + f * 0.4, 2.6 + f * 0.4, EMB)
    c.ellipse(3.5, 3.5, 1.5, 1.5, EMB_L)
    c.set(3, 3, HOT)


def ember(c: Canvas, f: int) -> None:
    c.poly([(3.5, 0.5), (6.5, 3.5), (3.5, 6.5), (0.5, 3.5)], EMB if f == 0 else EMB_L)
    c.poly([(3.5, 2), (5, 3.5), (3.5, 5), (2, 3.5)], EMB_L if f == 0 else HOT)


def heart(c: Canvas, f: int) -> None:
    pts = [(0, 2), (1, 0.5), (3, 0.5), (3.5, 1.5), (4, 0.5), (6, 0.5), (7, 2), (3.5, 6.5)]
    c.poly(pts, EMB if f == 0 else ASH_D)
    if f == 0:
        c.set(2, 2, EMB_L), c.set(1, 2, HOT)


def dust_frames() -> list[Canvas]:
    """16x16 puff kicked up by a dash: billows out and thins away."""
    out = []
    for f in range(4):
        c = Canvas(16, 16)
        r = 2.5 + f * 1.4
        for i, (ox, oy) in enumerate(((-3, 1), (3, 1), (0, -1))):
            if f == 3 and i == 2:
                continue
            c.ellipse(7.5 + ox * (1 + f * 0.3), 9 + oy - f * 0.6, r * (0.8 if i == 2 else 0.6), r * 0.5,
                      BONE if f < 2 else ASH)
        if f >= 2:  # thin out with a dither
            for y in range(16):
                for x in range(16):
                    if (x + y) % 2 == 0 or (f == 3 and (x // 2 + y) % 2 == 0):
                        c.px[y * 16 + x] = T
        out.append(c)
    return out


def pip(c: Canvas, f: int) -> None:
    c.poly([(3.5, 0.5), (6.5, 3.5), (3.5, 6.5), (0.5, 3.5)], HOT if f == 0 else ASH_D)
    if f == 0:
        c.set(3, 3, EMB_L)


def shadow(c: Canvas, f: int) -> None:
    c.ellipse(7.5, 3.5, 6.5, 2.5, ASH_D)


# ---------------------------------------------------------------- enemies --
def imp_frame(f: int) -> Canvas:
    """Cinder imp: a fast little ash goblin (16x16)."""
    c = Canvas(16, 16)
    squash = 1 if f == 1 else 0
    c.rect(5, 13, 6, 14, ASH_D), c.rect(9, 13, 10, 14, ASH_D)
    c.ellipse(7.5, 9 + squash, 5, 4.5 - squash, ASH, (STL, ASH_D))
    c.line(4, 6 + squash, 3, 3 + squash, BONE), c.line(11, 6 + squash, 12, 3 + squash, BONE)
    c.set(6, 9 + squash, EMB_L), c.set(9, 9 + squash, EMB_L)
    c.rect(6, 11 + squash, 9, 11 + squash, EMB_D)
    c.outline()
    return c


def wraith_frame(f: int) -> Canvas:
    """Ash wraith: a floating shroud that lobs fireballs (32x32)."""
    c = Canvas(32, 32)
    bob = [0, 1, 0, -1][f % 4] if f < 2 else 0
    casting = f == 2
    hem = [(9 + i * 3, 27 + (i + f) % 2 * 2 + bob) for i in range(6)]
    c.poly([(11, 8 + bob), (21, 8 + bob), (24, 26 + bob)] + hem[::-1] + [(8, 26 + bob)], ASH)
    c.line(11, 8 + bob, 8, 26 + bob, STL)
    c.line(21, 8 + bob, 24, 26 + bob, ASH_D)
    c.ellipse(16, 8 + bob, 6, 5, ASH, (STL, ASH_D))
    c.ellipse(16, 9 + bob, 3.5, 2.5, OUT)
    c.set(14, 9 + bob, EMB_L), c.set(18, 9 + bob, EMB_L)
    core = 2.5 if not casting else 4
    c.ellipse(16, 18 + bob, core, core, EMB)
    c.ellipse(16, 18 + bob, core - 1.2, core - 1.2, EMB_L)
    c.set(16, 18 + bob, HOT)
    if casting:
        c.line(9, 16, 5, 9, ASH), c.line(23, 16, 27, 9, ASH)
        c.set(5, 8, BONE), c.set(27, 8, BONE)
    else:
        c.line(9, 17 + bob, 7, 21 + bob, ASH_D), c.line(23, 17 + bob, 25, 21 + bob, ASH_D)
    c.outline()
    return c


def warden_frame(pose: str, phase: int = 0) -> Canvas:
    """Cinder Warden: the boss, an armoured giant with a burning crown (64x64)."""
    c = Canvas(64, 64)
    bob = phase
    # cape
    c.poly([(20, 22 + bob), (44, 22 + bob), (50, 58), (14, 58)], EMB_D)
    # legs
    c.rect(23, 46, 29, 60, STL), c.rect(35, 46, 41, 60, STL)
    c.rect(22, 58, 30, 61, ASH_D), c.rect(34, 58, 42, 61, ASH_D)
    # torso armour
    c.poly([(19, 22 + bob), (45, 22 + bob), (42, 47 + bob), (22, 47 + bob)], STL)
    c.line(19, 22 + bob, 22, 47 + bob, STL_L)
    c.line(45, 22 + bob, 42, 47 + bob, ASH_D)
    c.ellipse(32, 33 + bob, 5, 5, ASH_D)
    c.ellipse(32, 33 + bob, 3.5, 3.5, EMB)
    c.ellipse(32, 33 + bob, 2, 2, EMB_L)
    c.rect(22, 44 + bob, 42, 46 + bob, EMB_D)
    # pauldrons
    c.ellipse(18, 24 + bob, 6, 5, STL, (STL_L, ASH_D))
    c.ellipse(46, 24 + bob, 6, 5, STL, (STL_L, ASH_D))
    # helm
    c.ellipse(32, 15 + bob, 8, 8, STL, (STL_L, ASH_D))
    c.rect(26, 15 + bob, 38, 17 + bob, OUT)
    c.rect(28, 16 + bob, 29, 16 + bob, EMB_L), c.rect(35, 16 + bob, 36, 16 + bob, EMB_L)
    for i, x in enumerate((25, 29, 32, 35, 39)):
        draw_flame(c, x, 1 + bob + (i % 2) * 2, phase + i, 0.9)
    # greatsword
    if pose == "idle":
        c.rect(50, 20 + bob, 52, 58, STL_L), c.line(53, 20 + bob, 53, 58, STL)
        c.rect(47, 40 + bob, 55, 41 + bob, EMB_D)
        c.ellipse(51, 44 + bob, 2, 2, SKN_D)
    elif pose == "windup":
        c.line(46, 22, 58, 1, STL_L), c.line(47, 22, 59, 2, STL), c.line(45, 22, 57, 1, STL_L)
        c.rect(43, 22, 49, 24, EMB_D)
    else:  # slam
        c.line(36, 54, 62, 54, STL_L), c.line(36, 55, 62, 55, STL), c.line(36, 53, 62, 53, STL_L)
        c.rect(38, 50, 39, 57, EMB_D)
        for x in range(42, 63, 4):
            c.set(x, 58, EMB_L), c.set(x + 1, 59, EMB)
    c.outline()
    return c


# ----------------------------------------------------------------- props ----
def portal_frame(f: int) -> Canvas:
    c = Canvas(32, 32)
    c.rect(5, 8, 9, 30, ASH), c.rect(22, 8, 26, 30, ASH)
    c.ellipse(15.5, 9, 11, 7, ASH)
    c.ellipse(15.5, 11, 6.5, 5, OUT)
    c.rect(10, 11, 21, 30, OUT)
    for i in range(8):
        y = 28 - i * 2 - f
        c.line(11 + (i + f) % 3, y, 20 - (i + f * 2) % 3, y, EMB if i % 2 else EMB_L)
    c.rect(10, 29, 21, 30, HOT)
    c.line(5, 8, 5, 30, STL), c.line(26, 8, 26, 30, ASH_D)
    c.outline()
    return c


def boon_icon(kind: int) -> Canvas:
    c = Canvas(16, 16)
    c.ellipse(7.5, 7.5, 7, 7, CLK_D)
    c.ellipse(7.5, 7.5, 6, 6, CLK)
    if kind == 0:  # Kindled Blade: +damage
        c.line(4, 11, 11, 4, STL_L), c.line(5, 11, 12, 4, STL), c.line(3, 9, 6, 12, EMB)
    elif kind == 1:  # Quickstep: +speed
        c.poly([(4, 5), (8, 5), (8, 9), (11, 10), (11, 12), (4, 12)], BONE)
        c.line(1, 6, 3, 6, EMB_L), c.line(1, 9, 3, 9, EMB_L)
    elif kind == 2:  # Hearthstone: +max hp
        heart_c = Canvas(8, 8)
        heart(heart_c, 0)
        for y in range(8):
            for x in range(8):
                if heart_c.get(x, y) != T:
                    c.set(x + 4, y + 4, heart_c.get(x, y))
    elif kind == 3:  # Tailwind: dash cooldown
        for i, y in enumerate((5, 8, 11)):
            c.line(3 + i, y, 12, y, HOT if i == 1 else EMB_L)
    elif kind == 4:  # Wide Arc: slash size
        for a in range(-60, 61, 6):
            r = math.radians(a)
            c.set(5 + 6 * math.cos(r), 7.5 + 6 * math.sin(r), EMB_L)
            c.set(5 + 5 * math.cos(r), 7.5 + 5 * math.sin(r), HOT)
    else:  # Second Wind: heal
        c.rect(6, 3, 9, 12, EMB_L), c.rect(3, 6, 12, 9, EMB_L)
        c.rect(7, 4, 8, 11, HOT), c.rect(4, 7, 11, 8, HOT)
    c.outline()
    return c


# ------------------------------------------------------------- background ---
def arena_bg(name: str = "arena", lab: bool = False) -> None:
    """256x256 isometric (2:1) arena. Butano centres the map, so screen pixel
    (x, y) is map pixel (x+8, y+48). The floor is the diamond of world squares
    |wx|, |wy| <= ARENA_R projected with sx = wx - wy, sy = (wx + wy) / 2 + 8
    (relative to screen centre); walls rise from the two back edges."""
    W, R, TILE, WALL_H, CLIFF_H = 256, 56, 16, 24, 10
    px = [0] * (W * W)
    rng = random.Random(7)
    cracks = {(rng.randint(-4, 3), rng.randint(-4, 3)) for _ in range(9)}
    shades = {}

    for my in range(W):
        for mx in range(W):
            dx = (mx - 8) - 120          # relative to screen centre
            dy = (my - 48) - 80 - 8      # relative to the diamond centre
            wx, wy = dx / 2 + dy, dy - dx / 2
            c = 0
            if abs(wx) <= R and abs(wy) <= R:
                # floor
                tx, ty = math.floor(wx / TILE), math.floor(wy / TILE)
                if (tx, ty) not in shades:
                    shades[(tx, ty)] = (7 if (tx + ty) % 2 else 6) if lab else rng.choice((6, 7, 7, 8))
                fx, fy = wx - tx * TILE, wy - ty * TILE
                if fx < 1.0 or fy < 1.0:
                    c = 5
                elif fx < 2.0 or fy < 2.0:
                    c = min(shades[(tx, ty)] + 1, 8)
                else:
                    c = shades[(tx, ty)]
                if lab and (tx, ty) == (0, 0) or lab and (tx, ty) == (-1, -1):
                    c = 8 if c != 5 else 5  # centre marker
                if not lab and (tx, ty) in cracks and abs(fy - 8 - (fx - 8) * 0.3) < 0.8 and 3 < fx < 13:
                    c = 9 if int(fx) % 3 else 12
            else:
                # back walls: the pixel sits h pixels above a back edge
                if dx >= 0:
                    h, along = (dx / 2 - R) - dy, dx          # NE edge (wy = -R)
                    left_face = False
                else:
                    h, along = (-dx / 2 - R) - dy, -dx        # NW edge (wx = -R)
                    left_face = True
                if 0 <= h <= WALL_H and along <= 2 * R:
                    row = int(h) // 6
                    brick = (int(along) + (6 if row % 2 else 0)) % 12
                    if h > WALL_H - 2:
                        c = 4
                    elif int(h) % 6 == 0 or brick == 0:
                        c = 1
                    else:
                        c = 3 if left_face else 2
                    if abs(dx) < 1 and h <= WALL_H:
                        c = 1  # back corner seam
                else:
                    # front cliffs and the lava below them
                    if dx <= 0:
                        depth = dy - (dx / 2 + R)               # below SW edge
                    else:
                        depth = dy - (-dx / 2 + R)              # below SE edge
                    if abs(dx) <= 2 * R and 0 <= depth <= CLIFF_H:
                        c = 13 if depth < CLIFF_H - 3 else 14
                        if int(depth) % 4 == 0:
                            c = 14
                    elif abs(dx) <= 2 * R + 6 and depth > CLIFF_H:
                        glow = depth - CLIFF_H
                        c = 11 if glow < 2 and (mx // 3) % 2 else 10 if glow < 6 else 9 if glow < 14 else 0
            px[my * W + mx] = c

    # braziers on the back walls
    for bx in (-60, 60):
        base_dy = abs(bx) / 2 - R - 10
        for y in range(-8, 0):
            for x in range(-2, 3):
                px[int(base_dy + 88 + 48 + y) * W + (bx + 120 + 8 + x)] = 1 if abs(x) == 2 else 2
        for y in range(-14, -8):
            w = (y + 15) // 2
            for x in range(-w, w + 1):
                px[int(base_dy + 88 + 48 + y) * W + (bx + 128 + x)] = 15 if abs(x) < w // 2 + 1 and y > -11 else 11

    write_bmp4(GFX / f"{name}.bmp", W, W, px, BG_PAL)
    (GFX / f"{name}.json").write_text('{\n    "type": "regular_bg",\n    "bpp_mode": "bpp_4_manual"\n}\n')


# ------------------------------------------------------------------- audio --
def write_wav(name: str, samples: list[float], rate: int = 16000) -> None:
    AUDIO.mkdir(parents=True, exist_ok=True)
    with wave.open(str(AUDIO / f"{name}.wav"), "wb") as w:
        w.setnchannels(1), w.setsampwidth(1), w.setframerate(rate)
        w.writeframes(bytes(int(max(-1, min(1, s)) * 120 + 128) for s in samples))


def sfx() -> None:
    rng = random.Random(3)
    r = 16000

    def env(i, n, attack=0.02):
        t = i / n
        return min(1, t / attack) * (1 - t) ** 2

    n = int(r * 0.12)
    write_wav("sfx_slash", [rng.uniform(-1, 1) * env(i, n) * (0.4 + 0.6 * (1 - i / n)) for i in range(n)])
    n = int(r * 0.10)
    write_wav("sfx_hit", [math.copysign(1, math.sin(2 * math.pi * (180 - 900 * i / n) * i / r)) * env(i, n) * 0.8 for i in range(n)])
    n = int(r * 0.18)
    write_wav("sfx_dash", [rng.uniform(-1, 1) * math.sin(math.pi * i / n) * 0.5 for i in range(n)])
    n = int(r * 0.30)
    write_wav("sfx_hurt", [math.sin(2 * math.pi * (300 - 200 * i / n) * i / r) * env(i, n) for i in range(n)])
    n = int(r * 0.08)
    write_wav("sfx_ember", [math.copysign(1, math.sin(2 * math.pi * (880 if i < n / 2 else 1320) * i / r)) * env(i, n) * 0.5 for i in range(n)])
    n = int(r * 0.6)
    write_wav("sfx_boom", [rng.uniform(-1, 1) * env(i, n, 0.01) * (1 - i / n) for i in range(n)])
    n = int(r * 0.25)
    write_wav("sfx_select", [math.copysign(1, math.sin(2 * math.pi * (440 * (1 + i // (n // 3))) * i / r)) * env(i, n) * 0.4 for i in range(n)])


# ----------------------------------------------------------------- preview --
def preview(sheets: dict[str, Canvas]) -> None:
    try:
        from PIL import Image
    except ImportError:
        return
    scale, pad = 3, 6
    # lay sheets out horizontally (each sheet is a vertical strip)
    width = sum(s.w * scale + pad for s in sheets.values()) + pad
    height = max(min(s.h, 32 * 10) * scale for s in sheets.values()) + pad * 2
    img = Image.new("RGB", (width, height), (24, 20, 28))
    x0 = pad
    for s in sheets.values():
        for y in range(min(s.h, 32 * 10)):
            for x in range(s.w):
                p = s.px[y * s.w + x]
                if p != T:
                    for dy in range(scale):
                        for dx in range(scale):
                            img.putpixel((x0 + x * scale + dx, pad + y * scale + dy), SPRITE_PAL[p])
        x0 += s.w * scale + pad
    PREVIEW.parent.mkdir(parents=True, exist_ok=True)
    img.save(PREVIEW)


def main() -> None:
    GFX.mkdir(parents=True, exist_ok=True)
    sheets = {}
    sheets["hero"] = save_sprite("hero", hero_frames())
    sheets["slash"] = save_sprite("slash", slash_frames())
    sheets["imp"] = save_sprite("imp", [imp_frame(0), imp_frame(1), imp_frame(0).silhouette(HOT)])
    w = [wraith_frame(0), wraith_frame(1), wraith_frame(2)]
    sheets["wraith"] = save_sprite("wraith", w + [w[0].silhouette(HOT)])
    b = [warden_frame("idle", 0), warden_frame("idle", 1), warden_frame("windup"), warden_frame("slam")]
    sheets["warden"] = save_sprite("warden", b + [b[0].silhouette(HOT)])
    sheets["fireball"] = save_sprite("fireball", small(fireball, 2))
    sheets["ember"] = save_sprite("ember", small(ember, 2))
    sheets["heart"] = save_sprite("heart", small(heart, 2))
    sheets["portal"] = save_sprite("portal", [portal_frame(0), portal_frame(1)])
    sheets["boons"] = save_sprite("boons", [boon_icon(k) for k in range(6)])
    sheets["dust"] = save_sprite("dust", dust_frames())
    sheets["pip"] = save_sprite("pip", small(pip, 2))
    sh = [Canvas(16, 8)]
    sh[0].ellipse(7.5, 3.5, 6.5, 2.5, ASH_D)
    write_bmp4(GFX / "shadow.bmp", 16, 8, sh[0].px, SPRITE_PAL)
    (GFX / "shadow.json").write_text('{\n    "type": "sprite",\n    "width": 16,\n    "height": 8,\n    "bpp_mode": "bpp_4"\n}\n')
    arena_bg()
    arena_bg("lab", lab=True)
    sfx()
    preview(sheets)
    print(f"wrote stand-ins to {GFX.relative_to(ROOT)}/ and {AUDIO.relative_to(ROOT)}/")


if __name__ == "__main__":
    main()
