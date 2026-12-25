# Human sai fighter exploration

Human counterpart to the feral tiger candidate: adult athletic male, tan skin,
wild scarlet-red hair, dark teal vest with cream collar, ochre sash, plum
trousers, wrist wraps and brown boots. Paired hand-held steel sai replace the
claw gauntlets; each has a long straight central spike and two shorter hooked
guards. Human anatomy throughout, with no animal ears, tail or skin stripes.

Concept master, exact generation prompt and provenance:
`art/source/hero_sai/v001-human-concept/`. This is a separate exploration;
tiger sources, approved ring-swipe studies and game characters are preserved.
The established two-hit sweeps and small-hop spin provide the animation
direction. This is a separate candidate, without gameplay integration.

## Combo and spin study

The approved human concept now has two original body-only eight-frame sheets,
with exact prompts and provenance in `art/source/hero_sai/v002-combo-spin/`.
The combo uses a forehand sweep, reverse sai strike, wrist flourish and return
to guard. The hop-spin has separately authored side/back/opposite-side views;
no HFLIP is needed. Sai remain hand-held, with straight central spikes and
short recurved guards, throughout the poses.

Manifests: `hero-sai-combo.json`, `hero-sai-spin.json`. Rebuild:
`python scripts/build_sai_preview.py`. Both export32 x32 at15 opaque RGB555
colors; hair gets its own palette color. The existing ring-swipe master
is reindexed to this shared palette, retaining its fixed ellipse and mirrored
rear-to-tip erasure. Tiger sources and previews remain available.

The shared preview rig is `build_tiger_spin_preview.main`, parameterized for
source manifests, output and display labels. Default tiger output is preserved.
Normal and spin clips each last17 ticks; a two-tick link joins them. Spin peak
hop is4px, with an optional eased8px right /4px down burst; body, shadow and
spin arcs follow the same root. Normal arcs keep the approved forward placement.

Outputs under `build/hero-sai-red/`: `combo-spin-forward.gif` for the full sequence,
`hop-spin-forward.gif` for the finisher, and `-slow.gif` counterparts. Stationary
variants are also generated. Native conversion has zero combo findings and
two source-cell edge findings in spin poses2/3 (extended sai); there are no
native canvas clipping or empty-frame findings. VFX conversion has zero findings.
Each body atlas is4,096 raw tile bytes; stream only current body/VFX frames.

The initial preview is retained for comparison; runtime integration is described
below. Final hand cleanup of some weapon-tip source boundaries remains useful.

## Bright scarlet revision

The latest concept, combo and spin masters are in
`art/source/hero_sai/v003-bright-red-hair/`, with exact recolor prompt and
per-asset parent/provenance. Hair was edited with imagegen to saturated scarlet,
crimson shadows and coral highlights. Native palette slot10 is now#f03838,
replacing copper#c85828; no additional palette slots are needed. The two current
manifests consume these edited masters. Choreography, hop, forward movement,
ring geometry and tail-erasure timing retain the approved preview settings.
Earlier copper sources and `build/hero-sai/` previews remain for comparison.

## Playable ROM character

Sai is variant2 in the saved roster, selected by approaching his place at the
campfire and pressing A. Sources in `v004-runtime-poses/` add front/back/down
movement, idle, fall, death, throw and rear attacks. `install_sai_art.py` installs
`graphics/hero_sai` (56 native32px frames), `sai_weapon`, and two64x32 streamed
ring halves. Two normal presses chain into the third-press17-tick hop-spin;
the four-pixel hop, small forward lunge and rear-to-tip erasure are retained.
Damage windows and collision-aware travel now run in `dof_run.cpp`.

Only current frames occupy VRAM: body16tiles, at most four32-tile effect halves.
Effects preserve96tiles of reserve for gameplay sprites and fail optionally
instead of exhausting VRAM. Body, weapon and rings share one palette.
The book/whittling camp art is separate: his idle at the fire shows woodworking,
with the sai put away. Selected hero persists without changing SRAM layout.

`npm run art:sai:install` regenerates runtime art; `npm run test:sai` checks
actual button-driven selection, persistence, strikes, spin, cancellation,
returning weapon and repeated effects. Campfire handover tests are separate.
