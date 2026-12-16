# Next enemy references and original designs

Based on the three player-supplied Breath of Fire IV screenshots, 2026-12-16.
The following archive folders visually match the references. Names such as
Titan and Cyclops come from the screenshots; the extracted metadata itself
contains numeric IDs and unlabeled animation indices.

| Screenshot reference | Matching local archive folders | Observed stored poses |
| --- | --- | --- |
| Red Cyclops / white mane / stone club | `assets/enemies/01cd_areab061`, `01cf_areab061` | Animation 0: 6; animation 1: 12; 11 sequences per set |
| Blue Titan variant | `assets/enemies/02e2_areab104`, `02e4_areab104` | Same sequence counts as the corresponding red variants |
| Small purple beaked creatures | `assets/enemies/00fe_areab001` | Animation 0: 8; animation 1: 13; 11 sequences |
| Related beaked variants | `assets/enemies/0100_areab005`, `00ff_areab050` | Same stored pose counts as `00fe` |
| Small purple flying Shade | `assets/enemies/0387_areab093` | Animation 0: 6; animation 1: 16; 11 sequences |

Use `anims/anim_000.png`, individual animation strips, and
`sheet_all_animations.png` inside each folder. Stored frame counts are not
duration in ticks, and the numbered sequences are not verified movement,
attack, or death labels. In-place battle breathing/action poses need new
locomotion drawings for our real-time game.

## What to borrow

- **Giants:** a broad torso, long heavy forearms, a small face framed by a
  readable head mass, a low center of gravity, and large arm/torso changes in
  anticipation. Weight comes from the contrast between a slow setup and quick
  impact, with time to punish the recovery.
- **Beaked creatures:** a compact rounded body, a dominant projecting beak,
  a tiny crest that breaks the silhouette, and pronounced rise/compression.
  The beak makes the attack direction readable before the creature moves.
- **Both:** large coherent color regions and restrained highlights. Keep
  ground contact and shadows consistent so a flat sprite feels solid in the
  isometric room.

## Proposed original pair

Both enemies are now generated and installed. See [FOREST_ENEMIES.md](FOREST_ENEMIES.md)
for the final assets, frame counts, timing, spawn rules and playtest controls.
The design notes below record the original targets.

### Mossback Mauler — heavy melee enemy

A squat bark-and-stone guardian with oversized root forearms, moss growing
across its shoulders, an inset amber face, and a crooked driftwood club.
Avoid the reference's white mane, one-eyed face, humanoid costume and gold
bracers; retain its weight and clear broad silhouette.

- **Role:** slow pressure and area denial. One mauler among smaller foes.
- **Movement:** planted, lumbering steps; shoulder and club lag behind each
  change of direction. It should feel heavier than the Kiln Hound.
- **Attack:** stop, brace, raise the club, then slam a marked patch of ground.
  Lock the target before impact, followed by a long vulnerable recovery.
- **Death:** knees buckle; the torso breaks into stone and root pieces,
  then settles into a small mossy heap.
- **Initial art budget:** 64×64 cells; roughly 42–48 pixels of standing body
  height beside the 24–27-pixel heroine. Plan 8 movement, 8 attack and 6
  death poses, plus a derived flash. Choose timings after native-size review.

### Bramblebeak — quick rushing enemy

A small round forest scavenger with a hooked seed-pod beak, a leaf crest,
dark teal plumage and an ochre belly. Build a distinct face, crest and
material pattern rather than copying the reference bird.

- **Role:** a short, straight, committed rush that rewards sidestepping.
- **Movement:** quick scuttling steps with head-bobs. Keep repeated travel
  distinct from the Ember Glob's airborne bounce cycle.
- **Attack:** crouch and pull its head back, point the beak, rush along a
  locked line, then skid to a stop. It cannot turn while rushing.
- **Death:** a brief backward tumble, a few leaf/feather flecks and a
  collapsed body; do not disappear at the killing hit.
- **Initial art budget:** 32×32 cells; roughly 18–22 pixels of standing
  body height. Plan 6 movement, 6 attack and 6 death poses plus a flash.

Start with Bramblebeak to add a new small-enemy behavior, then the Mauler as
the first larger regular enemy. Validate a side/back attack view before
expanding either animation set; the heading must match the committed attack.

## Production constraints

Generate original art; reference archive pixels stay out of runtime assets.
Keep one fixed ground pivot per view, and draw ground shadows separately.
Review silhouette, body scale and contour weight next to the existing heroine
at native GBA resolution before accepting a whole animation atlas. Reuse
existing palette banks where possible: new enemy/effect combinations must fit
the sprite palette budget. Source frame counts guide pose design; they are
not a requirement to reproduce every original battle sequence.
