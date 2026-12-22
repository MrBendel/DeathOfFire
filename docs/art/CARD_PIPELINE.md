# Painted card art pipeline

Cards have three independent visual layers:

1. **Rarity back:** a split ember-seed emblem, in five tier colors. Bound
   Common edges grow into leaf corners, faceted stones, wing brackets, and
   the Ultra-rare twin-flame crown.
2. **Front template:** the matching frame with a quiet artwork window.
3. **Artwork:** one original illustration per card kind, reused at every
   rarity. The first ten kinds match the order in `src/dof_cards.cpp`.

The colors follow the game's muted ivory, sage, misty blue, lavender, antique
gold and deep plum. Tier ornament shapes supplement color differences.
Names and effects remain game text rather than being baked into the images.

## Sources and manifest

Built-in imagegen produced the original [frame sheet](../../art/source/cards/v001-painted/frames.png)
and [artwork sheet](../../art/source/cards/v001-painted/artwork.png).
Exact prompts: [frames](cards-frames-prompt.txt), [artwork](cards-artwork-prompt.txt).
The private source folder also stores their generation provenance.

[cards.json](cards.json) defines input paths, grid boundaries, palette choices,
card-kind order, rarity order, native registration and reveal timing. The
measured artwork column boundaries keep the wing and comet tails intact.
The converter rejects opaque backgrounds, empty cells, or artwork crossing
those boundaries. It removes low-opacity background haze, crops cutouts,
reduces them with box sampling, and indexes them into fixed GBA palettes.
It does not generate substitute drawings.

## Regenerate and review

- `npm run art:cards:preview`: candidate exports and review only.
- `npm run art:cards`: install the exports into `graphics/`, regenerate
  `include/dof_card_art.h`, and update the documentation contact sheet.
- `npm run art:preview`: open `/cards` for the card studio. Choose any kind
  and tier, view either side, and play the reveal.
- `npm run test:card-art`: native asset checks and a real ROM pickup test.
- `npm run test:cards`: collection, saving, drops and hand-selection checks.

Build output is in `build/card-art/`: transparent PNGs, 4bpp BMPs, the full
gallery, a forest reveal GIF, and `masters/` with separate full-resolution
artwork and frames. These masters retain the source detail for future larger
collection-book views. The normal game build consumes committed native BMPs
and does not require imagegen or the private source images.

## Native contracts

| Layer | Frame | Frames | Palette |
|---|---|---|---|
| `card_back` | 32×32 | five bases + 24 shine frames | shared frame palette |
| `card_face` | 32×32 | five bases + 24 shine frames | shared frame palette |
| `card_icons` | 16×16 | ten kinds | one shared artwork palette |
| `card` | 16×16 | five ground drops | shared frame palette |

The card silhouette fits `(5,1)` to `(27,31)` in a 32×32 frame. The
Ultra-rare crown and tip stick out past that (`crowned_boxes`), so its body is
as tall as every other rarity's. Fronts reserve
the exact 16×16 window `(8,7)` to `(24,23)` for artwork. Illustrations fit a
14×14 safe area inside their 16×16 cards. Ground cards use the rarity backs,
reduced from the original painted sources, inside `(3,1)` to `(13,15)`.

All exports are indexed 4bpp, with transparent magenta at index zero. The
five backs, five fronts and five drops share one identical 16-color palette;
the ten illustrations share a second. The four atlases total 31,616 raw tile
bytes. A revealed card uses the existing two-sprite arrangement: front plus
artwork. Its back replaces the front texture rather than adding a sprite.

## Pickup reveal

The card holds its rarity back for eight gameplay ticks, turns edge-on over
eight ticks, then opens to the illustrated front over eight ticks. Artwork,
name, effect and progress appear at the midpoint. Timing is generated from
the manifest and shared with the previews.

The back-to-front swap reuses the existing tile block or an already resident
front. Optional visual allocation and the existing resource headroom checks
allow the reveal to be skipped safely; the card is saved before visuals are
created. Existing rarity sounds, impact pauses and collection rules remain.

To add a kind, append it to the game data and manifest, add its source cell,
and regenerate. Keep existing kind IDs and tier order stable. A new kind needs
new artwork while reusing all five backs and front templates.

## Rarity contrast and shine

Neutral painted rim shades are assigned to the tier's own two-color ramp,
so quantization cannot turn a green or blue border back into grey. Common
and Uncommon remain matte. Rare, Epic and Ultra-rare each append eight
animated frames after the five base tier frames. A diagonal highlight sweeps
the card; Epic adds a small star glint, and Ultra-rare adds larger glints.
The front artwork window stays clear of the shine.

The sweep runs for 24 ticks followed by a quiet rest, repeating every 64
ticks. It plays during pickups and on equipped cards in the hand screen.
Same-tier cards animate in sync and share resident frames. Frames reuse the
existing card tile block and palette, adding ROM art but no extra effect
sprite. The ROM art test also finds a Rare drop and checks that its shine
changes frames while retaining one 16-tile allocation.
