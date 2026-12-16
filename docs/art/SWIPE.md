# Sword swipe study

The swipe is a separate original **64×64, eight-frame, 4bpp** sprite. It makes
the strike read beyond the physical blade while retaining the small hero body.
The strongest edge is ivory with a pale gold accent; cyan ribbons thin into
teal fragments. Transparency is palette index 0, and the effect owns a palette
separate from the hero. All eight frames occupy 16 KiB of raw tile data; a
single 64×64 frame occupies 2 KiB. The same animation now supports three earned
sizes; Small is the starting attack and Large retains the original grand sweep.

| Tier | Unlock during a run | Scale | Forward reach / half-width |
| --- | --- | --- | --- |
| Small | Starting attack | 0.80× | 38 / 26 px |
| Medium | First Wide Arc reward | 1.20× | 58 / 38 px |
| Large | Second Wide Arc reward | 1.65× | 79 / 53 px |

These are projected hit-ellipse dimensions from the emission pivot, before
adding enemy radius. Each reward advances one size, including Stokes; Wide Arc
does not roll multiple ranks from rarity. Large is the cap, then Wide Arc leaves
both reward pools. Size resets to Small on a new run, and persists between rooms.

`npm run art:swipe` builds the asset and synchronized SE attack study under
`build/attack-art/`. `npm run art:preview` serves it at
`http://127.0.0.1:8071/attack`; `attack.gif` is the portable fallback. The viewer
supports all three sizes, half speed, frame scrubbing, effect on/off, and a
range guide. Small is the default. `/attack/tiers` compares all three together.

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
strikes at all three capped sizes fit the small quarters. The padded versions
remain available for future effects beyond 1.7×. The live effect occupies
2 KiB of sprite tiles; all exported quarter sheets use 80 KiB in ROM.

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
`npm run test:slash-tiers` acquires both Wide Arc ranks through the real reward
UI, verifies the visual and hit dimensions, checks the cap and confirms a fresh
run resets to Small. L's debug reward cycle now includes Hearth after
Cinder, Spark and Stoke, so both ranks can be previewed during playtesting.
