# Original enemy set 1

Six original enemies populate the game: Kiln Hound, Censer Wisp, Ember Glob,
Bramblebeak, Mossback Mauler and [Cairn Hurler](CAIRN_HURLER.md). The [forest pair](FOREST_ENEMIES.md) adds a
committed beak rush and a marked ground slam, with separate front/back views.
The original three are documented below.
The [Ember Glob](GLOB.md) adds a hopping approach, telegraphed leap-slam and
cooling-puddle death. Every third melee slot now spawns a glob; the first wave
contains one glob and one hound. Its `/enemies/glob` preview joins the two below.
Each has **six movement, six attack, and six death drawings**, plus a derived
hit-flash silhouette: 19 frames at 32×32, 4bpp, one shared 15-colour palette
plus transparent index 0 per enemy. Each complete sheet is 9.5 KiB of raw tiles.
The enemy body art is one SE view mirrored for left. Direction-specific enemy
views remain a later production pass; the hero now has five drawn attack views.
The Warden is unchanged.

## Reference study

`python scripts/study_enemy_art.py` inventories the local private archive into
ignored `build/enemy-study/`. It confirms 149 enemy sets, 1,514 animation
sequences, and 13,698 stored frames. The study contact sheet and raw timing
report remain local; no ripped pixels are used in the new enemy sheets.

| Sample from archive | Observed data | Lesson for our enemies |
| --- | --- | --- |
| `000e_areab000` | 8bpp; animation 0 has 28 stored poses | Squash and moving material masses can animate a compact silhouette |
| `0139_areab002` | 8bpp; animation 0 has 8 poses, animation 1 has 7 | Large forelimb/head changes and clear anticipation make small creatures expressive |
| `0186_areab046` | 8bpp; animation 0 has 7 poses, animation 1 has 27 | Distinguish preparation, release and recovery in a caster |
| `00b0_areab003` | 8bpp; animation 0 has 8 poses, animation 1 has 11 | Floating bodies need internal sway and secondary motion |

These are unlabeled battle sequences, not verified eight-direction walk or
canonical death clips. Control-like duration values >=128 and invalid frame
references remain flagged in the inventory. Our locomotion and falling/debris
sequences are original designs. The new palettes adapt muted material ramps
and warm/cool shadow shifts, rather than claiming to reproduce a complete
source CLUT inside the GBA's stricter colour budget.

## Kiln Hound

A low coal beast with a cracked ivory kiln shell, warm eye slits, and oversized
front paws. The small, heavy silhouette contrasts with the hero's upright cyan
head and mantle. Its movement alternates contact, compression and passing poses.
The hound coils before lunging along its locked aim and slamming a paw.

| Clip | Frame indices | 60 Hz timing |
| --- | --- | --- |
| Movement | 0–5 | 5 ticks per pose, 30-tick loop |
| Attack | 6–11 | 8, 6, 2, 2, 4, 8 ticks; damage only on ticks [14,18) |
| Death | 12–17 | 3, 4, 5, 5, 6, 10 ticks; 33 ticks total |
| Hit silhouette | 18 | Derived from the first original movement pose |

The hound does not deal contact damage while winding up or recovering; its
active paw strike has a short forward lunge and cannot hit a target behind it.
Its body is reduced into a smaller footprint inside the 32×32 frame while
preserving the fixed ground anchor. Death buckles the forelegs and collapses
the shell into a low heap, rather than instantly deleting the sprite.

## Censer Wisp

A haunted bronze incense bell with a cracked porcelain face, three bright
ember vents, two curling handles and trailing plum smoke. Its broad bell shape
and smoke ribbons distinguish it from both the hound and the player.

| Clip | Frame indices | 60 Hz timing |
| --- | --- | --- |
| Floating movement | 0–5 | 8 ticks per pose, 48-tick loop |
| Cast | 6–11 | 8, 8, 4, 2, 6, 8 ticks; projectile released at tick 20 |
| Death | 12–17 | 4, 5, 5, 6, 6, 10 ticks; 36 ticks total |
| Hit silhouette | 18 | Derived from the first original movement pose |

It keeps its ranged spacing, stops to draw smoke inward and open the lid, and
releases a separate fireball during the bright vent pose. Its aim is locked
for the cast. The last death pose is broken bronze/porcelain with an extinguished
core. The second wave of room 1 now introduces one caster, so both new enemies
appear early; later waves retain the existing encounter structure.

## Files and regeneration

Generation used the built-in imagegen tool, one independent original atlas per
enemy. Exact prompts: [`hound-prompt.txt`](hound-prompt.txt) and
[`wisp-prompt.txt`](wisp-prompt.txt). Versioned high-resolution originals,
prompts, hashes, and tool provenance live under
`art/source/enemies/{kiln_hound,censer_wisp}/v001/`.

`hound.json` and `wisp.json` specify cell order, scale, anchors, fixed palettes,
clip timing and attack events. `npm run art:enemies` converts both with strict
validation, creates the GIF/interactive previews and review index in
`build/enemy-art/`, exports the original public runtime assets
`graphics/kiln_hound.*` / `graphics/censer_wisp.*`, and generates
`include/dof_enemy_art.h`. Public builds need those exported files, not the
private sources. The enemy sheets use distinct names so older private `imp`
and `wraith` overrides cannot replace them.

`npm run art:preview` serves `/enemies`, with individual `/enemies/hound` and
`/enemies/wisp` motion viewers. The standard game server serves the updated
ROM at `http://127.0.0.1:8080/`.

## Runtime and validation

Dead enemies stop attacking, hide their shadow, drop their reward once, and
remain in the room until their complete death clip ends. The following wave
waits for that cleanup. Hit flashes reuse each enemy's own palette.

`npm run test:enemies` fresh-boots the ROM without modifying RAM and observes
all six poses of every clip for both enemies, the hound's actual damage window,
the caster's projectile release, and death/reward/removal counters. It saves
screenshots and observations in `build/enemy-art/rom-check/`. Asset tests check
frame dimensions, distinct poses after reduction, snapped shared palettes,
and an exact hit-silhouette mask. The general combat ROM regression and random
stress runs also cover these enemies in live combat.
