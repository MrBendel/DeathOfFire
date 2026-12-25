# Pink-red swordswoman: exploratory human alternative

Original heroine with Ryu-like traveling swordfighter inspiration: bright
pink-red hair, blue/cream clothing and a full steel sword. Two-handed forward
guard replaces the low dagger stance. Source and exact built-in imagegen prompt:
`art/source/hero_rose/v001-swordswoman/`.

Rebuild candidate: `python scripts/hero_art_pipeline.py docs/art/hero-rose.json --out build/hero-rose`.
Outputs: 23 SE blocking poses, 32 x 32, 15 opaque RGB555 colors plus transparency,
4bpp BMP, contact.png, motion.gif and review.html. No ROM art is replaced.

The reduction preserves a strong pink hair mass, ivory wraps and sword against
muted blue clothing. Four source-cell boundary findings remain (run pose 2,
attack poses 0-2); one reduced run pose shows a stray pixel from the adjacent
row's raised sword. Re-register complete poses with padded gutters before
production export. Animation cadence is inherited blocking, not final motion.
The idle forest mockup `build/hero-rose/in-scene.png` is a scale/color preview.

## Three-attack sword study

Source: `art/source/hero_rose/v002-sword-combo/attacks.png`, with its generation
prompt and provenance beside it. `hero-rose-attacks.json` defines the 24 SE
frames: forehand, returning backhand and heavy overhead cleave, eight drawings
each. Rebuild the full review with `python scripts/build_rose_attack_preview.py`.

Output: `build/hero-rose-attacks/index.html`, combo.gif, combo-body.gif,
combo-slow.gif and individual forehand.gif / backhand.gif / cleave.gif.
The review pairs a 240 x 160 forest scene enlarged 2x with a body-only 6x view.
Original game swipe art is a separate VFX layer, reused as a timing reference.
Forehand is 18 ticks, return cut 17, heavy cleave 24 (including a longer impact
pose); the combo links directly then rests. This is preview timing, not ROM
combat implementation. All attacks share one 15-opaque-color character palette.

Source cells are non-square in the generated output; uniform scale .13,
source anchor (.5,.86), native anchor (16,29) preserve body size across rows.
No native canvas clipping/empty-frame findings. Two source-cell boundary
findings remain in forehand impact/follow-through; check the original blade
and alpha fringes before production use. No production hero is replaced.

## Corrected return sweep (v003)

The returning cut is redrawn from screen-right to screen-left, with bent
elbows, shoulder rotation and a broadside left finish. Playback omits original
forward-pointing recovery drawings (source cells 5 and 21), retaining 22 native
frames. Full combo links forehand/backhand follow-through directly into the
next attack instead of pausing in guard. Individual previews still recover to
guard. Return slash VFX now sweeps right-to-left around the hilt to match the
body rather than emitting another forward arc. Frame timings: 15/15/21 ticks
standalone; linked combo is 40 ticks plus ready/rest. No production assets changed.

Current source: `art/source/hero_rose/v003-return-sweep/attacks.png` with its
prompt/provenance. Current export has 8 source-edge and 2 intentionally unused
source-cell findings, no canvas-clipping or empty-frame findings. Source alpha
fringes are thresholded by the normal conversion. Production registration and
pixel cleanup are still pending. Phone-friendly updated GIFs:
`combo-return-sweep.gif` and `combo-return-sweep-slow.gif` under the review folder.

## Grounded spin finisher and knife throw (v004)

Source: `art/source/hero_rose/v004-spin-knife/specials.png` with exact built-in
imagegen prompt and provenance. Manifest: `hero-rose-specials.json`.
Rebuild: `python scripts/build_rose_special_preview.py`.

Eight spin poses include front/side/back body drawings and keep the shared
(16,29) ground pivot. The spin lasts 19 ticks, has no jump or forward travel,
and uses a separate projected rotating swipe. The combination is forehand +
return cut + spin; the earlier heavy cleave remains a separate alternative.

Eight throw poses shift the sword into her left hand, draw a small knife in
the right, release at tick 8, follow through empty-handed and regain two-handed
sword guard. The detached knife reuses original `graphics/thief_knife.bmp`
frame 1, with a separate southeast trajectory and a short pale motion streak.
It flies outward rather than recalling on a chain. This is a provisional ranged
move, matching the existing game's R-button role; no gameplay bindings changed.

Both new body clips export to 32 x 32 at 4bpp, use the exact attack palette,
and pass conversion with zero findings. Source uniform scale .1 and anchor
(.5,.92) keep body size close to the other sword study. Sixteen frames total
8,192 raw tile bytes; do not assume they can all be loaded into OBJ VRAM.
Projectile and VFX palettes/resources are separate from the character body.

Phone-friendly outputs in `build/hero-rose-specials/`: sword-spin-combo.gif,
sword-spin-combo-slow.gif, spin-only.gif, knife-throw.gif and knife-throw-slow.gif.
The review also exports body-only spin and wide combo views. Local review is
copied to `build/hero-rose-attacks/specials.html` for the existing preview server;
phone sharing uses the inline GIFs, not a localhost URL.
No runtime art, combat code, inventory or saves are changed.

## Corrected ranged move: steel knife on a chain (v005)

This supersedes the free blue-edged projectile in the v004 preview. A new
original knife master lives at `art/source/hero_rose/v005-chain-knife/knife.png`
with the exact imagegen prompt/provenance. The converter broadens the native
blade into a readable 14 x 8 safe area within a 16 x 16 sprite; this is a steel
blade with brass guard/ring and leather grip, without glow or afterimages.

`scripts/rose_chain_knife.py` fits/indexes the knife and recolors the existing
original repeating chain texture into the swordswoman palette. Candidate files
`rose_chain_knife` and `rose_chain_links` are exported under the special-review
folder as 4bpp BMP/JSON and transparent PNG, never installed into graphics/.

The chain attaches the throwing hand to the hilt ring. It grows by repeating
link tiles clipped at the ends, remains taut outbound, and curves on recall.
Release tick 8, 12 outbound ticks, 3 extended ticks, recall begins tick 23,
and catch completes at tick 33. Body follow-through is held while the chain
extends; the empty hand returns before resuming two-handed sword guard. The
camera framing includes the entire chain and knife at maximum extension.

Rebuild with `python scripts/build_rose_special_preview.py`. Phone previews:
`knife-chain-recall.gif` and `knife-chain-recall-slow.gif`. Earlier `knife-throw`
preview names also now point to the chain version. No production sprites,
combat rules or saves change. The chain atlas has 64 original rotations;
stream/reuse only needed frames rather than allocating the whole atlas at once.

## Playable ROM character

Rose is saved variant3, available from the campfire without a rescue gate.
Approach her reading spot and press A to take control; the previous warrior
returns to their own activity. Her sword is put away while she reads.

`scripts/install_rose_art.py` combines the approved front art/combo/specials
with directional running, rear attacks and fall poses from
`art/source/hero_rose/v006-runtime-poses/`. It installs88 native32px body frames,
the original steel knife, and a blue grounded spin split into two64x32 halves.
Combat uses forehand/return/heavy timings15/15/21, with buffered links at12/12/17,
then the fourth press triggers a19-tick grounded spin with a small six-unit step.
R throws a knife on the existing extend/recall chain. Movement, dash, falls,
death and hurt flicker use her own body art. Front/rear movement and attacks
are authored; west mirrors east. Ranged body poses currently use the front view.

All conversion findings are source-edge/intentional omitted-cell findings;
the directional kit pivot was adjusted to eliminate native canvas clipping.
Further hand cleanup of the old base run/source blade boundaries can improve
the final pixels. Runtime32px frames stream rather than allocating the atlas.

Rebuild with `npm run art:rose:install`. `npm run test:rose` verifies the live
ROM's distinct cuts, grounded spin, back view, returning knife, directional
movement and dash cancellation. `test:camp-heroes` verifies swaps and saves.
