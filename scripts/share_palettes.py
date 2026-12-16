#!/usr/bin/env python3
"""Make sprites share palettes, so the game stays under the GBA's 16.

The GBA has 16 sprite palettes of 16 colours. Butano shares one only between
sprites whose palettes are identical, so every sprite sheet with its own
palette uses a slot, and a busy room ran out ("BPP4 palette create failed").

This packs sheets whose colours fit together (15 colours plus transparent)
into one shared palette, without changing any colour: each merged sheet's
pixels are renumbered to the shared palette. Sheets that already share a
palette stay together. Sheets alone in their palette are left untouched.

merge_art.py calls plan() on the files it imports into gen/graphics.
Run directly for a report:  python scripts/share_palettes.py
"""

from __future__ import annotations

import io
import json
import pathlib

from PIL import Image

ROOT = pathlib.Path(__file__).resolve().parent.parent
TRANSPARENT = (248, 0, 248)
PAD = (0, 0, 0)
MAX_COLOURS = 15


class Sheet:
    def __init__(self, name: str, path: pathlib.Path):
        self.name = name
        self.image = Image.open(path)
        self.image.load()
        pal = self.image.getpalette() or []
        self.palette = [tuple(pal[i * 3:i * 3 + 3]) for i in range(len(pal) // 3)]
        used = sorted(set(self.image.getdata()) - {0})
        self.ok = self.image.mode == "P" and all(i < 16 for i in used) and len(self.palette) >= 16
        self.used = used
        self.colours = {self.palette[i] for i in used} if self.ok else set()
        # Sheets with the same 16-entry palette already share a slot in Butano.
        self.key = tuple(self.palette[:16]) if self.ok else None


def _sprite_sheets(files: dict[str, pathlib.Path]) -> list[Sheet]:
    sheets = []
    for name, path in sorted(files.items()):
        if not name.endswith(".json"):
            continue
        try:
            info = json.loads(path.read_text())
        except (OSError, ValueError):
            continue
        if info.get("type") != "sprite" or info.get("bpp_mode", "bpp_4") != "bpp_4":
            continue
        bmp = name[:-5] + ".bmp"
        if bmp in files:
            sheet = Sheet(bmp[:-4], files[bmp])
            if sheet.ok:
                sheets.append(sheet)
    return sheets


def pack(sheets: list[Sheet]) -> list[list[list[Sheet]]]:
    """Bins of units (a unit = sheets already sharing a palette)."""
    units: dict[tuple, list[Sheet]] = {}
    for s in sheets:
        units.setdefault(s.key, []).append(s)

    def colours(unit):
        return set().union(*(s.colours for s in unit))

    ordered = sorted(units.values(), key=lambda u: (-len(colours(u)), u[0].name))
    bins: list[tuple[set, list]] = []
    for unit in ordered:
        c = colours(unit)
        for bin_colours, bin_units in bins:
            if len(bin_colours | c) <= MAX_COLOURS:
                bin_colours |= c
                bin_units.append(unit)
                break
        else:
            bins.append((set(c), [unit]))
    return [b[1] for b in bins]


def _rewrite(sheet: Sheet, palette: list[tuple]) -> bytes:
    index = {c: i for i, c in enumerate(palette)}
    lut = [0] * 256
    for i in sheet.used:
        lut[i] = index[sheet.palette[i]]
    out = sheet.image.point(lut)
    flat = [v for c in palette for v in c]
    out.putpalette(flat)
    buf = io.BytesIO()
    out.save(buf, format="BMP")
    return buf.getvalue()


def plan(files: dict[str, pathlib.Path]) -> dict[str, bytes]:
    """New bytes for every sheet that moves to a shared palette, by file name."""
    result = {}
    for units in pack(_sprite_sheets(files)):
        if len(units) < 2:
            continue
        colours = sorted(set().union(*(s.colours for u in units for s in u)))
        palette = [TRANSPARENT] + colours + [PAD] * (MAX_COLOURS - len(colours))
        for unit in units:
            for sheet in unit:
                result[sheet.name + ".bmp"] = _rewrite(sheet, palette)
    return result


def report(folder: pathlib.Path) -> None:
    files = {p.name: p for p in folder.iterdir() if p.is_file()}
    sheets = _sprite_sheets(files)
    units = {s.key for s in sheets}
    bins = pack(sheets)
    print(f"{len(sheets)} sprite sheets, {len(units)} palettes before, {len(bins)} after sharing")
    for units_in_bin in bins:
        names = [s.name for u in units_in_bin for s in u]
        n = len(set().union(*(s.colours for u in units_in_bin for s in u)))
        print(f"  {n:2d} colours: {', '.join(names)}")


if __name__ == "__main__":
    gen = ROOT / "gen" / "graphics"
    report(gen if gen.is_dir() else ROOT / "graphics")
