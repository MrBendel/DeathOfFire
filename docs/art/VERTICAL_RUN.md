# Thief vertical run cycles

Straight down uses a six-frame front view, and straight up uses a six-frame
rear view. Sideways and diagonal movement retain the established mirrored
side cycle. All views share the distance-driven stride phase and gentler
cadence, so changing direction does not restart the run animation. Stopping
against a wall returns to the directional ready pose.

The two cycles use the existing heroine palette and native 32×32 frame size.
The combined [runtime atlas](../../graphics/hero_run_vertical.bmp) contains
twelve distinct poses (6 KiB of raw tile pixels). It replaces the current
body texture while running, adding no extra body sprite or palette slot.
Registered head pivots and a common floor baseline keep the new views level.
Movement speed, attacks, throws, falls and the low-hop cyclone are unchanged.

Built-in imagegen produced the original sources, using the existing original
heroine's directional attack sheet as the character reference:

- Down: [source](../../art/source/hero_ash/v016-run-down/run.png),
  [prompt](hero-run-down-prompt.txt), [manifest](hero-run-down.json).
- Up: [source](../../art/source/hero_ash/v018-run-up-size/run.png),
  [original prompt](hero-run-up-prompt.txt), [proportion correction](hero-run-up-size-prompt.txt), [manifest](hero-run-up.json).

The fixed source scale preserves pose proportions. Measured hair pivots
correct horizontal layout drift in the down-facing source; each direction
keeps one common floor line. The down-facing cell order places the opposite
leading leg in the second half of the loop. No per-pose scaling is used.

`npm run art:run` exports the atlas, native motion review, and registration
table. Preview: `/run` on the art server. `npm run test:walk` checks the actual
ROM's correct view selection, six-phase stride, steady head height, equal
directional cadence, preserved movement compensation and collision idle.

Sizing correction: the original north run had an undersized head and narrow torso despite similar overall frame height. The revised source restores the standing heroine's compact proportions. Down-facing export scale and both target anchors are calibrated against their directional ready poses. `npm run test:run-art` checks head dimensions, transition alignment, silhouette coverage, palette identity and distinct poses in the committed native atlas.
