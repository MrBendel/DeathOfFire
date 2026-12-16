# Original hero art: reference study and first production experiment

The approved southeast-facing cyan-haired hero and grand swipe are now playable.
Idle, six-frame running, attack, death, dash, and a derived hit silhouette use a
new runtime sheet. The original source is retained privately; reference
pixels stay in the ignored `assets/` archive and local study output. Body art
has five attack/ready facings with west mirroring. Run/dash/death still use SE
with horizontal mirroring for left. Movement and swipe aiming work in all eight
directions; see [`DIRECTIONS.md`](DIRECTIONS.md) for the current 60-frame layout.

## What the extracted assets actually show

These observations come from `assets/field/*/metadata.json`,
`assets/battle/*/metadata.json`, their transparent animation strips, and palette
swatches. Run `python scripts/study_character_art.py` to reproduce the report,
contact sheet, and palette survey in `build/art-study/`. It inventories seven
field sets and nine battle sets, including the dragon forms.

| Field character | Idle drawings per facing, slots 0–4 | Walk drawings, slots 5–9 | Run drawings, slots 10–14 |
| --- | --- | --- | --- |
| Ryu | 1 | 6 | 6 |
| Nina | 1 | 6 | 6 |
| Cray | 1 | 6 | 8 |
| Scias | 1 | 6 | 6 |
| Ursula | 1 | 6 | 10 north, 7 for each other facing |
| Ershin | 1 | 6 | 8 |
| Fou-Lu | 1 | 6 | 6 |

The field layout supplies N, NE, E, SE, S. The archive README identifies the
remaining three facings as horizontal mirrors. This matches our existing
five-facing renderer, whose sheet order is **S, SE, E, NE, N**.

Ryu's walk sequences use six duration-5 entries; runs use six duration-3
entries. This establishes their relative cadence without assuming the original
interpreter's tick rate. Battle Ryu's sword animation 1 has 10 stored drawings,
and animation 23 has 11. These are specific examples, not a universal attack
frame count. Animation 25 stores 14 trail cells while its sequence references a
subset, so storage count alone does not describe what plays on screen.

The battle strips are unlabeled by action. Ryu animation 10 is a visual
collapse/hurt candidate with 8 stored cells. We have **not established a
canonical death clip** from the metadata alone. Our six-pose falling death is
an original action-game design choice. The study preserves raw timing pairs
and flags values >=128 and out-of-range frame references; it does not pretend
these control-like values are normal durations or silently clamp them.

## What to carry into our own art

- **Silhouette first.** Large trousers, mantle edges, head shape, and the weapon
  explain the pose without texture. Leave air between the legs and sword arm.
- **Related colour ramps.** Warm skin and ochres sit against plum/charcoal
  clothing; cream steel is a small high-value accent. Shadows change hue,
  rather than simply becoming black versions of the base colour.
- **Uneven timing and strong key poses.** Anticipation, an abrupt cutting pose,
  then a longer recovery communicate weight. More drawings are not automatically
  smoother or more readable.
- **Secondary motion with restraint.** A mantle and tied hair lock can lag the
  torso. Avoid small moving details that turn into flickering single pixels.
- **A shared world pivot.** The extraction includes anchors, not merely bounding
  rectangles. Preserve that reference through movement, airborne poses, and
  falling; per-frame bottom alignment would erase the motion.
- **Separate effects.** The archive includes separate slash trails as well as
  weapon drawings. Keep our large slash VFX separate so the body fits 32×32.

These are visual observations and adaptation decisions, not a reconstruction
of Capcom's original authoring tools. High-resolution generation and reduction
are **our experiment**, not a claim about how BoF IV was drawn.

## Hero and animation blocking

Working concept: an ash-covered swordswoman with a short dark bob, a short
split ochre mantle, plum/charcoal clothing, wrapped arms, and a short pale steel
blade. The design uses large costume masses so it can survive reduction.
The exact built-in image-generation prompt is saved in `hero-se-prompt.txt`.

| Clip | New drawings per facing | Pose plan | First-pass playback at 60 Hz |
| --- | ---: | --- | --- |
| Idle | 2 | Rest → breath/mantle lift | 24, 24 ticks; loop |
| Run | 6 | Left contact → compress → pass/flight → right contact → compress → pass/flight | 3 ticks each for review; runtime should advance by distance |
| Attack | 8 | Ready → coil → raise → cut → follow-through → recoil → recover → ready | 3, 2, 1, 1, 2, 3, 3, 3 ticks; 300 ms total |
| Death | 6 | Stagger → buckle → kneel → fall → settle → still | 4, 5, 6, 8, 10, 30 ticks; hold final pose |
| Dash | 1 | Low forward lean, mantle streams back | Review hold only; motor controls duration |

The atlas has eight columns and four rows: idle in row 1 cells 0–1, run in row
2 cells 0–5, attack across row 3, death in row 4 cells 0–5, dash in row 4 cell 6.
Unused cells should be transparent. The manifest lists absolute cell indices.

The complete five-facing target would be **116 frames**: 110 action drawings,
five dash poses, and one derived hit-flash silhouette. At 32×32 and 4bpp this
is 59,392 raw tile bytes (58 KiB), before compression and metadata. This is a
ROM/content estimate, **not permission to load the whole set into OBJ VRAM**.
Only the needed frames should be resident; verify Butano's tile allocation
when integrating. The current SE experiment contains 23 frames / 11,776 bytes.

## Repeatable workflow

Install Python 3 with Pillow. Image creation uses the built-in image-generation
tool; the scripts are deterministic converters and need no API key.

1. **Study locally.** `python scripts/study_character_art.py`
   writes private reference images and machine-readable counts/palettes under
   ignored `build/art-study/`.
2. **Generate and retain originals.** Keep each attempt under
   `art/source/hero_ash/vNNN/`, with its prompt/provenance. Generate at large
   resolution with broad flat-colour clusters and transparent backgrounds.
   Lock the costume, camera, body scale, grid, and ground pivot. Expect to
   repair inconsistent poses; an image generator is not a skeletal animator.
3. **Describe, do not infer.** `hero-se.json` defines source file, grid,
   palette, target size, anchors, timing, pose names, and candidate hitbox
   events. The default source anchor is normalized within each cell. Optional
   `source_anchors` on a clip supplies one explicit normalized anchor per pose.
   Grid boundaries round independently for odd-sized generated atlases.
4. **Reduce at a consistent scale.** `python scripts/hero_art_pipeline.py docs/art/hero-se.json`
   writes candidate BMP + Butano JSON, a transparent PNG strip, `animation.json`,
   a contact sheet, and a self-contained `review.html` to `build/hero-art/`.
   Default scale fits one source cell into the target size; optional `scale`
   sets a fixed source-pixel multiplier. No pose is recentered by its bounds.
5. **Compare filters.** Use `--resample nearest`, `--resample box`, or
   `--resample lanczos`, with separate `--out` folders. BOX averages source
   coverage before palette mapping and is the current baseline for this
   smooth high-resolution source. Nearest is preferable for already-authored
   pixel sprites and for enlarging previews. Judge at 1× as well as 4×.
6. **Lock the palette across the whole character.** The manifest uses exactly
   15 opaque colours plus transparent index 0. All colours are multiples of
   eight for GBA channel precision. `palette_sources` records the character
   and slot behind every opaque colour: an exact snapped selection from Ryu,
   Cray, Scias, and Fou-Lu field swatches, recombined into a new palette.
   Generated RGB colours are nearest-mapped to that palette without dithering;
   each frame does not get a separately invented palette.
7. **Review motion and pixels.** Run `npm run art:preview` and open
   `http://127.0.0.1:8071/` for cyan or `/dark` for the original. This avoids
   opening the HTML as source text in an editor. Alternatively, open
   `build/hero-art/review.html` directly in a browser with JavaScript enabled.
   Select clips, pause/scrub, vary zoom and background, and show the world
   pivot. Run plays initially, and selecting a clip starts it automatically.
   Death holds its last pose. `motion.gif` is a portable animated fallback;
   its one-shot clips repeat with a final-pose hold so they can be reviewed.
   Check silhouette volume, foot sliding,
   leg alternation, blade length, dark-background contrast, and disappearing
   one-pixel features. Contact sheets alone cannot approve animation.
8. **Repair before promotion.** The converter flags source-cell edge contact,
   output clipping, empty frames, adjacent duplicate reduced poses, and artwork
   in unused cells. `--strict` rejects findings before writing. Edge contact
   can indicate a neighbouring blade leaking into another frame even if the
   final 32×32 canvas itself is not cropped. Automatic checks do not establish
   anatomical correctness or production readiness.

The first atlas required an edit to the third-row sword poses because they
crossed source-cell edges. Keep that version history instead of hiding it.
The generated poses still need an animator's review for identical body volume,
correct alternating run contacts, and coherent weapon travel.

## Cyan hair experiment

`hero-se-cyan.json` preserves the original animation plan and uses the separate
`art/source/hero_ash/v003-cyan/hero-se.png` recolour. Run `npm run art:hero:cyan`
to build its candidate and viewer under `build/hero-art-cyan/`. The exact edit
prompt is recorded in `hero-se-cyan-prompt.txt`. The dark-haired source and
manifest remain available for comparison.

The variant reserves three palette slots for dark teal, bright cyan, and pale
cyan. Those slots replace the plum clothing highlight, red lining, and middle
steel tone; the remaining cloth and steel ramps cover those materials. This
keeps the character at 15 opaque colours plus transparency. The new hair ramp
is an original adaptation, while the other colours retain their recorded
reference-swatch provenance. Check at 32×32 that the bright crown stays distinct
from the face, sword, and warm mantle throughout motion.

## Integration boundary

The first original enemy set and its movement/attack/death runtime are documented
in [`ENEMIES.md`](ENEMIES.md).

The separate swipe VFX and synchronized attack experiment are documented in
[`SWIPE.md`](SWIPE.md).

`npm run art:install` exports `graphics/hero_ash.bmp`, both sets of grand-swipe
quarters, and `include/dof_combat_art.h`. These new names avoid the private
legacy `hero`/`slash` overrides and work in CI without the private source repo.
The importer preserves the approved 23 poses plus a derived flash at 23, then
appends S/E/NE/N attack clips and matching hit flashes for 60 frames total.
Six run poses advance by distance over a roughly 24-unit stride. The live
20-tick attack includes the two extra impact-hold ticks, and damage is active
on ticks [6,11). Dash cancels the attack. Death plays all six poses and holds.

S, E, NE, and N attack art now uses the approved design as its identity
reference. Extend run/dash/death the same way next. Do not rotate the character
sprite or present repeated SE art as unique views.

## Validation

`python -m unittest discover -s scripts/tests -v` verifies anchor-preserved
bobbing, BMP palette round-trip, clipping/empty-source rejection, timing/cell
validation, odd atlas sizes, reproducible output, and exact palette provenance
when the private archive is present. Each conversion also invokes Butano's
BMP parser. `node scripts/tests/test_art_viewer.mjs` checks exported viewer
timeline behavior in a minimal DOM/canvas stub; it is not a browser rendering
test. The browser automation tool blocks local file URLs here, so actual local
viewer rendering still needs a manual check.

`npm run test:combat` runs the actual ROM through all eight aiming directions,
checks the complete swing and damage window, verifies real enemy hits, cancels
an attack into a dash, and waits for all six death poses. Screenshots and a
summary go to `build/combat-check/`. Runtime asset tests reconstruct the whole
swipe from both quarter sets and check opaque-pixel bounds at every aim angle,
including the largest Wide Arc scale available in a five-room run.
