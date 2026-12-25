# Tiger hybrid: original claw-fighter exploration

Original half-human, half-tiger male adventurer. The approved feral revision
has a larger wild striped mane, broader muscular shoulders, striped fur on his
arms and a cream cheek/shoulder ruff. Deep teal open vest, ochre sash, plum
trousers and paired silver-steel claw gauntlets preserve his equipment identity.

Original source, exact built-in imagegen prompt and provenance:
`art/source/hero_tiger/v003-feral-animations/`. The approved single-pose design
is preserved in `v002-feral-concept/`; the earlier atlas remains in
`v001-claw-fighter/`. Manifest: `hero-tiger.json`.
Rebuild: `python scripts/build_tiger_preview.py`.

The source contains idle, run, a two-hit claw combo, launch/catch, death, dash,
and a detached right metal claw assembly in the last cell. The ranged move
launches the whole right metal knuckle housing and its three talons; his actual
gloved hand remains intact. The prototype uses the existing repeating chain
mechanics to extend then recall the housing. It is an equipment launch,
not a severed hand, energy projectile or a single thrown claw blade.

Native study: 31 exported 32 x 32 frames including a projectile-reference cell,
15 opaque RGB555 colors + transparency. Ranged projectile separately exports
as 16 x 16; chain links and projectile share the body palette. Stream only the
necessary tiles; do not allocate the entire character/chain atlas in OBJ VRAM.

The raw ranged follow-through drawing in source cell 20 reattaches the housing
too early. It is omitted from playback; the empty-hand release pose holds until
the recall/catch, then the gauntlet reattaches. Release tick 8, recall 23,
catch 33. Ranged gauntlet launch is provisional and has not been integrated
into combat code or saves.

Outputs in `build/hero-tiger-feral/`: concept-and-scale.png, claws.gif, launch.gif,
launch-slow.gif, run.gif and contact.png. These previews crop low-alpha source
haze as part of the normal native/source review export. The broad claws read,
but individual stripes and fingers simplify substantially at 32 x 32.

Conversion reports 8 source-cell edge findings and 1 intentionally unused cell,
with no native canvas clipping or empty-frame findings. Pose registration,
source-cell separation (especially the death row), pixel cleanup, other facings
and final attack cadence need production review. Launch cell 20 still restores
the gauntlet too early in this revision, so the same empty-hand hold is retained.
This character is an exploration; existing production heroes are unchanged.

## Outward claw-rake revision

The v003 melee read as pulling the arm backward rather than hitting. A dedicated
replacement candidate is preserved in `art/source/hero_tiger/v004-claw-rake/`,
with its exact prompt and provenance. `hero-tiger-claw-rake.json` keeps this
review separate from the other animation states. Rebuild with
`python scripts/build_tiger_rake_preview.py`; see `build/hero-tiger-rake/` for
normal and slow GIFs and the native contact sheet.

Eight poses: ready, high coil, outward downward impact, low follow-through,
reverse coil, outward reverse impact, follow-through, ready. Both impact poses
hold three ticks; the complete two-strike action lasts 22 ticks at 60 Hz.
The new master includes short silver claw-tip trails. Export remains 32 x 32,
15 opaque colors, with no empty-frame or native clipping findings. Five source
edge findings (including generated cell-divider haze) need production cleanup;
the second impact reaches the source cell edge. This is a visual candidate,
not yet installed into the game or the v003 combined atlas.

The VFX companion is `docs/art/vfx-tiger-claws.json`, with original source,
prompt and provenance in `art/source/vfx_tiger_claws/v001/`. Three ivory/ochre
claw trails follow the downward rake and a distinct reverse arc. Each direction
uses three visible 32 x 32 frames (onset, impact, thinning trail); source fade
cells 3/7 fall below alpha cutoff and are omitted. Six native frames total,
3,072 raw tile bytes, sharing the body palette. Conversion flags the two intentionally unused source fade cells; there are no native clipping findings.
Only the currently displayed effect frame needs to occupy VRAM.

Effects begin at melee ticks 4 and 11; their bright peaks coincide with impact
poses at ticks 5 and 12. Preview placements are (120,76) and (120,80), with the
body at (104,76). `claw-rake-vfx.gif` and `claw-rake-vfx-slow.gif` show the
combined animation. This changes the visual preview only; combat range and
damage timing are not installed into game code.

### Large swipe revision

The earlier large preview uses `vfx-tiger-claws-large.json`: a 64 x 64 conversion
from the same original VFX master, matching the blue sword swipe canvas size.
The trails are twice the previous width and height. Six frames occupy 12,288
raw atlas bytes; stream one 2,048-byte frame at a time. The body palette,
impact timing and body poses are unchanged. The original small manifest and
previews remain available for comparison.

The effect pivots remain (128,92) and (128,96); large tiles begin at (112,60)
and (112,64). Split the far/near portions at scene y=99 to let the torso overlap
the upper arc while the lower arc crosses in front, as in the sword preview.
Large-trail deliverables: `claw-rake-vfx-large.gif` and
`claw-rake-vfx-large-slow.gif` in `build/hero-tiger-rake/`. Both intentionally
omitted faint source cells are still reported; no native clipping findings.

### Lingering alternating arcs (rejected)

Increasing trail size did not give the requested extended attack feel.
`vfx-tiger-arcs.json` now uses a new eight-frame crescent-wave master in
`art/source/vfx_tiger_claws/v002-sweeping-arcs/`, with prompt and provenance.
The original blue sword swipe supplies the broad curved silhouette and
starter/impact/breakup/wisp animation structure. Native conversion exports
eight 64 x 64 frames with the body palette and zero findings.

Each hit emits an 18-tick wave instead of the previous 6/7-tick trail. The
first sweeps from 145 to -15 degrees; the second reverses from -20 to 140,
projected onto the 2:1 ground plane at 0.9 scale. Ground origin is (120,94).
After five ticks the fragments drift outward, reaching 12 pixels of additional
travel. Emission starts at melee ticks 4 and 11; the body finishes at tick22
while the second wave continues until tick29. Far/near torso overlap remains.

Current previews: `claw-rake-arcs.gif` and `claw-rake-arcs-slow.gif` under
`build/hero-tiger-rake/`. The atlas is 16,384 raw bytes, with 2,048 bytes per
displayed frame; the two overlapping waves may require two streamed frames.
This remains a visual prototype; active damage windows and hit geometry still
need gameplay integration and balancing.

### Stationary crossed claw tears (rejected)

The moving crescents were rejected. The current preview uses
`vfx-tiger-rend.json` and original source in
`art/source/vfx_tiger_claws/v003-stationary-rend/`. Each hit opens three jagged
physical claw gouges; the reverse hit adds opposing cuts. All frames share
the fixed origin (127,100), heading 0 and scale 0.9, with vertical projection
0.8 to retain height above the floor. There is no animated rotation, travel or
drift. The four phases are incision, full tear, thinning tear and remnants.

Each clip lasts 16 ticks ([2,4,6,4]), with onset at melee ticks4/11 and bright
tears at ticks6/13. Both directions overlap briefly into a crossed claw pattern,
then fade in place; the last fragments end at tick27. Body timing is unchanged.
Eight native 64 x 64 frames share the body palette and convert with zero
findings. This remains a visual candidate, without changes to combat code.
Current deliverables: `claw-rake-rend.gif` and `claw-rake-rend-slow.gif` under
`build/hero-tiger-rake/`. Earlier GIFs remain as discarded comparisons.

### Chained low rake and rising hook (earlier candidate)

Static gouges did not convey a satisfying swing. The v005 study redraws body
poses and their VFX together: low sweeping rake, direct reverse coil, rising
hook, then low recovery. Triple ivory impact ribbons have copper/crimson tails.
The effects occupy each authored pose's fixed attack space; preview code does
not rotate, translate or propel them. Ground root stays at (120,105).

Source/prompt/provenance: `art/source/hero_tiger/v005-savage-combo/`. Manifest:
`hero-tiger-savage-combo.json`. Build with `python scripts/build_tiger_savage_preview.py`.
Eight poses use ticks [2,2,3,2,1,3,2,2]: 17 ticks per two-hit combo, with bright
impact holds on poses2/5. Three combos chain with only two ticks between them,
then rest. There is no long neutral reset between the two cuts.

`build/hero-tiger-savage/` includes `combo.gif`, `combo-slow.gif`, and larger
`combo-concept.gif` / `combo-concept-slow.gif`. Native export is an integrated
64 x 64 choreography study with an approximately32px body, fifteen opaque
colors and zero conversion findings. Integrated frames are for visual review;
split body32 and effects64 before runtime installation. Stream only current
tiles rather than allocating the whole 16,384-byte atlas. No combat code or
production hero changed. The intended rhythm still needs hands-on gameplay
validation before calling it satisfying or final.

### Fixed Saturn-ring construction (current user-directed candidate)

The user clarified an invisible tilted ring around the fighter: claws pull
arcs from its left and right sides, like the sword swipes but with more ribbons.
This is a fixed geometric path, not orbiting effects or expanding projectiles.
`vfx-tiger-ring-swipes.json` uses a new eight-frame atlas in
`art/source/vfx_tiger_claws/v004-ring-swipes/`, with exact prompt/provenance.
Left and right clips each reveal a starter, growing arc, broad impact, then
thin trailing ribbons along the same flattened ellipse. There is no complete
idle ring. Each native tile is64x64; eight frames share the body palette and
convert with zero findings.

Build with `python scripts/build_tiger_ring_preview.py`. The VFX canvas is
always placed at (96,67), centered at (128,99); no animated angle, scale, offset
or drift. Rear portions render behind the torso and front portions in front,
split at y99. Two linked combos use body ticks [2,2,3,2,1,3,2,2] with a two-tick
link. Effects start at local ticks2(left)/8(right), with ticks [2,2,4,6]. Thus
the arc begins during the coil, grows through the strike and trails after it.
The second combo repeats starts at21/27. Body uses the v004 claw-rake source,
which retains its five source-edge cleanup findings. No production code changed.

Current previews: `build/hero-tiger-ring-swipes/ring-swipes.gif` and
`ring-swipes-slow.gif`. The ring is construction geometry only; hand-authored
arc length changes inside a fixed canvas. Prior moving crescent previews and
static gouges are retained as comparisons, not the current direction.

The current trail revision erases each arc from its rear starting point toward
the leading tip. It does not fade the whole ribbon uniformly. The final six
ticks mask progressively later positions along the fixed ellipse; surviving
pixels keep their original palette color and opacity. Directions are mirrored:
left consumes the upper-left/back section first, right consumes upper-right.
No source master is edited and no effect canvas moves. See `erase_tail` and
`arc_progress` in the preview builder for the playback mask.

Updated previews are `ring-swipes-tail.gif` / `ring-swipes-tail-slow.gif`.
`tail-progression.png` is a review contact sheet. The builder also bakes the
visibility mask into `effects/ring_swipes_tail.bmp` and its JSON/animation
metadata: two nine-frame clips, each [2,2,4,1,1,1,1,1,1] ticks. The last frame
is intentionally fully transparent. Each clip preserves the original14-tick
duration; body timing and all ellipse placements stay fixed. The 18-frame
atlas is36,864 raw bytes, so stream current frames rather than allocate the
whole atlas. Both overlapping clips can share one sprite palette.

The latest placement moves the fixed ellipse8px right and4px down along the
fighter's southeast attack direction. This adds apparent forward reach while
preserving body placement, arc geometry, timing and rear-to-tip erasure.
Current previews are `ring-swipes-tail-forward.gif` and
`ring-swipes-tail-forward-slow.gif` in the same output directory. Previous
centered previews remain available for comparison. Gameplay range is unchanged.

### Short-hop 360 spin candidate

Body-only source/prompt/provenance: `art/source/hero_tiger/v006-hop-spin/`.
Manifest: `hero-tiger-hop-spin.json`. Build with
`python scripts/build_tiger_spin_preview.py`. The eight poses cover guard,
compressed coil, launch with claws wide, side, full back, opposite side,
landing and ready. Source pose5 repeats the same side profile, so playback
uses HFLIP for that pose to complete the turn. Apply this display flag during
runtime integration; the native source atlas itself remains unmirrored.

Ticks [2,2,2,2,2,2,2,3] give a17-tick action. Hop offsets are
[0,0,2,4,4,3,1,0] pixels; ground root stays (120,105), with no forward movement.
The shadow narrows slightly at hop height. The approved fixed ring arcs meet
around the full spin: left starts tick4, right tick5, with durations
[1,1,4,1,1,1,1,1,1] including the same six-step rear-to-tip erasure.
Spin arcs center on (120,95) to surround the fighter; normal attacks retain
their forward center (128,99). No orbiting or outward-propelled VFX.

Outputs in `build/hero-tiger-hop-spin/`: `hop-spin.gif`, `hop-spin-slow.gif`,
`combo-spin.gif` and `combo-spin-slow.gif`. The combo preview links the two
normal claw hits into the hop spin after two link ticks. New spin body32 and
ring VFX64 use the same palette; both conversions have zero findings. The
normal body keeps its existing five source-edge review findings. Spin body
atlas is4,096 raw tile bytes; keep the existing streaming policy for ring VFX.
This is an art/playback candidate; no input, combo triggers, collision or
production combat code has been installed.

The forward-motion variant adds an8px right /4px down burst during spin ticks
4..11, easing out before landing. Body, shadow and spin-ring center translate
together; the four-pixel hop and rear-to-tip trail erase remain unchanged.
The character stays at the resulting ground root (128,109) after landing.
No independent swipe travel is introduced. Original stationary previews remain.
New previews are `hop-spin-forward.gif` and `combo-spin-forward.gif`, each with
a `-slow.gif` counterpart, in `build/hero-tiger-hop-spin/`. This is preview
motion only; collision-aware movement and input triggering need game integration.
