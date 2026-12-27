# Wren — white-haired bow warrior (working name)

Status: playable fourth warrior, variant 4. Walk to Wren at the northwest
side of the campfire and press A to switch. Selection persists in the existing
save field; the retired palette-swap slot 1 stays retired.

She has a two-pose standing idle, six-pose side/rear/down runs, hurt, dash,
fall and four defeat poses. At camp she sits braiding a cord through six
poses with her bow stowed. Runtime body art has 54 frames at 32x32, anchored
at 16,29. Original masters and exact built-in imagegen prompts are in
`art/source/hero_wren/v008-runtime/`; the approved jumping fan is in v007.

Press A for three singles then a jumping five-arrow fan; one follow-up press
can be buffered. Holding A does not repeatedly fire. R currently provides
the same bow trigger, pending a distinct secondary design. Singles take 12
ticks and release at 7; the fan takes 16 and releases at its 8px apex on tick
8. Movement remains available while shooting and B cancels the draw into a
dash. Released arrows continue after a dash.

Arrows deal half the base melee damage (rounded up, minimum 1), with existing
damage/crit/strike effects applied through the usual hit path. Each volley can
affect a victim only once, including blocked armor reactions and late fan
arrows arriving after a subsequent shot. Arrows use two swept collision
samples per tick, stop at walls/props and expire after 100 world units.
The pool holds at most 12 arrows; visual angles are baked, with no per-arrow
affine matrix. The green bow snap uses at most two optional 64x32 halves,
one additional palette and a 96-tile gameplay reserve. Arrows reuse the body
palette. Room changes, falls and defeat clear bow resources.

Rebuild art: `npm run art:wren:install`; build ROM: `npm run build`;
verify: `npm run test:wren`. Native screenshots and the portable gameplay
combo are under `build/wren-rom/`. Camp, Sai and Rose regressions also pass.
The locomotion master contains semitransparent gutter remnants: conversion
uses alpha threshold 200. Native frames were inspected and have no opaque
border pixels or clipping; source-boundary notices remain in the report.

The following sections retain the original design studies and their limits
at the time each preview was produced.

## Combat identity

**A → A → A → A: single arrow, single arrow, single arrow, five-arrow fan.**

Single arrows start at roughly half the melee warriors' damage in exchange
for long reach and fast travel. The fan rewards positioning against crowds;
each enemy can take only one hit from the whole fan, including at point-blank
range. Do not turn five overlapping arrows into five times the boss damage.
Keep movement available while shooting. Singles stay grounded; the approved
fourth-shot fan now includes a quick tucked-knee jump.

Prototype values to test later, not implemented statistics:

| Property | Initial direction |
| --- | --- |
| Normal chain | Three separate quick single-arrow attacks |
| Fourth press | Five-arrow fan at -24,-12,0,12,24 degrees around aim |
| Damage | About50% of melee per damaging arrow; tune upgraded scaling separately |
| Range | About100world units, constrained by walls and props |
| Flight | Fast physical travel, not hitscan or a magical beam |
| Movement | Keep directional movement; only a short draw accent |
| Input | Existing press/buffer rhythm, one follow-up queued; held A does not auto-combo |
| Aiming | D-pad facing with restrained aim assist, using the existing ranged feel |

Ranged attacks should remain responsive at close range. No mandatory minimum
shooting distance, lengthy charge on every shot, or bow winding up twice.
R's distinct ability is not chosen in this concept pass.

## Original visual design

- Compact adult adventurer proportions matching the current32px warriors.
- Solid bright white hair mass, warm tan skin and a calm, alert expression.
- Deep teal scarf with a clear trailing shape; hood down so the hair reads.
- Practical ivory/sand tunic, dark trousers and brown leather bracers/boots.
- Small curved wooden bow, visible string and a compact quiver.
- Physical ivory/gold arrows with shaft, arrowhead and fletching.
- Full draw uses a straight bow arm and the other hand at the cheek; the pose
  must read as archery rather than a reused dagger or melee stance.
- Fan release gets a wider grounded stance, torso rotation and scarf motion.
  The final approved version adds a tucked-knee jump to the fan.

The white hair distinguishes the character from cyan Sky, red Sai and pink
Rose. Teal can sit within the forest palette while the ivory/gold projectile
silhouette stays readable against foliage. Avoid a broad glow cloud that
turns the arrows into a flame attack.

Source: `art/source/hero_wren/v001-concept/`, including exact built-in imagegen
prompt and provenance. The four source cells explore ready idle, full draw,
single-shot release and fan release. The concept embeds arrows to communicate
the action; production body art and projectile/effect art must be separate.

The32px ready/draw scale study is saved at
`build/hero-wren/warrior-comparison.png`, alongside Sky, Sai and Rose. Rebuild
with `npm run art:wren:concept`. `docs/art/hero-wren.json` defines the fixed
RGB555 palette and body anchors; `build/hero-wren/native/` contains the two
4bpp candidate frames and conversion report. Native-frame validation found
no empty or clipped frames. The two release/fan source cells are intentionally
excluded from this body-only conversion, with that omission recorded in
`build/hero-wren/review.json`. No playable roster, existing graphics or ROM
behavior is changed by this concept builder.

## Shooting-combo art study

Original masters are in `art/source/hero_wren/v002-shots/`: six single-shot body
drawings, six fan body drawings, and a standalone physical arrow. Exact
built-in imagegen prompts and SHA256 provenance are saved beside them.
`docs/art/hero-wren-shots.json` provides32px anchors, the shared palette,
timings, the five projectile directions and the preview schedule.

Rebuild with `npm run art:wren:shots`. Preview outputs:

- `build/hero-wren-shots/combo.gif`: full native240x160 forest composition at2x,
  normal playback. This is composited art, not a ROM gameplay capture.
- `combo-slow.gif`: the same study at half speed.
- `body.gif`: enlarged body-only motion.
- `attack_single/` and `attack_fan/`: six-frame32x32 4bpp candidates and reports.
- `wren_arrow.bmp` plus JSON/PNG: five baked directions on16x16 canvases.
- `review.json`: release schedule, arrow counts and native conversion findings.

Single shots take12ticks, releasing at tick7. The fan takes16ticks, releasing
at tick8. The full study starts normal shots at12,24,36 and the fan at48, so
arrows leave at19,31,43 and56. Exactly1+1+1+5 arrows are emitted per2.4-second
review loop, with no second partial combo before the loop wraps. Body feet
stay registered at16,29; the extra finisher motion is torso/scarf follow-through.

The body does not contain flying arrows. The independent arrow master was
made deliberately broad at its head and fletching so it survives reduction.
It is resized to a14x5 footprint on a16x16 canvas, bound to the active body's
outline/gold/ivory palette roles, then rotated into the five fan directions.
No new projectile palette bank is implied by this art binding. The prototype
flight speed is6screen pixels/tick over17ticks; maximum overlap is six live
arrows (the previous single shot plus five fan arrows). A conservative future
allocation model is16 body tiles plus at most24 arrow tiles before sharing;
this is an art budget estimate, not a measured runtime memory result.

Both body clips pass native conversion with no empty, clipped, duplicate or
source-boundary findings. Damage, victim deduplication, obstacles, aim assist
and actual movement while attacking remain gameplay work; they are not
simulated by this visual study. No existing ROM sprite or behavior is replaced.

## Bow wind study: initial soft pass

The initial release-gust pass is retained for comparison. Rebuild it with
`npm run art:wren:whoosh:soft`. Its previews are
`build/hero-wren-shots/combo-whoosh.gif` and `combo-whoosh-slow.gif`. The earlier
`combo.gif` remains the comparison without gusts. These are composited art
studies, not ROM gameplay captures.

Masters, exact built-in imagegen prompts and SHA256 provenance are under
`art/source/hero_wren/v003-whoosh/`. The final fan master was edited to remove
three arrow-like interior streaks; the center is clear for the five actual
projectiles. The initial version and the edit prompt are retained beside it.

`docs/art/vfx-wren-whoosh-soft.json` preserves its two six-frame effects:

| Effect | Native canvas | Timing at60Hz | One streamed frame |
| --- | --- | --- | --- |
| Single-shot ribbon | 32x16 | 1,1,2,2,2,2ticks (10total) | 8tiles /256bytes |
| Fan curls | 64x32 | 1,1,2,2,3,3ticks (12total) | 32tiles /1024bytes |

`scripts/build_wren_whoosh.py` reduces the masters with BOX, alpha128 and the
same Wren palette's gold, teal and ivory roles. The single effect's central
vertical source window is framed tightly so the curve survives reduction.
Both exports are uncompressed4bpp sheets under `build/hero-wren-whoosh/`,
total7.5KiB of tile drawings. All twelve reduced frames remain nonempty.

Later frames have a baked X cut progressing from the left/rear toward the
right/front tips. They do not fade as a complete translucent object. The
source drawings supply the curved shape changes; the native cut enforces
the requested trailing-end-first disappearance. No body pixels are changed.

The gust origin stays at the bow release, while arrows travel independently.
Wind is composited after the body and before the arrows. A single release
gets the small ivory/teal ribbon; the fourth release gets two wider curls
with an open center. The scarf follow-through is already in the approved
body clip. Wind can remain briefly after that body pose returns to ready.

The effects preview samples every authored tick, including the one-tick snap,
and includes a half-speed view. Its release list remains19,31,43,56 with
exactly1+1+1+5 arrows and at most six live arrows. The larger effect adds
32resident tiles to a future allocation model, sharing the body palette;
runtime admission and hardware memory tests remain integration work.

## Archived bow wind visibility revision

The soft ribbons were difficult to see against the stone and foliage compared
with the other warriors' effects. That revision used a dark teal border,
broader teal/mint bands, a bright ivory rim and longer follow-through. The
fan has a larger vertical sweep than the single ribbon and keeps an empty
central corridor for the five arrow sprites.

Those masters and exact built-in imagegen edit prompts are under
`art/source/hero_wren/v004-bold-whoosh/`, with hashes of their source parents.
The initial soft masters and previews are preserved. The bold wind registry is
`docs/art/vfx-wren-whoosh.json`; `npm run art:wren:whoosh` now exports:

- `build/hero-wren-shots/combo-whoosh-bold.gif`
- `build/hero-wren-shots/combo-whoosh-bold-slow.gif`
- `build/hero-wren-shots/review-whoosh-bold.json`
- Native4bpp effect sheets and a report under `build/hero-wren-whoosh-bold/`.

| Current effect | Native canvas | Timing at60Hz | One streamed frame |
| --- | --- | --- | --- |
| Single ribbon | 64x32 | 1,2,3,3,3,2ticks (14total) | 32tiles /1024bytes |
| Fan curls | 64x64 | 1,2,4,4,4,3ticks (18total) | 64tiles /2048bytes |

The peak single drawing increases from41 to528 opaque native pixels; the
fan's broad strokes and full-height canvas make its release more prominent.
They retain the same body palette, now bound to deep teal, teal, mint, ivory
and gold roles instead of the low-contrast bone fill. This is new original
effect artwork and native framing, rather than a translucent glow enlargement.

Each new release replaces any lingering tip from the preceding gust, keeping
at most one wind sprite active. The source drawings and baked left-to-right
tail cut preserve the erosion motion. Body art, shot timing and the1+1+1+5
projectile sequence are unchanged. The larger fan's64 tiles are a future
runtime allocation estimate, not a hardware test result; the effects remain
part of an art preview.

## Green flashes: current effect exploration

Jumping fan refinement: `npm run art:wren:jump-fan` produces
`build/hero-wren-shots/combo-jump-fan.gif` and `combo-jump-fan-slow.gif`.
Original six-pose crouch/takeoff/draw/release/landing/recovery art is under
`art/source/hero_wren/v007-jump-fan/`, generated with the built-in imagegen tool
using Wren's original fan sheet as the identity reference. Exact prompt is
saved alongside the master. Native conversion has no clipping findings.
Only the fan jumps, with an 8px scripted apex at its existing release tick 8.
Fan arrows and paired green flashes originate 8px higher and then keep their
release height during flight. Shadow stays on the ground and narrows in air.
The three singles and 1+1+1+5 arrow count are unchanged. Art preview only.

Latest refinement: `npm run art:wren:green-snap`, preview
`build/hero-wren-shots/combo-green-snap.gif` (and `-slow.gif`). Uses the same
original v006 art with a faster full-shape release and closer symmetry:
single gap 5px, duration 7 ticks, travel 12px; fan gap 11px, duration 11 ticks,
travel 30px. The earlier traveling version remains available below.
`vfx-wren-green-snap.json` records the frame order, timings and offsets.
This is a timing/compositing refinement, with no new generated master or ROM changes.

The current study replaces the alternating gold arcs with a symmetric pair of
original green flashes. Both move straight along the arrow axis at 6 native
pixels per tick. The lower flash mirrors the upper exactly; the fan uses a
longer pair with wider spacing. Tails clear from back to front. Physical arrows
remain separate and draw over the flashes. Shot timing and the 1+1+1+5 arrows
are unchanged.

Rebuild with `npm run art:wren:green-flashes`. Preview files are
`build/hero-wren-shots/combo-green-flashes.gif` and its `-slow.gif` version.
The original imagegen sheet, exact prompt and source hash are recorded under
`art/source/hero_wren/v006-green-flashes/`. The manifest is
`docs/art/vfx-wren-green-flashes.json`.

Native frames are 32x16 for singles and 64x32 for the fan, six frames each,
using a shared 16-entry green palette including transparency. Two mirrored
instances share frame graphics: 8 or 32 live tiles respectively, plus one
planned FX palette bank. These are art budget estimates, not measured runtime
allocations. This pass is a composited preview and is not installed in the ROM.

## Sai arc study: earlier exploration

The wind-ribbon approach was rejected. This study reuses the **actual approved
Sai native arc frames**, rather than generating another variation on those
ribbons. There is no new image-model output in this pass. The original Sai
art was generated for this project; its master and original prompt remain at
`art/source/vfx_tiger_claws/v004-ring-swipes/`.

Rebuild with `npm run art:wren:arcs`. The full field previews are
`build/hero-wren-shots/combo-sai-arcs.gif` and `combo-sai-arcs-slow.gif`.
The closer views are `combo-sai-arcs-close.gif` and
`combo-sai-arcs-close-slow.gif`: a128x96 native crop enlarged3x, matching the
format of the approved Sai animation studies. These are composited art previews.

`scripts/wren_sai_arcs.py` reconstructs the unchanged64x64 arc drawings from
the existing `graphics/sai_ring_back.bmp` and `sai_ring_front.bmp` halves.
Geometry, source palette, growth and six-step angular tail erasure are kept
exactly as installed for Sai. Original source hashes are recorded in
`build/hero-wren-sai-arcs/review.json` and the version005 Wren provenance.

The three single releases trigger **left, right, left** at ticks19,31,43.
The one fan volley triggers a left arc at56 and an overlapping right arc at58.
That second cosmetic sweep does not add a shot: there are still exactly
1+1+1+5 arrows, with both fan arcs belonging to volley3.

The ellipse center is fixed at72,94 in the native study,12px in front of the
body's root and12px above the foot anchor. It does not drift forward with the
arrow, rotate as a sprite, pulse in scale or uniformly fade. The far half is
behind the body and the near half is in front, making the sweep belong to
Wren's release rather than a separate floating missile. Physical arrows draw
over the effect and then continue beyond it. Terminal frames are transparent.

Left and right each use the same nine Sai frames with durations
2,2,4,1,1,1,1,1,1. A new event on a side replaces its preceding tail; at most
two arcs/four64x32 halves are present. The original Sai palette is deliberately
retained for the direct comparison, alongside Wren's body palette. Fixed GIF
quantization reserves both sprite palettes to prevent background shimmer.
Future runtime cost would be up to128 effect tiles for two complete arcs,
plus the body/arrows. This is not a measured Wren VRAM result or an integrated
playable move. Palette binding and admission guards remain production work.

## Original production plan (essentials now implemented)

First review the concept at32x32 alongside current warriors. Then author idle,
directional run, full draw/release, fan release, death, fall and camp activity.
Rear shooting and bow-hand anatomy need their own drawings. Keep the body
foot anchor at16,29 and avoid exaggerated running bounce.

Native body art should reuse one15-color opaque palette plus transparency;
projectile ivory and gold should bind to that same palette. Start the arrow
sprite at16x8 or8x16, with baked direction frames instead of a new affine
matrix per arrow. Flight trails and fan accents stay separate and bounded.

Each shot/fan gets one volley identity. Record a victim's first collision
with that volley, consume colliding arrows, and prevent duplicate damage
from its remaining arrows. Closed Sir Scrape armor must block arrows before
damage/crit/status rolls, with at most one shove from a fan. Do not route A's
arrow through the extend/return knife logic or accidentally attach a chain.

The fourth warrior will need a registry entry, camp seat, save compatibility
and ranged attack profile. Current camp arrays include legacy hero IDs and
must be generalized before adding another ID. Switching warriors must clear
projectiles and effect handles. Camp-idle idea: braiding a spare cord, with
the bow stowed, keeping the existing relaxed weapon-free camp presentation.
