#!/usr/bin/env python3
"""Build the folders Butano actually imports: gen/graphics and gen/audio.

Starts from the committed stand-ins (graphics/, audio/), overlays effects
converted from the purchased packs in the private gameboy-art repo
(build/packs/, see scripts/fx_sheets.py), then anything with the same file
name from the private art repo checkout (art/graphics, art/audio) when present. Files only change when their bytes differ, so
make doesn't rebuild everything each time. Sprite sheets whose colours fit
together are moved onto shared palettes on the way (see share_palettes.py), so
the game stays under the GBA's 16 sprite palettes. Run automatically by the
Makefile.
"""

from __future__ import annotations

import pathlib
import shutil

ROOT = pathlib.Path(__file__).resolve().parent.parent


def sync(kind: str, transform=None) -> list[str]:
    layers = [ROOT / kind, ROOT / "build" / "packs" / kind, ROOT / "art" / kind]
    out = ROOT / "gen" / kind
    out.mkdir(parents=True, exist_ok=True)
    chosen: dict[str, pathlib.Path] = {}
    overridden = []
    for layer in layers:
        if not layer.is_dir():
            continue
        for f in sorted(layer.iterdir()):
            if f.is_file() and not f.name.startswith("."):
                if f.name in chosen and layer != layers[0]:
                    overridden.append(f.name)
                chosen[f.name] = f
    # transform: final bytes for some files (shared sprite palettes), by name.
    rewritten = transform(chosen) if transform else {}
    for name, src in chosen.items():
        dst = out / name
        data = rewritten.get(name)
        if data is None:
            if not dst.exists() or dst.read_bytes() != src.read_bytes():
                shutil.copy2(src, dst)
        elif not dst.exists() or dst.read_bytes() != data:
            dst.write_bytes(data)
    for stale in out.iterdir():
        if stale.name not in chosen:
            stale.unlink()
    return overridden


if __name__ == "__main__":
    import fx_sheets
    import room_masks
    import room_shapes
    import share_palettes

    fx_sheets.import_pack()
    # Room collision comes from the painted masks. A bad mask must stop the
    # build, but make ignores this script's exit status, so the error goes
    # into the generated header as an #error instead.
    try:
        room_shapes.write_header()
    except room_masks.MaskError as e:
        room_shapes.write_error(str(e))
    replaced = sync("graphics", share_palettes.plan) + sync("audio")
    # What can burn: from the final room art, so after the sync.
    import room_fuel
    try:
        room_fuel.write_header()
    except room_masks.MaskError as e:
        room_shapes.write_error(str(e))
    if replaced:
        print("art overrides: " + ", ".join(sorted(set(replaced))))
