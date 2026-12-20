---
name: gba-background-art
description: >-
  End-to-end workflow for creating 2:1 isometric GBA background art, custom
  64x32 painterly tilesets, soft-edge terrain transitions, 4-bank multi-palette
  lighting, collision masks, and live emulator verification for Death of Fire.
  Use whenever designing, painting, editing, or troubleshooting arena
  backgrounds, biomes, scrolling maps, or tileset transitions.
---

# GBA Isometric Background Art Workflow (Death of Fire)

Follow this workflow whenever creating or updating 2:1 isometric arena
backgrounds (`512x512` or `1024x512` scrolling regular BGs) for Death of Fire.
See `docs/ART_SPEC.md` for canonical palette and collision-mask rules.

## Guardrails

- **Non-destructive:** Add new custom-tile rooms alongside existing rooms;
  never overwrite or delete approved hand-painted arenas.
- **No third-party titles:** Never mention third-party game names or
  abbreviations in commit messages, public filenames, or public code comments.
- **Painterly, lineless aesthetic:** Match the warm, soft-edged, sunlit
  painterly look of existing arenas. Avoid harsh dark outlines and never use
  procedural pixel-math curbs or etched borders.

## Step 1: Paint Custom `64x32` Isometric Tileset Sheets

Generate 2×2 tile sheets (via `image-generator`) with pure chroma/white
backgrounds for clean diamond extraction (`64x32`, 2:1 isometric):

1. **Base ground & hazard variety:** At least 3+ hand-painted variants (+ H-flips)
   for base floor (meadow, sand, basalt) and hazards (water, chasm, lava) to
   avoid wallpaper repetition.
2. **4-side terrain transitions:** Paint dedicated transition tiles for every
   material boundary (`NW`, `NE`, `SE`, `SW` — mirror symmetric pairs with
   H-flip) plus corner tiles where materials turn (e.g. stone-to-grass tufts,
   windblown sand-over-flagstone drifts, 4-side riverbanks, cooled lava crusts).
3. **Outer perimeter rims & corners:** Paint rounded North rim tiles, 3D layered
   South cliff-drop tiles, and weathered parapet/edge rims.

## Step 2: Assemble Map with Soft Edges & Zero Sawtooth

When assembling maps in `tools/build_tile_levels.py`:

1. **Autotile every terrain transition:** Wrap inner courtyards, trails, rivers,
   and chasms with their matching 4-side transition tiles. Feather secondary
   overlays (trails, dappled shade, stepping stones) organically into base tiles.
2. **Eliminate outer diamond comb teeth:** Screen-aligned boundaries cut
   diagonally across the `(u, v)` diamond grid. Always fill the recessed outer
   border step with screen-aligned V-notch bridge tiles:
   - **North (`u + v = min - 1`):** Abyss above the `s = min` midline (`y = 16`);
     `s = min` rim tile transitions smoothly from abyss to sunlit ground below
     `y = 16`.
   - **South (`u + v = max + 1`):** Upper half (`y < 16`) continues the 3D
     layered cliff face from `s = max`; lower half (`y >= 16`) drops to abyss.
   - **West / East (`u - v = ±(max + 1)`):** Bridge the vertical V-notch with a
     continuous cliff rim + H-flip.
3. **Separate foreground & moving terrain:** Export foreground bridge railings
   and rising/moving causeway slabs as `64x32` 4bpp OBJ sprites sharing
   `graphics/destructibles.bmp`'s 16-color palette (`0` extra OBJ palettes) so
   characters Z-sort cleanly in front of and behind them.

## Step 3: Quantize & Apply 4-Bank GBA Multi-Palette Lighting

1. **Hardware tile budget:** Deduplicate unique `8x8` 4-bit tiles **before**
   assigning lighting banks. Keep unique tiles `<= 880` (target `< 600` so zero
   lossy tile merging is required).
2. **4-bank multi-palette lighting:** Build a 64-color palette (`4 × 16-color`
   banks: `100% sunlit`, `90% soft penumbra`, `78% mid-shade`, `62% deep border`).
   Shift each `8x8` tile's pixel indices by `bank * 16 + (idx & 0xF)` based on
   smooth distance from walls/chasm, save as an 8-bit indexed BMP, and set
   `"bpp_mode": "bpp_4"` in its companion `.json`. All 4 banks share the exact
   same 4-bit VRAM tile data (`0` extra tiles for lighting).
3. **Deterministic collision mask:** Emit `rooms/<room>.collision.png` directly
   from the same `(u, v)` tile grid (green = floor, red = pit, black = wall,
   blue = low solid), then regenerate `include/dof_room_shapes.h` via
   `python scripts/room_shapes.py` if the playable footprint changed.

## Step 4: Build & Visually Verify on GBA

1. Build the ROM:
   `node scripts/build.mjs`
2. Capture a live GBA screenshot of the new room using `harness/cli.mjs`
   (`--frames`, `--input "60-65:START ..."`, `--shot <path>`).
3. **Visually inspect both** the full assembled `graphics/arena_<name>.bmp` and
   the live GBA screenshot with `read_file` to verify:
   - Zero sawtooth outer rims or V-notches
   - Soft, natural terrain transitions and penumbra falloff
   - Clean sprite Z-sorting around railings, pillars, and rising bridges
4. Run the 6000-frame stability check:
   `node scripts/stress.mjs` (must report `ok: 6000 frames, no error screen`).
