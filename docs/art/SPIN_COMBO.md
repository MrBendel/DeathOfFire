# Thief combo: slash, slash, chain cyclone

Integrated into the ROM: tap A for slash → slash → airborne chain cyclone. The grid inventory prototype remains on hold in `build/inventory-on-hold.zip`.

## Current finisher

Two normal cuts lead into a 22-frame low-hop chained-knife spin. An isolated cut retains its 20-frame animation; a queued follow-up links at recovery tick 12. The previous four-frame cooldown is removed. Twelve newly drawn body poses show a deep coil, driving takeoff, tilted torso, asymmetric sweeping legs, actual side/back views, a braking landing and a knife catch. The review timing at 60 Hz is `[1,5,1,1,2,2,2,2,2,4,4,6]`. Runtime uses `[2,1,1,1,2,2,2,2,2,2,2,3]` (22 frames). Its effect frames are resampled from the corresponding original body/hand/orbit times so the retimed chain remains attached.

The original review hop rose 22 native pixels. Runtime now uses a six-pixel hop between ticks 3 and 17, with a smoother vertical curve. The original motion review advanced 48 pixels horizontally and 24 vertically, plus a 6/3-pixel landing skid. Runtime now uses a planted spin with only an eight-unit step in the locked attack direction and no landing skid. The shadow follows that floor pivot while staying below the airborne body. Existing step-dust sprites mark the landing. The jump and knife orbit carry the motion while the player stays near the attack origin.

The right hand releases the knife at tick 6. Chain radius extends to 52 pixels by tick 9, travels around the isometric ellipse, starts reeling in at tick 20 and reaches the hand at tick 26. The right fist is empty in body poses 2–10; the separate flying knife disappears when pose 11 shows it caught. The repeating gold chain and knife are the established `vfx_chain` and `thief_knife` assets. Recorded per-pose hand anchors attach the chain to the actual fist through the turn. The energy trail follows the knife heading and contracts with its radius. Far segments pass behind the torso and near segments pass in front.

The fourth A press triggers the finisher after three cuts: a swing, a backhand (the arc mirrored across the attack line) and a heavy cut with 20% more reach, half again the damage, stronger knockback and two frames of hitstop. One follow-up press is buffered during a swing, including hitstop; holding A counts as one press. The chain continues only if the next press comes within 14 frames of the swing ending (34 frames after its press); after that the next press starts over at swing one. Falling, dying and loading a room cancel the combo and clear queued input.

Dashing after the second or third cut (A A Dash) turns the dash into a lunge: the slash arc is held out in front for the whole dash and cuts every enemy it passes once, for half again base damage and strong knockback, with the dash's usual invulnerability. The chain then starts over. A dash at any other point cancels the combo as before. Stand-in look: the dash pose plus the slash arc and sparks; a dedicated lunge pose can replace it.

The finisher damages each enemy once between ticks 3 and 16, for twice base melee damage plus the usual gear calculation. Its 52-pixel horizontal / 26-pixel vertical isometric sweep follows the moving floor pivot. It adds no invulnerability. Launch travel follows the locked attack direction, respects walls and pit edges, and permits dash cancellation. Ordinary movement resumes at landing tick 17, while the catch finishes; the launch ignores directional steering. A press queued during the spin starts a fresh normal attack immediately after the 22-frame finisher. Normal cuts use one frame of hitstop (two on a kill); the spin has only one two-frame impact pause for its entire orbit, so additional victims do not repeatedly freeze it.

`npm run art:combo:install` bakes the approved body, four cropped far/near effect pieces, and hop/travel tables. Normal builds consume the committed BMPs. Runtime keeps body colors separate from the shared chain/glow palette; the established chain and knife shapes are baked into the VFX frames. The body uses one 64×64 sprite and the far/near VFX use four 64×32 sprites. Body and effect frames update their existing tile blocks in place; VFX use 4 KiB of live VRAM instead of 8 KiB. The effect is skipped for a spin if allocating it would leave fewer than 128 tiles for enemy frames and hit effects, or if optional allocation fails. Body allocation also fails gracefully, preserving the ordinary heroine sprite as a fallback. `npm run test:combo` exercises input buffering, 12-frame links, all twelve poses, hop height, actual enemy hits, timeout, held-input behavior and dash cancellation in the ROM.

## Source and native export

Built-in imagegen created `art/source/hero_ash/v012-chain-cyclone/chain-spin.png`; its exact prompt and provenance sit beside it. The public prompt is `docs/art/hero-chain-spin-prompt.txt`; the current manifest is `docs/art/hero-chain-spin.json`. The source uses measured blank row gutters at 0, 336, 666 and 1024 pixels. The converter preserves the original nominal-grid pivots while extracting complete figures from these gutters.

The standing body remains about 27 native pixels tall and uses the existing heroine palette. The expanded limbs use a native 64×64 canvas with ground anchor `(32,55)`, not an enlarged character. Twelve body poses use 24 KiB of raw tile pixels. The two original 64×64 effect candidates remain useful for review. Runtime bakes the chain and knife into four 64×32 far/near effect sheets (88 KiB of raw pixels before compression), with blank portions transparent.

Earlier grounded and small-hop source versions remain in v010 and v011. Their generated reviews are archived in `build/combo-art-grounded/` and `build/combo-art-jump-in-place/`.

## Review

`npm run art:combo` generates `build/combo-art/`:

- `combo-chain-cyclone.gif`: full combo at 60 Hz timing, enlarged 3× from 240×160.
- `combo-slow.gif`: the same sequence at half speed.
- `combo-chain.gif`: body, chain and knife without the energy glow.
- `combo-body.gif`: body-only pose review.
- `hero_spin_candidate.bmp`, effect candidates, pose/contact sheets, timing data and the review page.

`http://127.0.0.1:8071/combo` exposes all four playback modes. Preview tests cover native scale/palette, wind-up compression, forward travel and skid, hop/shadow, chain attachment and catch, effect bounds and GIF timings. Core animation pipeline tests cover nonuniform row gutters without changing pose registration.

`npm run test:combo-memory` repeats 40 finishers across all ten decorated arena layouts and exercises the real Thornhide encounter. The ROM combo test also verifies eight-unit maximum travel, a 128-tile VFX budget, and stable VRAM tile IDs throughout the animation. The original `/combo` motion review retains the longer lunge and high hop for comparison; play the ROM to judge the current low-hop version. `build/combo-check/quick-combo.gif` is a capture of the quicker combo from the ROM.
