# Thief pit fall

Replaced the white hit flash, reused dash pose, affine shrinking and flicker with dedicated original fall poses on 2026-12-16.

The built-in image generator created 24 source poses: six acting poses each in front SE, front S, back NE and back N views. The matching west views mirror these. The exact prompt, source image and provenance are in `art/source/hero_ash/v009-fall`; the public prompt and conversion manifest are `docs/art/hero-fall-prompt.txt` and `docs/art/hero-fall.json`.

## Timing and appearance

The existing 30-frame pit penalty remains. The first 24 ticks show loss of footing, arms reaching and an accelerating drop. Exported frames move down at native size, darken using the existing hero palette, and clip below the ground pivot at pixel 29. The last six ticks are hidden. There is one disappearance, with no white flash, spin, affine scale or blinking. The shadow, dash ghosts and dust disappear when the fall starts.

`graphics/hero_fall.bmp` contains 96 native 32×32 4bpp frames (48 KiB raw tiles), sharing the hero palette. `include/dof_fall_art.h` maps the four drawn views and frames. The character's world position stays fixed throughout the drop; recovery returns them to stable ground and removes one HP. A dash touching a pit lip no longer overwrites the recovery checkpoint. Any active returning knife and chain are cancelled on entry.

## Build and review

- `npm run art:fall`: rebuild native sprites, generated header, source-pose browser and composed motion GIF.
- `npm run test:fall`: four genuine pit landings through buttons only; checks all 30 ticks and six poses, facing, one disappearance, shadow/chain cleanup, exactly one damage and stable recovery.
- Python art tests check native dimensions, palette reuse, rim clipping and the late falling silhouette.
- Preview: `http://127.0.0.1:8071/fall`. GIF: `build/fall-art/fall.gif`.
