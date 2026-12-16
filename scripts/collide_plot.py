"""Draws hero paths from scripts/collide.mjs over each room's art and its collision grid.

Usage: python scripts/collide_plot.py PATHS.json OUT_DIR
Floor is green, pits red, walls blue; each path is white with a yellow end point.
"""
import json
import sys
from pathlib import Path

from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "scripts"))
import room_shapes  # noqa: E402

ROOMS = ["arena", "arena_sandstone", "arena_sanctum"]


def project(wx, wy):
    # Screen point (art pixels) of a world point: see dof_iso.h project().
    return wx - wy + 256, (wx + wy) / 2 + 8 + 256


def main():
    data = json.loads(Path(sys.argv[1]).read_text())
    out = Path(sys.argv[2])
    for key, paths in data.items():
        room = int(key)
        art = Image.open(ROOT / "graphics" / f"{ROOMS[room]}.bmp").convert("RGBA")
        overlay = room_shapes.draw_grid(room, art.size)
        image = Image.alpha_composite(art, overlay)
        draw = ImageDraw.Draw(image)
        for entry in paths:
            points = [project(x, y) for x, y in entry["trail"]]
            if len(points) > 1:
                draw.line(points, fill=(255, 255, 255, 255), width=1)
            ex, ey = points[-1]
            draw.ellipse([ex - 2, ey - 2, ex + 2, ey + 2], fill=(255, 230, 0, 255))
        name = out / f"{ROOMS[room]}{'_dash' if 'dash' in Path(sys.argv[1]).stem else ''}.png"
        image.convert("RGB").save(name)
        print("wrote", name)


if __name__ == "__main__":
    main()
