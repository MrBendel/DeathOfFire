# Tor — axe warrior (working name)

Playable fifth warrior, variant5. Approach Tor on the east side of the
campfire and press A to switch; selection persists in the existing save
field. The retired palette-swap slot1 remains excluded from the roster.
Tor is an adult human with a broad, stocky build, indigo hair/short braid,
steel-blue brigandine, bare forearms, ochre sash and a short double-bit hand axe.
Standing body height matches the current32px warriors; width and weapon
silhouette communicate strength rather than making him taller.

## Playable integration

Press A for forehand, backhand, heavy third cut, then the thrown-axe spin.
R currently supplies the same primary attack input pending a separate
secondary design. The input buffer stores one follow-up press; holding A
does not auto-combo. Movement stays available through ordinary swipes. The
orbit/catch plants Tor briefly; B can cancel into a dash.

An early fourth press changes the third cut's follow-through to the extended
throw and releases on its tick9. A late fourth press uses a five-tick power
stroke before release, preserving a deliberate launch rather than spawning
a floating axe. The28-tick flight, four axe rotations, four-tick catch and
seven-tick recovery remain. Only the actual axe collides; the1/2/3-tick-old
trail sprites are cosmetic, capped at3 and cleared at catch.

The three melee cuts use the shared damage/crit/strike hooks. The third hits
half again as hard; the orbit hits twice base damage, once per victim for
the whole throw. Armor is checked before damage/crit/status rolls. Wall
occlusion suppresses orbital contacts through walls. Destructibles, pillars,
rune switches and chests use the existing interaction hooks.

Original runtime masters and exact built-in imagegen prompts are under
`art/source/hero_tor/v007-runtime/`: idle, side/rear/down runs, hurt/dash,
fall, four defeat poses, rear attacks/catch and four seated stew-eating poses.
The locomotion master contains eight side and eight rear poses; six of each
are selected. Downward running uses its own six-pose master. Camp art has
no weapon. All native body candidates fit without clipping or empty frames;
source-gutter notices for several utility/rear cells remain in the report.

`npm run art:tor:install` installs96 streamed64x64 body frames (with a28px
character inside), four32px camp poses, one32px physical axe, three32px trail
atlases and eight-direction swipe/orbit data. Body frames share one64-tile
EWRAM-backed streaming allocation; the physical axe similarly keeps16 tiles.
The axe, trails and swipe effects share the body palette. Trails use muted
native palette roles and the existing global transparency blend; whole
silhouettes avoid a checkerboard trail. Up to48 trail tiles and64 swipe tiles
are optional, admitted only with the96-tile gameplay reserve available.

Room changes, falls, defeat and dash cancellation clear the axe/effects.
Changing warriors changes sprite shape correctly between Tor's64px canvas
and the others'32px canvases. No full-frame reallocation occurs while Tor's
body changes pose. The original art previews below remain archived studies.

Build: `npm run build`. Verify: `npm run test:tor`. Actual ROM captures and
results are in `build/tor-rom/`, including `tor-in-game.gif`. Checks cover
camp/save, all eight facings, directional runs, early/late links, three-hit
nonfinisher recovery, holding input, dash cancellation, physical damage and
armor gates, trail cleanup, two-knight pressure and all four defeat poses.
The Tor memory sweep (`DOF_TEST_HERO=5` with the sprite-memory script) passes
all72 arenas, leaving at least480 tiles free after room props. Camp switching
and the existing Sai/Rose/Wren combat checks also pass.

## Full swipe / swipe / swipe / spin set

The following sections describe the art studies before runtime integration.

### Current: the third swipe launches the spin

Latest effect preview: `npm run art:tor:trail` writes
`build/hero-tor-combo-trail/`, including `combo-close.gif`, `spin-close.gif`
and their slow versions. Three cosmetic afterimages reuse the actual axe
sprite rotations and positions from1,2,3 ticks earlier, at preview opacity
150/255,90/255,42/255. The oldest draws first, with each historical frame
sorted behind/in front of the torso using its own recorded position.
The leading physical axe stays fully opaque. History starts only after
release and clears on the catch, leaving one crisp caught weapon.

`tor-spin-trail.json` records this treatment. There are at most three
afterimage sprites plus one physical axe; timing, body poses, weapon path
and the three swipe clips are unchanged. No new painted source was needed.
This is RGBA preview compositing, not an installed GBA blend implementation
or a measured sprite-memory result. Runtime admission and an appropriate
blend/erasure treatment still belong to integration; trails remain cosmetic.

Rebuild with `npm run art:tor:momentum`; current outputs are under
`build/hero-tor-combo-momentum/`. `combo-close.gif` and
`combo-close-slow.gif` show the complete revised combo. Individual `spin`
and `swipe3` previews include the launching third cut so the spin has its
actual lead-in. The first two swipes and their effects are unchanged.

The third swipe now continues into full rightward extension with the axe
still held, followed immediately by open hands and a pivoting follow-through.
The axe releases on global tick51 (third-cut tick9), with no ready stance
or separate five-tick windup inserted before flight. Its launch center is
74,89 at the extended blade, rather than67,95 at the resting grip. An outward
throw impulse joins the orbital path; the body carries through rear-right,
back, rear-left and front-left views before reaching for the catch. The
existing swipe tail carries through the release instead of being cut off.

Flight remains28 ticks/four axe rotations. Catch is global79, returning
to67,95 at the waist with a four-tick brace and seven-tick recovery. Spin
body phases are2,5,5,5,5,6,4,7, with the first two coming directly from the
same new third-swipe sheet: open-hand release and turning follow-through.
The other six poses are newly drawn continuation/catch poses, with two
native mirror variants supplying the left-facing part of the turn.

Masters, exact built-in imagegen prompts and hashes are in
`art/source/hero_tor/v006-momentum-release/`. `tor-momentum.json` records
timings and trajectory. The fully extended axe crosses a nominal source
gutter; the builder extracts that entire drawing into a padded native
conversion sheet and excludes its overhang from the following empty-hand
pose. No missing weapon portion is reconstructed. Native conversion reports
have no clipping or empty-frame findings.

`tor_momentum_spin.png/.bmp/.json` contains the eight new64px candidate
spin bodies. The one physical axe remains separate during flight/catch.
These are art candidates and composited previews, not ROM integration.

### Previous: separate windup before the spin

Rebuild with `npm run art:tor:combo`. Current deliverables are under
`build/hero-tor-combo/`:

- `combo-close.gif`: complete four-hit combo at3x native scale.
- `combo-close-slow.gif`: the same sequence at half speed.
- `combo.gif` / `combo-slow.gif`: full-field versions.
- `swipe1-close.gif`, `swipe2-close.gif`, `swipe3-close.gif`, `spin-close.gif`:
  individual move loops, also available full-field and slow.
- `tor_swipes.png`, `.bmp`, `.json`:18 native held-axe poses, six per swipe.
- `swipe1/`, `swipe2/`, `swipe3/`: per-clip native4bpp atlases and reports.
- `fx/`: six original ivory/ochre/steel arc phases.
- `contact.png`, `review.json`: visual checks and exact timeline.

First swipe is a crossing forehand; second reverses into a rising backhand;
third is a heavier downward chop that returns the axe to the waist for the
throw. Starts are18,30,42; the spin starts57, with no idle frames inserted
between attacks. Normal clips last12,12,15 ticks. The approved finisher
remains44 ticks overall: release5, catch33,28 flight ticks and four axe
self-rotations. The last flight position equals the catch grip.

New originals and exact built-in imagegen prompts are in
`art/source/hero_tor/v005-combo/`, including three swipe masters, a separate
six-phase swipe effect and source hashes. New swipe poses include one held
compact double-bit axe; the finisher body remains weapon-free and composites
one separate physical axe. The preview never overlays a second weapon onto
the held-axe clips. Effects are shared across cuts with a horizontal flip
for the return and a steeper angle for the heavy cut. The far part draws
behind the torso and the near part in front. All use Tor's shared RGB555
palette, with back-to-front tail clearing in the source effect.

Native standing height stays near28px. Swipe candidate canvases are64x64 to
contain the weapon swing and overhead reach; finisher body and axe canvases
are32x32, with a20x18 physical weapon silhouette. These are art candidates,
not a measured runtime memory budget or an installed moveset. Directional
rear swipes, locomotion/utility/camp art, hitboxes, input and VRAM admission
still need production work before adding Tor as a playable warrior. Current
conversion reports contain no clipping, empty-frame or other findings.

## Earlier concept and finisher exploration

Proposed attack identity: a heavy cross-body chop, a returning cut, then a
grounded throw/spin/catch finisher. These are design intentions, not gameplay
statistics. Keep the heavy contact satisfying while making input buffering
responsive. Tor releases his axe, spins empty-handed while it makes a full
circle around him, then catches it with both hands and braces against its
weight. Feet stay at the same ground point. The axe also rotates about its
own center during flight. This replaces the earlier held-axe spin direction.
Distinguish it from Sai's jumping spin and Wren's airborne fan.

Latest timing: **about21% faster**, retaining the short double-bit hand axe
and four self-rotations. The lap now takes28 ticks rather than34, with body
phases5,4,6,6,6,6,4,7, release on5 and catch on33. Catch/recovery holds stay
unchanged. Rebuild with `npm run art:tor:hand-axe`; outputs are in
`build/hero-tor-hand-axe-snappier/`, including `orbit-close.gif` and its slow version.
The previous34-tick profile is retained in `tor-hand-axe-slower.json`.

The earlier slower revision used a full360-degree orbit over34 ticks.
The new original weapon master and exact built-in imagegen prompt are under
`art/source/hero_tor/v004-hand-axe/`. `tor-hand-axe.json` records its native
20x18 footprint, versus the previous28x16 long axe, and phase timings.
The body reuses the weapon-free v003 poses with timings5,5,7,7,7,8,4,7:
release tick5, catch39,34 flight ticks rather than16. The body turn slows
with that orbit. The physical axe makes four self-turns rather than two.
One weapon remains visible, with the same far/near depth ordering and a
matched final flight/catch position. This is still an art preview only.

Earlier long-axe preview: `npm run art:tor:orbit`, generating
`build/hero-tor-orbit/orbit-close.gif`, `orbit-close-slow.gif`, full-field
`orbit.gif` and `orbit-slow.gif`, native atlases, a contact sheet and review.
`art/source/hero_tor/v003-orbit-catch/` contains the eight original weapon-free
body poses, a separate physical axe master, exact built-in imagegen prompts
and SHA256 provenance. One axe is composited throughout; none is embedded in
the body art. Body and weapon share the16-entry palette.

Study timing: body phases4,3,3,3,3,4,3,5 ticks. Release on tick4, catch on20.
One elliptical lap and two axe self-rotations happen during16 flight ticks.
The ellipse expands from the release grip, passes behind the torso on its
far side and in front on its near side, then contracts back to the same grip.
The last flight position equals the catch position, without teleporting.
The32px body and32px axe are independent; no gameplay or hitbox is installed.

`v001-concept/concept.png` shows idle, overhead windup, front sweep and rear
sweep. `v002-spin/spin.png` adds six rotational poses with true rear, left
and front views. Both masters and exact built-in imagegen prompts are in
`art/source/hero_tor/`. Their SHA256 provenance is saved alongside each.

`npm run art:tor` builds anchored 4bpp candidates using the16-entry RGB555
palette in `hero-tor.json`. Study canvas64x64 includes weapon reach; this is
not a proposed permanently resident64px body. Separate body/weapon art and
bounded streamed effects need production design after the silhouette and
motion are approved. Candidates are written only to `build/hero-tor/`.

Earlier held-axe outputs: `warrior-comparison.png`, `spin.gif`, `spin-slow.gif`, native concept
and spin atlases, and conversion `review.json`. The spin is an isolated
body/weapon motion study with an overhead anticipation pose, not a complete
combo or a ROM capture. Heavy axe arcs and impact effects are a next pass;
directional run/idle, rear attacks, death/fall and camp activity are also
needed before roster integration. The forward normal clips and swipe arcs
are now supplied in the full attack set above.
