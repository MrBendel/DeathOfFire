# Death of Fire — Art Spec

Everything the game currently draws, with the exact size, frame order and colour
budget a replacement needs. Each entry has an original procedural stand-in in
`graphics/` (made by `scripts/make_standins.py`) so the game always builds.

To replace one, draw your sheet, run `scripts/convert_sheet.py` (or export a
4bpp BMP yourself) into `art/graphics/` with the **same name and frame order**,
and rebuild. Files in `art/` override stand-ins; nothing else changes.

![stand-ins](standins_preview.png)

The playable hero now uses `hero_ash` (32×32, 60 frames): idle 0–1, run 2–7,
attack 8–15, death 16–21, dash 22, hit silhouette 23. The approved SE body is
retained for those clips; attacks now add S at 24–31, E 32–39, NE 40–47, N
48–55, with matching flashes 56–59 and mirrored west-facing attacks. See
[directional attack notes](art/DIRECTIONS.md). Run/dash/death facings remain
pending. `slash_grand_q0`–`q3`
are four 32×32 quarters, eight frames each, rendered together at 1.65× scale.
The matching `slash_grand_p0`–`p3` sheets contain those same quarters centered
in 64×64 frames for Wide Arc upgrades. This keeps the tips inside the GBA's
doubled affine bounds. `hero` and `slash` below are retained legacy sheets.
Runtime timing is generated in `include/dof_combat_art.h` from the art manifests;
see [the integration notes](art/SWIPE.md).

The current regular enemies use `kiln_hound` and `censer_wisp`: each is 32×32
with movement 0–5, attack/cast 6–11, death 12–17, and hit silhouette 18. Their
movement, active/release events and death timing are in `include/dof_enemy_art.h`;
see [the original enemy notes](art/ENEMIES.md). The `imp` and `wraith` rows below
describe retained legacy sheets.

## Perspective

The game is **2:1 isometric** (pixel-art isometric: lines step 2 across, 1 down).
- Floor tiles are 32×16 diamonds; walls and floor edges follow 2:1 lines.
- Characters are drawn from a slightly-above front view, facing S, SE, E, NE, N.
  On the d-pad, diagonals walk along the grid lines and straight presses walk across them.
- Each sprite stands on a ground point: keep feet on the same row in every frame
  (hero row 29 of 32, imp row 14 of 16, Warden row 61 of 64). Wraiths float.
- Shadows are separate sprites, so don't draw them into character frames.

![isometric mock-up](iso_mock.png)

## Hardware rules (GBA)

- **Sprite sizes are fixed:** 8×8, 16×16, 32×32, 64×64, 16×8, 32×8, 32×16,
  64×32, 8×16, 8×32, 16×32, 32×64. Bigger things are built from several sprites.
- **16 colours per sprite** (4bpp), and the first colour is transparent. A
  sheet's frames all share one palette.
- **16 sprite palettes total** on screen, and **128 sprites**. Keep palettes
  shared where you can (the stand-ins all use one).
- **Screen is 240×160.** At that size the hero's body is ~16×24 px; leave the
  rest of the 32×32 frame for the weapon, flame and squash/stretch.
- Sheets are **one column of frames, top to bottom**.
- Draw **5 facings** (S, SE, E, NE, N). West-facing frames are mirrored in code.
- Rotating effects (the slash) are drawn **pointing east**; the game rotates them.

## Sprites

| Name | Frame | Frames | Order |
|---|---|---|---|
| `hero` | 32×32 | 33 | For each facing S, SE, E, NE, N: idle, walk 1–4 (frames 0–24). 25: hit flash (solid light silhouette). 26: burning out. 27: ash pile. 28–32: dash pose for S, SE, E, NE, N (long stride, leaning in, cloak and flame streaming back). Feet on row 29. The walk cycle advances by distance travelled, so 4 frames covers about 24 floor units. Dash afterimages are this sheet recoloured in code, so they need no art. |
| `slash` | 32×32 | 4 | Swing arc pointing east: start, full, trailing, fading. |
| `imp` (Cinder Imp, fodder) | 16×16 | 3 | Hop 1, hop 2, hit flash. |
| `wraith` (Ash Wraith, caster) | 32×32 | 4 | Float 1, float 2, casting, hit flash. |
| `warden` (Cinder Warden, boss) | 64×64 | 5 | Idle 1, idle 2, wind-up (sword raised), slam, hit flash. |
| `fireball` | 8×8 | 2 | Flicker 1, 2. |
| `ember` (currency pickup) | 8×8 | 2 | Glint 1, 2. Also used for the boss health bar. |
| `heart` | 8×8 | 2 | Full, empty. |
| `portal` (exit gate) | 32×32 | 2 | Flame loop 1, 2. |
| `boons` | 16×16 | 6 | Kindled Blade (+damage), Quickstep (speed), Hearthstone (+max HP), Tailwind (dash), Wide Arc (slash size), Second Wind (heal). |
| `shadow` | 16×8 | 1 | Ground shadow under the hero and enemies. |
| `dust` | 16×16 | 4 | Puff kicked up at the start of a dash: small, billowing, thinning, gone. Played over 12 frames. |
| `pip` | 8×8 | 2 | Dash charge: ready, spent. Shown top-left. |

## Backgrounds

| Name | Size | Notes |
|---|---|---|
| `lab` | 256×256, 16 colours | The Movement Lab floor: same shape as `arena`, plain checkerboard so speed and distance are easy to read. |
| `arena` | 256×256, 16 colours | **2:1 isometric** room. Butano centres the map, so screen pixel (x, y) is map pixel (x+8, y+48). The floor is a diamond: world square with wx and wy each in −56…56 drawn at screen (wx − wy, (wx + wy)/2 + 8) from screen centre, i.e. 224×112 px, with 32×16 px floor tiles. Back walls rise 24 px from the two top edges; the front edges drop to a cliff and lava. Repeated 8×8 tiles are free, unique ones cost VRAM. |

Every painted 512×512 or scrolling 1024×512 room also needs a collision mask,
`rooms/<room>.collision.png` (or `art/rooms/` for private art): flat green
floor, red pit, black wall, blue low solid, painted where things meet the
ground. Railings the hero walks behind are painted low for their whole drawn
height so the hero never appears to stand on them; ones the hero walks in
front of get a thin foot strip. Bridges without railings are simply floor.
The full rules are at the top of `scripts/room_masks.py`.

### Isometric Tilesets & Soft-Edge Transition Standard

All custom-tile isometric levels (`64×32` painterly diamonds assembled into
`512×512` or `1024×512` scrolling BGs) **must** follow these soft-edge rules:

1. **Always use custom hand-painted transition pieces between terrains.**
   Never butt raw flagstone, brick, water, or lava straight against meadow,
   sand, or dirt, and never fake transitions with procedural pixel-math curbs
   or etched outlines. Every terrain boundary needs dedicated 4-side transition
   tiles (NW, NE, SE, SW — mirrored via horizontal flip where symmetric) plus
   corner tiles where materials turn (e.g. stone-to-grass tufts, windblown
   sand-over-flagstone drifts, 4-side riverbanks, cooled magma crusts).
2. **Eliminate sawtooth outer perimeters with rim & V-notch bridge tiles.**
   Screen-aligned edges cut diagonally across the 2:1 isometric `(u, v)` grid,
   which creates jagged diamond teeth if left raw. Always pair outer rim tiles
   with **screen-aligned V-notch bridge tiles** on the recessed border step
   (`u + v = min - 1 / max + 1` for North/South rims, `u - v = ±(max + 1)` for
   West/East rims) so canyon cliffs, forest borders, and sanctum walls form
   continuous, organic silhouettes with zero comb artifacts.
3. **Break up repetition with hand-painted variants and soft feathering.**
   Paint at least 3+ variants (plus horizontal flips) for base ground and
   hazard tiles. Feather secondary overlays (dirt trails, dappled shade,
   stepping stones, ash/sand drifts) softly into the base floor so individual
   diamond seams never read as a grid.
4. **Bake soft edge shadows into 4-bank GBA multi-palettes.**
   Export tiled arenas as 8-bit indexed BMPs with **4 × 16-color palette
   banks** (`100% sunlit`, `90% penumbra`, `78% shade`, `62% deep border`) and
   `"bpp_mode": "bpp_4"` in the companion `.json`. Because each `8×8` tile
   selects its bank via the upper nibble, smooth border shading costs **zero**
   extra VRAM tiles and avoids harsh single-step shadow bands.
5. **Keep Z-sorted depth & moving terrain as shared-palette OBJ sprites.**
   Bridge railings, foreground arch rims, and rising/moving causeway slabs
   should be rendered as Z-sorted sprites sharing an existing OBJ palette
   (e.g. `destructibles.bmp`) so characters naturally pass behind or in front
   of them at zero extra palette cost.
6. **Stay within GBA tile budget and visually verify.**
   Keep unique `8×8` hardware tiles `<= 880` (ideally `< 600` so no lossy tile
   merging occurs), and visually inspect both the full assembled room BMP and a
   live GBA harness screenshot before committing.

## Sound effects

8- or 16-bit mono WAV, short. Names: `sfx_slash`, `sfx_hit`, `sfx_dash`,
`sfx_hurt`, `sfx_ember`, `sfx_boom`, `sfx_select`. Put replacements in
`art/audio/`. Music isn't in yet; it will be `.xm`/`.mod`/`.s3m`/`.it` tracker modules.

## What we'll want next (from the reference study)

The reference archive shows what a full cast of this genre needs, so plan for:

- **Hero, per facing:** idle, walk (4–6), dash, 3-hit attack combo, special
  cast, hurt, death. Plus a transformed "NG+" form with the same set.
- **Slash/smear trails** as separate effect sheets (one per weapon).
- **Enemies:** ~4–6 types per biome, each with move, attack wind-up, attack,
  hurt/flash, death; palette swaps for elite variants (same pixels, new palette).
- **Bosses:** one per biome, 64×64 or built from several sprites, 4–8 poses.
- **Per biome:** arena tiles, wall, hazard (lava/spikes), door/portal.
- **UI:** font, boon icons, currency icons, portraits for boon-givers.
