# Sir Scrape — battered greatsword knight

Status: in the ordinary rooms from 1-3 on (twice a room in 1-3, once a room
after), with21 animation drawings plus a hit flash. Also available from **Start → Debug → Fight Sir Scrape**
outside boss rooms. The current art uses front and horizontally mirrored
poses; rear-direction art (6 drag and7 attack drawings) and balance by hand
play remain for the next pass.

A crooked little armored knight losing an argument with his own enormous
sword. He drags the blade, staggers when struck, then abruptly heaves it up
and delivers a dangerous aimed overhead slam. The whole blade lands flat on
the ground. He is overextended through the blow and its short follow-through,
then starts dragging the sword again. The vulnerability comes from committing
his body to that heavy swing; his visor stays down.

## Proposed encounter loop

The timings below are now implemented in the test encounter.

| State | Initial timing at60Hz | Behavior and visual read |
| --- | --- | --- |
| Drag | Approach;90-tick minimum cooldown after a slam | Slow uneven shuffle, grounded sword scrape, closed visor. Incoming attacks clang and knock him back without HP damage. |
| Brace and aim | 48ticks | Feet plant and knees shake under the raised sword. Reticle tracks during the first28ticks, then locks for the last20. |
| Committed slam | 6ticks | Fast downward acceleration, no tracking, no teleport. Vulnerability starts with this commitment. Damage is active only at the authored blade impact. |
| Grounded follow-through into drag | 30ticks | The entire blade lies flat in front of him. His body sags forward, then the last10ticks begin the next shuffling step. Full incoming damage until he regains his dragging posture; the resting blade does not deal another damage pulse. |

These timings are prototype tuning, not final campaign balance. Base health
is26, passed through the existing room scaling. All three warriors can kill
him through exposure windows. The ROM tests use valid max Hearth upgrades
for survivability and observe two slams per completed test fight.

The aimed landing point must stay within the physical sword's reach. The
reticle marks the real blade landing footprint rather than a large unrelated
circular explosion. Locking the reticle before impact lets the player dodge
and run in behind the blow. A short scrape and a compact stone impact
can extend the visual follow-through without enlarging the hitbox invisibly.

During dragging, a confirmed weapon collision produces a short shove and a
metal clang, with no normal damage flash or damage/critical roll. During
wind-up, repeated hits must not restart or cancel the attack. Cap displacement
before target lock; after lock, use a small cosmetic jolt so body movement
cannot make the committed landing marker lie. Hits during exposure use the
existing real-damage pipeline and the active warrior's contact flash.

The important distinction is **blocked collision versus damaging hit**. The
current impact starter kit emits weapon contact after real damage; this enemy
will require an explicit armor-block result before that stage, plus a small
metal response. Do not subtract health and restore it afterward, roll crits
on blocked hits, trigger strike/kill boons through armor, or treat every metal
enemy as invulnerable. This behavior belongs to the knight's combat state.
Applied Burn continues through armor closure. New direct damage, status
applications, passive knives, flame pools, lightning and prop-blast damage
are blocked by closed armor. Existing Charge can resolve its own overload;
new jumps/status applications cannot bypass a closed knight's armor.

## Runtime implementation and access

`npm run art:knight:install` exports the original artwork into public
`graphics/sir_scrape.bmp` plus JSON and generates `include/dof_knight_art.h`.
CI builds need only these checked-in native outputs, not the private masters.
`include/dof_knight.h` describes the observation probe used by the ROM tests.

The test enemy uses one64x64 sprite frame at a time:64tiles/2KiB per knight.
Two independent fixed RAM tile buffers live in EWRAM; animation writes into
the same VRAM handles using `reload_tiles_ref()`. Knight admission is capped
at two, keeps the existing96-tile reserve, and uses optional creation. Both
knights share one new body palette. The44KiB uncompressed atlas includes
the extra flash frame; it is never loaded into VRAM as a whole.

The run object itself is constructed in reusable EWRAM optional storage and
destroyed at expedition end. Its size had crossed the small IWRAM stack
budget after adding streamed character/effect state. Keeping it off that
stack prevents room generation from overwriting global state. Scene-lifetime
checks cover defeat, result, camp, a fresh expedition and buffer reuse.

Closed-armor collisions are handled before `hero_hit`: no damage/crit RNG,
damage hitstop or strike boon is consumed. They play a guarded metallic
response and shove the dragging knight. Planted wind-up and recovery cannot
be displaced by attacks; target lock is therefore truthful. The first28ticks
track a player position clamped to28world units, then it locks. Damage occurs
only once at tick50 inside the marked10-unit radius plus player radius.
There is no body-contact or lingering-blade damage. Exposure spans ticks48–83.
A brief dragging step moves away from the blow before normal pursuit.

An essential reticle must allocate before a wind-up can begin. It uses the
existing authored ground marker; tracking, locked and impact states have
distinct frames. The slam makes one low thunk and ground puff at tick50, and
the camera takes a hard vertical jolt that settles over16ticks.
Death enters the existing canonical reward/removal path once and plays all
eight head-pop poses. The head is part of the streamed death drawing, rather
than another transient sprite allocation.

The existing encounter chord **R+L+B+Down** spawns one knight. Add **Left**
for two knights plus a Kiln Hound memory/crowd test. The pause-menu action
replaces the current non-boss encounter with a single knight. In ordinary
rooms `spawn_wave` puts him in the wave's big-foe slot; a Cairn Hurler comes
instead if sprite memory has no room. `test_knight_rooms_rom.mjs` checks it.

`npm run test:knight` uses real button input and legitimate saved upgrades,
without runtime RAM writes. It checks all three warriors, blocked HP,
knockback, uncancelled aim, locked targeting, exposed damage, one impact
per swing, ordinary sidestep safety, outward/return knife behavior, all
eight death poses, two independent knight buffers, Debug-menu access and
scene teardown/restart. Observed free-tile minima are616/691/738 for
Sky/Sai/Rose and622 with two knights plus a hound; no frame allocation stalls
or skipped knight spawns occurred. Legacy combo, Sai, Rose, menu and all-arena
memory checks also pass. All arenas still retain at least480 free tiles after
setup, before live combat effects.

The test writes the actual gameplay preview
`build/knight-rom/sir-scrape-in-game.gif` and results JSON. The art-only preview
below remains useful for inspecting the drawings independently of combat.

## Visual direction

- Dented blue-grey plates with worn ivory edges and dark violet joints.
- Crooked bucket helmet, one peering eye, a bent limp red plume.
- One oversized shoulder plate, skinny awkward legs, dusty plum cloth.
- Broad chipped steel slab sword almost his own height. Heavy iron, no glow.
- Dragging silhouette low and lopsided; overhead silhouette tall and precarious.
- Exposure reads through body folding, low hands and the overextended stance.
- At impact the blade lies flat along the ground plane, with its hilt close
  to his hands and its tip extending away from him. It is never planted upright.
- The next step pulls the flat blade into the trailing drag. There is no
  extraction motion, stuck-sword struggle or visor-opening gag.
- On defeat the whole helmeted head pops off, arcs and makes a small bounce
  beside the headless armor heap. Keep the closed visor and a dark empty
  collar; this is a bloodless cartoon gag. The sword stays flat.

The humor comes from weight and physical acting. The slam itself should be
fast and threatening. No continuous hopping, weightless sword spinning or
permanent bright aura.

## Production plan

Movement and attack masters are under
`art/source/enemy_sir_scrape/v003-animation/`: `drag.png` (6frames) and
`attack.png` (12 source drawings,7 selected for export). The new8-frame death
master is `art/source/enemy_sir_scrape/v004-head-pop/death.png`; it supersedes
the earlier ordinary collapse. Both folders contain exact built-in imagegen
prompts and SHA256 provenance. Version004 also retains its initial master and
spacing-cleanup prompt. These are original artworks; no reference-game pixels
are used.

Rebuild the native candidate with `npm run art:sir-scrape`. The public manifest
is `docs/art/sir-scrape-animation.json`; the builder writes only to
`build/sir-scrape/`. `single-thunk-head-pop.gif` is a portable three-panel art study,
not a recording of an integrated enemy or a gameplay simulation. The middle
panel previews the reticle and flat-blade slam, then plays the mirrored drag
loop as he steps away pulling the grounded sword behind him. Attack and death
each play once across the full3-second study. In particular, the preview does
not start another wind-up before the GIF wraps, which previously created the
appearance of a second slam on the loop boundary. `animation-study.gif` is an
alias of this revised preview.

The atlas has21 drawings on64x64 preview canvases, a shared15-color opaque
palette plus transparency, and a world-root anchor at32,56. Different source
anchors account for the body sitting to either side of the long sword; they
are not derived by centering the whole silhouette. The knight's body is about
the scale of the current warriors, with the large sword extending outside it.
Conversion uses BOX downsampling and alpha128. The existing pipeline's BMP
parser and native-frame checks report no clipped, empty or duplicate exported
frames. The attack source intentionally omits cells1,4,7,9,11 to remove repeated
preparation/follow-through beats. The original pipeline reports those five
unused source drawings; the review classifies them explicitly as intentional
omissions, separately from actual validation warnings.

Drag loops in36ticks. Attack uses48ticks of aim/lift,6ticks of committed slam,
then30ticks of grounded follow-through; the actual flat-blade impact drawing
begins at tick50 and holds for4ticks before the brief follow-through. The
reticle locks after tick28. Death takes46ticks including the final settle.
The native test encounter uses these same timings.

The art-only candidate contains42KiB of raw tiles; the installed hit flash
adds2KiB. The tested encounter uses one streamed64x64 frame per knight.
An optional body/sword split remains an optimization for denser normal waves.

The approved four-pose concept and exact built-in imagegen edit prompt live under
`art/source/enemy_sir_scrape/v002-flat-slam/`. It explores drag, overhead aim,
flat-blade impact and the next dragging step. Version001 is archived and its
upright planted sword/recovery idea is superseded. This is a concept sheet;
the poses are not meant to be played as an animation loop.

The current art study exports6 drag,7 single-slam attack and8 head-pop death drawings.
Next add a rear directional set and consider separate body/sword pieces. Keep
world-foot anchors fixed and author the blade tip/impact anchor per pose.

Prototype the native footprint before choosing runtime allocation: aim for a
32x32 body and a separate streamed sword piece so a long sword does not force
every frame into a mostly empty64x64 sprite. Limit sword pieces and avoid
runtime affine rotation for the key overhead poses. The concept contact sheet
does not establish a final frame size or certify a VRAM budget.

The shared impact system can reuse the current warrior contacts during
exposure and stone chips at blade-to-ground impact. Add metal sparks for
blocked hits as a separate optional effect; omit damage hitstop on blocks so
armor-bashing cannot freeze or cancel his wind-up. Preserve telegraphs and
damage even when decorative allocations are skipped.

The isolated encounter, two-knight/hound test and normal-room placement are
implemented. Rear-direction art and tuning from play are still to come.
