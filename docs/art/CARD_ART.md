# Card art brief

Cards are the game's hook (`docs/CARDS.md`): you find them on runs, keep them
forever, combine copies into rarer tiers and choose a hand of them at camp.
The painted card pipeline now exports rarity backs, front templates, and
separate artwork. See [CARD_PIPELINE.md](CARD_PIPELINE.md) for source files,
regeneration, native previews, and palette rules. The old procedural drawing
code has been retired.

![Painted rarity backs, front templates, artwork, and ground cards](card-art.png)

## What's needed

Four sprite sheets. Keep the sizes, frame order and file names when replacing
the art. The pickup reveal uses the rarity back, then the illustrated front.

| File | Frame size | Frames | Shown |
|---|---|---|---|
| `graphics/card_back.bmp` | 32×32 | 5 tier bases + 24 shine frames | The rarity back before the pickup reveal |
| `graphics/card_face.bmp` | 32×32 | 5 tier bases + 24 shine frames | The card flipping over above the hero when picked up; the slots on the hand screen; later the collection book |
| `graphics/card_icons.bmp` | 16×16 | one per card kind (10 now) | Drawn over the middle of the face |
| `graphics/card.bmp` | 16×16 | 5, one per tier | The card lying on the ground after a drop |

Tier order everywhere: **0 Common, 1 Uncommon, 2 Rare, 3 Epic, 4 Ultra-rare.**
Frames stack top to bottom (a 32×160 image for the faces).

## Hardware rules

These follow `docs/ART_SPEC.md`:

- **Format.** 4bpp indexed BMP. Index 0 is the transparent colour, magenta
  `#f800f8`.
- **Palettes.** One 16-colour palette per sheet, shared by all of its
  frames. That leaves **15 colours for all five tiers together** on the face
  sheet, and 15 for all the icons together.
- **Sharing palettes.** If `card.bmp` uses exactly the same palette as
  `card_face.bmp`, it costs no extra palette slot. That's recommended.
- **Palette budget.** A flip needs two free sprite palettes, one for the face
  and one for the icons. In a crowded fight the game skips the flip, and the
  card still goes into the collection. Fewer distinct palettes mean the flip
  shows more often.
- **Sprite JSON.** Each sheet has a `.json` next to it, for example
  `{"type": "sprite", "height": 32, "bpp_mode": "bpp_4"}`. Keep it.

## The card face (32×32 per tier)

- **The card.** The card is about 22×30 and centred, with transparent space
  around it. It's an upright card at native resolution with no scaling, so
  it should read as one shape at a glance.
- **The icon window.** The middle 16×16, pixels x 8–23 and y 7–22, sits
  under the icon. The game draws the icon 1 px above centre. Keep that area
  a quiet, dark, even tone so any icon reads on it. Nothing important should
  go there.
- **Showing the tier.** The tier has to read from the frame alone, at a
  glance, on both the forest's greens and the canyon's sand.
  - Use the usual loot colours: grey, green, blue, purple and gold. Players
    already know them.
  - Rarer cards should also look richer. Pips at the bottom (one per tier) do
    this now. Corner ornaments, a gem or a more elaborate border are all fine.
  - Ultra-rare cards fuse two Epics (Bladesong, Stormstride, Old Oak), so
    their frame should feel special, not just gold.
- **No text on the art.** The game writes the name, effect and progress under
  the card in its own font.

## The card icons (16×16, one per kind)

- **Order.** Frame *n* is card kind *n* in `src/dof_cards.cpp`.
- **Adding cards.** New cards are appended at the end, so new icons go at the
  bottom of the sheet. Never reorder.
- **Silhouette.** Each icon needs a 1 px dark outline and should stay within
  about 14×14. It must read on the face's dark body (`#282038` now).
- **Palette.** All icons share one palette. Choose 15 colours that cover them
  all: steel, fire, health, wind and so on.

| # | Card | What it does | Placeholder | Ideas |
|---|---|---|---|---|
| 0 | Swift Feet | faster running | cyan chevrons | winged boot, running feet |
| 1 | Quick Dash | faster dashes | lightning bolt | bolt, motion streak |
| 2 | Long Dash | longer dashes | long arrow | long streak, comet |
| 3 | Quick Breath | dash recharges faster | green circular arrow | breath swirl, hourglass |
| 4 | Sharp Edge | more damage | sword | blade, whetstone |
| 5 | Keen Eye | critical chance | eye | eye, crosshair |
| 6 | Thick Hide | more max health | heart | heart, hide |
| 7 | Iron Skin | chance to shrug off a hit | shield | shield, iron plate |
| 8 | Sure Throw | projectile damage | knife | throwing knife |
| 9 | Ember Sense | more Embers | flame | ember, glowing eye |

More kinds are coming: power-up cards that unlock moves, and the Ultra-rare
fusions. Leave room in the icon palette for them.

## The ground card (16×16 per tier)

- **The shape.** A small card lying on the floor, about 10×14, with the tier
  colour obvious. It sits among Embers, hearts and gear drops, so it has to
  read as "a card" and not as one of those.
- **The bob.** The game bobs it 1–2 px. Don't draw a shadow; the game adds
  one.

## Style

- **Match the game.** Follow the game's own original art: `docs/ART_SPEC.md`
  and the room tiles' soft-edged pixel style.
- **Original designs only.** Don't imitate any other game's card frames,
  card backs or rarity gems.

## Replacing the placeholders

1. **Use the painted source pipeline.** `npm run art:cards` converts the
   original source images registered in `docs/art/cards.json`. It exports
   all four sheets and the preview. It does not draw placeholder replacements.
   `npm run art:cards:preview` creates candidate exports without installing.
2. **Check.**
   - `node scripts/build.mjs` builds the game.
   - `npm run test:card-art` checks the native layers and the back-to-front reveal.
   - `npm run test:cards` drops 40 cards and saves `build/cards/card-flip.png`
     (the flip in the forest) and `build/cards/hand-choose.png` (the hand
     screen).
3. **Commit the sources.** The game's sheets in `graphics/` are original art
   and can go in the public repo. Source images belong in the private
   `art/` repo, like the other pipelines (`docs/art/PIPELINE.md`).

## Later (not needed yet)

- **A larger card** for the collection book, up to 64×64.
- **A combine effect** for three copies becoming one rarer card at camp
  (step 3 of `docs/CARDS.md`).
