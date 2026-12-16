# Cairn Hurler

An original bare-stone relative of the Mossback Mauler. It has no club, roots
or moss: a slate face and plate shoulders, two recessed amber eyes, and massive
empty rock hands distinguish its ready pose. It scoops a boulder, cocks it
behind its shoulder and releases it toward a marked spot.

## Gameplay

- Six base HP, slow movement and reduced knockback. Keeps roughly 65–95 world
  units of spacing when not attacking; throws within 120 units.
- The 64-tick attack uses eight poses with durations 8, 8, 6, 10, 4, 6, 10, 12.
  It locks the player's ground point when wind-up starts. Release is tick 32;
  the separate projectile replaces the rock in its hand at the release pose.
- A floor marker warns during wind-up and flight. Flight lasts 40 ticks;
  the rock moves along a fixed horizontal path with a high vertical arc and
  a moving ground shadow. It never homes toward the player.
- Only impact deals damage, within 18 world units plus player radius. Rocks
  fly over floor obstacles; they do not damage the player while airborne.
  A six-tick impact flash finishes before the marker is removed.
- Recovery leaves it open. A stone already thrown can finish after its caster
  dies; clearing the room, changing rooms, entering a test encounter or dying
  removes remaining stones and their markers/shadows.
- Appears from room three, replacing the Mauler's existing melee slot on
  alternating waves. Wave population is unchanged.

Hold **R + L + B** in a non-boss room to isolate it in a playtest encounter.
The normal R-button chained dagger is useful against its ranged spacing.

## Art and files

The source was generated with the built-in image tool using our original
Mauler atlas as a visual-family reference. No extracted reference pixels are
included. The source atlas has five rows: SE movement, SE throw, death, NE
movement and NE throw, eight drawings each. West mirrors those two views.
The death uses the SE rubble strip.

- Source: `art/source/enemies/cairn_hurler/v001/hurler.png`.
- Exact prompt: `hurler-prompt.txt`, also saved beside the source with its
  SHA-256 hash and generation provenance.
- Manifest: `hurler.json`; 64×64 cells with fixed clip ground anchors.
- Runtime: `graphics/cairn_hurler.bmp` / `.json`, 40 poses plus hit flash,
  82 KiB of uncompressed 4bpp tiles.
- Projectile: `graphics/cairn_stone.*`, a small code-native four-frame rotating
  rock built by `scripts/enemy_marker_art.py`. It reuses the Hurler's palette.
- The body, projectile and borrowed `mauler_mark` floor warning share the
  Censer Wisp / Ember Glob palette bank, adding no new palette bank.

`npm run art:enemies` reproduces the exports, clip header and `/enemies/hurler`
viewer. `npm run test:hurler` exercises the actual ROM without editing RAM:
all movement/throw/death poses, both back-view strips, release timing, arc
height, fixed targets, a successful sidestep, landing-only damage and cleanup.
