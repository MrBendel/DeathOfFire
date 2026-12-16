# Directional hero attacks

The previous north swing selected the southeast body clip while the swipe aimed
north. The hero now has **five drawn attack facings**: S, SE, E, NE, N, each with
eight poses. SW, W and NW mirror the corresponding right-facing poses. The
upright character is never rotated to obtain another direction.

North is a full back view: back of cyan hair, ochre mantle, shoulders and heels,
with arms/blade extending away from the camera. NE uses a rear three-quarter
view; E uses profile; S shows the front. The north cut was refined to point
more directly up, and two east sword poses were shortened to stay within their
source cells. All poses share the original 15-colour palette and calibrated
ground pivot at GBA scale.

## Runtime layout

`graphics/hero_ash.bmp` now contains 60 frames. The original 0–23 layout is
preserved, including SE attacks, movement, dash, death, and the SE hit flash.

| Facing | Eight attack frames | Hit silhouette |
| --- | --- | --- |
| S | 24–31 | 56 |
| SE / mirrored SW | 8–15 | 23 |
| E / mirrored W | 32–39 | 57 |
| NE / mirrored NW | 40–47 | 58 |
| N | 48–55 | 59 |

Directional ready poses use the first frame of each attack clip. SE retains
its two-frame idle. Run, dash and death still use the approved SE source art
with mirroring; they need their own directional production pass next.

`hero_avatar::update` receives both locked attack direction components.
`combat_art::facing_attack_start` and `facing_flash_frame` are generated from
the exporter. Body pose, hit silhouette, swipe direction and hit area agree
during a swing, including when the player moves another way. The common
20-tick attack and impact-hold timing remains intact. The 60 frames occupy
30 KiB of raw tiles in ROM; only required frames are loaded for drawing.

## Sources and review

Built-in imagegen extended the existing original cyan-haired character; an
edit then corrected sword containment and the north cut. Exact prompts are
[`hero-attacks-prompt.txt`](hero-attacks-prompt.txt) and
[`hero-attacks-edit-prompt.txt`](hero-attacks-edit-prompt.txt). The first atlas
is retained in `art/source/hero_ash/v004-directions/attacks.png`; the corrected
source is `art/source/hero_ash/v005-directions/attacks.png`, with prompt/tool
provenance beside it. `hero-attacks.json` records the grid, shared palette,
scale, anchor calibration, and four new clips. SE retains its approved source.

Run `npm run art:install` to export the combined runtime sheet and timing data,
then `npm run art:swipe` to update the synchronized preview. The preview at
`http://127.0.0.1:8071/attack` starts on North and supports all eight facings.
Its GIF is now the north swing; `build/attack-art/directions.png` compares the
five drawn facings at impact. The gameplay server at port 8080 serves the
updated ROM.

ROM regression checks assert the body's actual frame range and locked aim
for all eight directions, plus a north swing while movement input turns SE.
Asset checks verify five distinct ready drawings, complete attack clips,
matching hit-silhouette masks and a single shared palette. The converter also
rejects clipping and source-cell bleed before installation.

## Isometric projection comparison

`npm run art:angles` creates a preview-only eight-angle study at
`http://127.0.0.1:8071/angles` and `build/isometric-angles/angles.gif`.
It rotates the swipe in the world plane, then compresses the vertical screen
axis by 0.5, preserving the emission pivot. The character stays upright.
With equal world reach, E/W are 100%, N/S 50%, and diagonals about 79%.
The interactive projection selector compares this with the earlier flat
rotation. The game still uses the earlier transform; adopting the projected
effect will also require updating its affine transforms and hit area together.
