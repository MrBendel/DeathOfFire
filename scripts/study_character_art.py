#!/usr/bin/env python3
"""Read the private BoF IV archive; write local-only animation/palette studies."""
from __future__ import annotations

import argparse
import json
from pathlib import Path
from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parents[1]


def study(archive: Path, out: Path) -> None:
    out.mkdir(parents=True, exist_ok=True)
    report = {"source": str(archive), "timing_note": "Raw extracted duration bytes, not milliseconds. Values >=128 may be control markers; not decoded here.", "characters": []}
    palettes = {}
    for group in ("field", "battle"):
        for path in sorted((archive / group).glob("*/metadata.json")):
            meta = json.loads(path.read_text(encoding="utf-8"))
            character = {"character": meta["character"], "animations": []}
            for anim in meta["animations"]:
                seq = anim["sequence_dur_frame"]
                character["animations"].append({
                    "index": anim["anim_index"], "stored_frames": anim["frame_count"],
                    "size": [anim["frame_width"], anim["frame_height"]],
                    "anchor": anim["anchor"], "sequence_dur_frame": seq,
                    "control_or_out_of_range_pairs": [pair for pair in seq if pair[0] >= 128 or not 0 <= pair[1] < anim["frame_count"]],
                    "valid_referenced_frames": sorted({f for d, f in seq if d < 128 and 0 <= f < anim["frame_count"]}),
                })
            report["characters"].append(character)
            with Image.open(path.parent / "palette.png") as swatch:
                rgb = swatch.convert("RGB")
                # The extractor renders sixteen equal-width swatches.
                colors = [rgb.getpixel((int((i + .5) * rgb.width / 16), rgb.height // 2)) for i in range(16)]
            palettes[meta["character"]] = {"source": str(path.parent / "palette.png"), "rgb": colors,
                "gba_rgb": [[v & 248 for v in c] for c in colors]}
    if not report["characters"]:
        raise ValueError(f"No character metadata found under {archive}")
    (out / "animations.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    (out / "palettes.json").write_text(json.dumps(palettes, indent=2) + "\n", encoding="utf-8")

    selections = [("field/00_ryu", 4, "Idle S: 1 stored drawing"),
                  ("field/00_ryu", 9, "Walk S: 6 drawings, duration 5 each"),
                  ("field/00_ryu", 14, "Run S: 6 drawings, duration 3 each"),
                  ("battle/00_ryu", 1, "Sword swing: 10 stored drawings"),
                  ("battle/00_ryu", 10, "Collapse/hurt candidate: 8 stored drawings; semantic label provisional"),
                  ("battle/00_ryu", 23, "Sword swing variation: 11 stored drawings"),
                  ("battle/00_ryu", 25, "Separate slash trail: 14 stored cells; playback references a subset")]
    board = Image.new("RGB", (1700, len(selections) * 245 + 60), (32, 32, 43))
    draw = ImageDraw.Draw(board)
    draw.text((20, 16), "PRIVATE REFERENCE STUDY - extracted sprites, never production output", fill="white")
    for row, (rel, index, label) in enumerate(selections):
        folder = archive / rel
        meta = json.loads((folder / "metadata.json").read_text(encoding="utf-8"))
        anim = next(a for a in meta["animations"] if a["anim_index"] == index)
        y = 60 + row * 245
        draw.text((16, y), f"{rel} / {index:03}: {label}", fill="white")
        w, h = anim["frame_width"], anim["frame_height"]
        with Image.open(folder / anim["file"]) as sheet:
            sheet = sheet.convert("RGBA")
            scale = min(2, 1640 / (w * anim["frame_count"]), 180 / h)
            for i in range(anim["frame_count"]):
                frame = sheet.crop((i*w, 0, (i+1)*w, h))
                frame = frame.resize((round(w*scale), round(h*scale)), Image.Resampling.NEAREST)
                x = 20 + round(i*w*scale)
                board.paste(frame, (x, y + 30), frame)
                draw.text((x, y + 215), str(i), fill=(190, 190, 180))
    board.save(out / "reference-study.png")
    palboard = Image.new("RGB", (840, len(palettes) * 66 + 30), (32, 32, 43))
    draw = ImageDraw.Draw(palboard)
    for row, (name, palette) in enumerate(palettes.items()):
        y = 15 + row * 66
        draw.text((12, y), name + " (GBA snapped)", fill="white")
        for i, color in enumerate(palette["gba_rgb"]):
            x = 240 + i*36
            draw.rectangle((x, y, x+34, y+34), fill=tuple(color))
            draw.text((x, y+38), str(i), fill="white")
    palboard.save(out / "palette-study.png")
    print(f"Studied {len(report['characters'])} character sets; output: {out}")


if __name__ == "__main__":
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--archive", type=Path, default=ROOT / "assets")
    ap.add_argument("--out", type=Path, default=ROOT / "build" / "art-study")
    args = ap.parse_args()
    study(args.archive, args.out)
