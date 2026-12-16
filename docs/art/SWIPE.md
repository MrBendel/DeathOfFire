# Sword swipe study

The swipe is a separate original **64×64, eight-frame, 4bpp** sprite. It makes
the strike read beyond the physical blade while retaining the small hero body.
The strongest edge is ivory with a pale gold accent; cyan ribbons thin into
teal fragments. Transparency is palette index 0, and the effect owns a palette
separate from the hero. All eight frames occupy 16 KiB of raw tile data; a
single 64×64 frame occupies 2 KiB. The grand version renders that sprite at
**1.65× scale**, making its visible sweep roughly three hero body heights
across without adding source tiles. The compact size remains available in the
viewer for comparison.

`npm run art:swipe` builds the asset and synchronized SE attack study under
`build/attack-art/`. `npm run art:preview` serves it at
`http://127.0.0.1:8071/attack`; `attack.gif` is the portable fallback. The viewer
supports compact/grand size comparison, half speed, frame scrubbing, effect
on/off, and a proposed range guide. Grand is the default.

The built-in image-generation prompt is saved as `swipe-prompt.txt`; source and
provenance are in `art/source/vfx/swipe/v001/`. `swipe.json` fixes the palette,
source grid, common emission pivot, and timing. The converter preserves the
pivot instead of centering each frame's changing silhouette. Effect art points
east; the SE preview rotates it clockwise 27 degrees to match our isometric
direction table. Its emission point is attached just ahead of the hero's hand.

| Phase | Effect poses | Timing relative to hero attack, at 60 Hz |
| --- | --- | --- |
| Starter | 0 | Tick 5, as the blade comes up |
| Cut | 1–2 | Tick 6 accelerates; ticks 7–9 hold the broad bright peak |
| Follow-through | 3 | Ticks 10–11, a narrowing crescent |
| Breakup | 4–5 | Ticks 12–15, trailing lines and fragments |
| Last wisps | 6–7 | Ticks 16–19; disappear at tick 20 |

The hero holds source tick 7 for two extra display ticks, so her cutting pose
stays connected to the three-tick bright peak. Her recovery resumes afterward.
The proposed damage window is ticks **[6,11)**, matching attack poses 3–4 with
that hold. At grand scale, the peak reaches about 77 screen pixels from its
pivot; its guide is 79.2 pixels (48 before scaling). Fading trails are visual
recovery and should not keep dealing damage. These screen-space measurements
are for reviewing the art, not world-space collision values.

The grand swipe is now installed in the live game using new `slash_grand`
asset names. `npm run art:install` exports four 32×32 quarters and matching
64×64 padded versions, all sharing one palette and one affine matrix. Normal
strikes use the small quarters; Wide Arc switches to padded versions to keep
the growing tips inside hardware bounds. Only one set is resident at a time.
The baseline effect occupies 2 KiB of sprite tiles; upgraded padded quarters
occupy 8 KiB. All eight quarters' animation sheets together use 80 KiB in ROM.

`src/dof_run.cpp` now plays the full 20-tick hero attack and eight-frame swipe,
locks aim for each swing, and uses the same projected direction/scale for a
front-facing half-ellipse hit area. It damages enemies and destructibles only
on ticks [6,11), retains one-hit-per-enemy-per-swing behavior, and scales with
Wide Arc. Dash cancels the swipe. The two extra hold ticks affect the hero pose
and bright peak; the rest of the game keeps updating. Five drawn attack/ready
facings now match the swipe, with west mirroring; see `DIRECTIONS.md`.
Run/dash/death still use SE art with mirroring pending their directional pass.

`scripts/tests/test_attack_preview.py` checks onset/ending and the rotated
pivot. `scripts/tests/test_attack_viewer.mjs` checks the interactive art viewer.
`npm run test:combat` exercises the actual built ROM, and runtime asset tests
verify quarter reconstruction and unclipped affine bounds at all aim angles
and the maximum obtainable Wide Arc scale. The headless tests also check real
enemy damage, dash cancellation, and the complete death animation.
