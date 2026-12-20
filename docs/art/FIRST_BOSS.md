# Thornhide, the Rootbreaker

Implemented first forest boss, 2026-12-16. The player confirmed the shaggy pale-mane warthog on the left. Local anatomy references: `assets/enemies/0218_areab051`, `035a_areab036`, `035b_areab056` (8 / 16 stored poses in the first two sequences; their original gameplay labels remain unverified). Production art is original, generated with built-in imagegen. Source, exact prompt and provenance live in `art/source/bosses/thornhide/v001`; the conversion manifest is `docs/art/thornhide.json`.

Thornhide occupies room four after three forest encounters. The Warden remains in room eight. Its dedicated Grove Ring arena has open ground and solid boundary collisions; the camera frames both the thief and the boss. Defeat grants 15 Embers plus heat scaling and one Rare gear drop, then continues into room five.

## Fight

- 30 HP at base heat. Slow stalk, then an attack chosen by distance that never repeats the last one: close, the tusk sweep (else a stomp); middle, a stomp (else a charge); far, a charge (else a stomp). Thirty-six frames of stalk between attacks in phase one, 24 in phase two.
- A charge starts with a 30-frame planted wind-up with locked aim.
- A straight 36-frame charge; the player can sidestep and use B to dash. A missed charge ends in a ground-digging crash with 44 frames of recovery.
- Every ground crash or wall impact tears up stones that Thornhide throws at the hero as a volley of high lobs, each landing on a blinking mark (the Cairn Hurler's lob, larger and aimed). Phase one: three, 7 frames apart, on the hero and either side. Phase two: five, 5 frames apart, adding where the hero is heading and just beyond. All marks show at once, so the answer is to dash out.
- Stomp: rears up for 20 frames, slams, and a ring of 12 thorn shards rolls outward with a gap where the hero stands. In phase two the ring has 10 shards and a second ring, turned half a step, follows 14 frames later, closing the gap; dash through it (the dash's invulnerability passes shards).
- Arena impacts cancel the combo and cause a 54-frame stagger.
- A close front tusk sweep takes 36 frames, with damage only during frames 18–25. Idle contact and recovery do not deal damage.
- At half health Thornhide roars for 72 frames and can't be hurt. Three thorn patches crack the floor inside the ring (50 frames of red warning, then they grow and hurt for the rest of the fight) and a pair of Bramblebeaks join, when there's sprite room. They fall when Thornhide does, and nothing it threw lands after it dies.
- In phase two, a second charge follows a fresh 24-frame wind-up. It re-aims once, then commits again. The chained dagger provides a ranged punish option.
- Stand-in art: the stomp borrows the sweep poses and the roar the wall-stagger poses; thorn shards and patches are drawn in code by `npm run art:thorns` (`scripts/build_thorn_art.py`) until real art replaces them.

## Native art

48 distinct poses: six each for front movement, charge, sweep, stagger and death, plus actual back views for movement, charge and sweep. West-facing actions mirror the corresponding east-facing art. Stagger and death currently use the front strip.

Logical 128×64 frames split into two native 64×64 4bpp sprites, with one shared ground pivot and palette. Two additional hit flashes bring each piece to 50 frames (200 KiB of uncompressed pixel data total). The warm Kiln Hound palette supplies 15 opaque colors; the boss is not enlarged with an affine transform. A common anchor per clip preserves internal motion and keeps hooves on the floor.

## Build and review

`npm run art:boss` regenerates native pieces, the header, pose browser, motion GIF and size comparison. `npm run build` compiles the ROM. `npm run test:boss` exercises the fight using buttons only, including fixed aim, active sweep damage, complete pose sets, wall staggers, three/five-stone crash bursts, second-phase combos, a ranged victory after three normal boon picks, the reward and room-five continuation. `python -m unittest discover -s scripts/tests` includes sprite reconstruction and palette checks.

Preview: `http://127.0.0.1:8071/boss`. In a running game, hold R+B and press SELECT to jump to the encounter. Normal progression reaches it in room four.
