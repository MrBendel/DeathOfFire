# Thornhide, the Rootbreaker

Implemented first forest boss, 2026-12-16. The player confirmed the shaggy pale-mane warthog on the left. Local anatomy references: `assets/enemies/0218_areab051`, `035a_areab036`, `035b_areab056` (8 / 16 stored poses in the first two sequences; their original gameplay labels remain unverified). Production art is original, generated with built-in imagegen. Source, exact prompt and provenance live in `art/source/bosses/thornhide/v001`; the conversion manifest is `docs/art/thornhide.json`.

Thornhide occupies room four after three forest encounters. The Warden remains in room eight. Its dedicated Grove Ring arena has open ground and solid boundary collisions; the camera frames both the thief and the boss. Defeat grants 15 Embers plus heat scaling and one Rare gear drop, then continues into room five.

## Fight

- 30 HP at base heat. Slow stalk, then a 30-frame planted wind-up with locked aim.
- A straight 36-frame charge; the player can sidestep and use B to dash. A missed charge ends in a ground-digging crash with 44 frames of recovery.
- Every ground crash or wall impact kicks up stones, using the original Cairn Hurler stone art. They rise harmlessly for 20 frames, then travel on fixed rays with 26-degree gaps: three at speed 1.0 in phase one, five at speed 1.25 in phase two. Flight lasts at most 110 frames; solid walls stop stones. This makes the debris come from the impact rather than a ranged casting animation.
- Arena impacts cancel the combo and cause a 54-frame stagger.
- A close front tusk sweep takes 36 frames, with damage only during frames 18–25. Idle contact and recovery do not deal damage.
- At half health, a second charge follows a fresh 24-frame wind-up. It re-aims once, then commits again. The chained dagger provides a ranged punish option.

## Native art

48 distinct poses: six each for front movement, charge, sweep, stagger and death, plus actual back views for movement, charge and sweep. West-facing actions mirror the corresponding east-facing art. Stagger and death currently use the front strip.

Logical 128×64 frames split into two native 64×64 4bpp sprites, with one shared ground pivot and palette. Two additional hit flashes bring each piece to 50 frames (200 KiB of uncompressed pixel data total). The warm Kiln Hound palette supplies 15 opaque colors; the boss is not enlarged with an affine transform. A common anchor per clip preserves internal motion and keeps hooves on the floor.

## Build and review

`npm run art:boss` regenerates native pieces, the header, pose browser, motion GIF and size comparison. `npm run build` compiles the ROM. `npm run test:boss` exercises the fight using buttons only, including fixed aim, active sweep damage, complete pose sets, wall staggers, three/five-stone crash bursts, second-phase combos, a ranged victory after three normal boon picks, the reward and room-five continuation. `python -m unittest discover -s scripts/tests` includes sprite reconstruction and palette checks.

Preview: `http://127.0.0.1:8071/boss`. In a running game, hold R+B and press SELECT to jump to the encounter. Normal progression reaches it in room four.
