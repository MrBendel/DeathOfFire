# Returning knife

A repeating pale-gold chain connects her hand to the airborne dagger. It grows
with the outward flight, curves up to five pixels during recall, follows her
hand when she moves or dashes, and disappears on catch, death, or room change.
Only the dagger deals damage. `scripts/chain_art.py` draws the original link
texture with the hero's existing palette. Four links repeat per 24-pixel piece;
64 pre-rendered orientations avoid using affine matrices. At most 16 visible
chain pieces are allocated; offscreen pieces are culled.

R throws the thief's knife in her current facing. In the web player use E or O,
the R touch button, or the right gamepad bumper. A remains the melee attack.

Six poses in five facings (S, SE, E, NE, N), mirrored for west, live in
`graphics/hero_throw.bmp`: draw, wind-up, release, follow-through, empty-handed
ready, catch. The separate sheet shares the exact hero palette and leaves
existing melee/death frame numbers intact. Every pose uses a fixed ground pivot.

The wind-up lasts eight ticks. Flight starts at an eight-unit hand offset,
travels four world units per tick for 28 ticks (up to 120 units from launch
origin), then homes to her current position at six units per tick. Walls and
destructible props trigger an early recall; recall crosses obstacles so the
knife cannot get stranded. Each enemy can be damaged once outward and once
returning. Only one manually thrown knife is active. Catch is followed by a
12-tick cooldown; holding R does not repeat throws.

She can move throughout. B cancels the body animation; an already airborne
knife still returns. A wind-up canceled before release spawns no knife. Death
and room transitions clear the knife. The empty-handed pose holds until recall,
and early obstacle returns still allow follow-through before the catch.

Source: `art/source/hero_ash/v008-throw-match/throw.png`, generated with the built-in
image tool using the existing original cyan heroine as an identity reference.
Prompts: `hero-throw-prompt.txt`, `hero-throw-style-prompt.txt`, and
`hero-throw-color-prompt.txt`. Earlier source versions are retained.
The revised sheet uses subtle material-colored contours and the original plum
fabric. Uniform source reduction matches normal stance heights; a common ground
anchor per facing keeps the feet aligned without recentering individual poses.
No extracted character pixels are used. The existing original `vfx_knife`
effect supplies the rotating projectile silhouette. `thief_knife` maps it into
the hero palette so a simultaneous knife and slash do not need an extra sprite
palette bank in populated rooms.

`npm run art:throw` reproduces the 32×32 4bpp sheet, timing header and five-angle
flight preview. `/throw` shows the full move; `/throw/poses` allows scrubbing.
`npm run test:throw` fresh-boots the ROM and tests all directions/poses, timing,
range, moving recall, dash cancel, one active knife and both damage legs without
modifying game RAM.
