# Claude handoff: card workshop

Implement the camp collection / Enhance / Awaken / Fuse flow in the existing
GBA game, using the supplied original card art and native UI skin. Preserve
existing run, hand-selection and save behavior. The browser prototype is the
interaction reference; it is not an implementation of new ROM progression.

## Start here

- Live workspace reference: http://127.0.0.1:8071/card-menu
- Sources: `web/card-menu/app.mjs`, `model.mjs`, `index.html`.
- Rebuild reference: `npm run prototype:cards`.
- Kit: `build/card-handoff/`; shareable archive: `build/card-handoff.zip`.
- Regenerate kit: `python scripts/package_card_handoff.py`.
- In an extracted kit, run `python -m http.server 8090 --directory preview`
  and open http://127.0.0.1:8090/card-menu/ .

Use the current mobile RPG workshop styling: midnight blue, mint Enhance
buttons, lavender selected cards, light gem panels, rounded edges and clear
numbers. Older green ledger screenshots/notes record a superseded exploration.
Keep card illustrations and rarity frames central. Desktop sidebars, CSS fonts,
foldouts, Undo and sample reward buttons are designer tools, not mandatory GBA
screen content. Native layout reference is 240 x 160; use the game bitmap font.

## Asset inventory

All native sheets are uncompressed indexed 4bpp BMP + Butano sprite JSON.
Index zero is transparent magenta. PNGs are preview/export references.

| Sheet | Frame size | Order / count |
|---|---|---|
| card_face / card_back | 32 x 32 | 29 frames each; indices below |
| card_icons | 16 x 16 | 10 kinds in stable game order |
| card | 16 x 16 | 5 ground cards in rarity order |
| dof_font | 8 x 16 | Existing proportional font; metrics from include/dof_font.h |
| card_ui_panels | 32 x 32 | Panel, button, Enhance, accent, disabled |
| card_ui_symbols | 16 x 16 | Gem, spark, arrow, lock |
| card_ui_meter | 32 x 8 | Empty track, mint, lavender, level flash |
| card_bladesong | 16 x 16 | Optional paired blade/eye composite for trial fusion |

`skin.json` lists exact palettes and sheet dimensions. UI panels are original,
flat native adaptations of the browser skin: nine-slice at 8 px inset per side.
Preserve corners; tile center/edges into the destination tilemap. Do not stretch
an entire panel sprite to a window: that distorts the rim. Meter fills should
be clipped/tiled to the actual progress, leaving its endcaps intact. Colors are
snapped to GBA RGB555. Build gradients/rounding are simplified at native size.

The three UI sheets share one 16-color palette. Face/back/ground share a second;
card illustrations and the Bladesong composite share a third. Existing font
resources remain separate. UI palette allocation is new integration work: prefer
BG tiles for panel chrome, reuse palette banks, and load only visible frames.
The card atlases total 31,616 raw tile bytes; that is ROM art, not permission to
allocate every frame in OBJ VRAM. One face/back frame is 16 tiles (512 bytes),
one icon is 4 tiles (128 bytes). UI panels total 2,560 bytes, symbols 512 bytes,
meters 512 bytes, and Bladesong 128 bytes before engine conversion/deduplication.

### Stable card IDs

0 Swift Feet; 1 Quick Dash; 2 Long Dash; 3 Quick Breath; 4 Sharp Edge;
5 Keen Eye; 6 Thick Hide; 7 Iron Skin; 8 Sure Throw; 9 Ember Sense.
Rarity IDs: 0 Common, 1 Uncommon, 2 Rare, 3 Epic, 4 Ultra-rare.

Card fronts and backs: frames 0..4 are base rarities. Rare shine is 5..12;
Epic 13..20; Ultra-rare 21..28. Eight shine phases at three ticks each,
then rest, repeating every 64 ticks. Use `dof_card_art.h` for indexing.
Common and Uncommon are matte. Front icon placement: (8,7), 16 x 16.
The same illustration is used at every rarity. Keep text separate from art.

Painted masters are included separately in `masters/`. Those are suitable for
future larger card views; do not use full-resolution sources as GBA textures.
The Bladesong icon is a deliberately simple composite matching the prototype,
not a newly painted illustration; its design/recipe remains experimental.

## Player-facing vocabulary

- **Enhance**: hold to consume spare cards for growth. Helper: Hold to use spare cards.
- **Level Up!**: celebration after enough growth is accumulated.
- **Awaken**: explicitly spend gems to unlock a milestone attribute.
- **Fuse**: consume two trained source cards to create a different card.

Do not put Feed 1, Feed 3 or XP currency wallets in the player UI.

## Progression reference (values are provisional)

Port the pure reference behavior from `model.mjs`; do not infer economy from
legacy `docs/CARDS.md` rarity multipliers/copy promotions. That document labels
the new direction separately from earlier ROM rules.

- Any spare kind can Enhance any owned card. Material growth by rarity:
  20 / 40 / 75 / 120 / 200. Next-level requirement: 20 + 10 * current level.
- Growth carries through levels; all rarities reach level 12. At cap, stop
  consuming further copies. Excess growth within the final material is unused.
- Main percentage = base + per-level growth * (level - 1), independent of rarity.
  A trained Common can exceed a fresh Rare on its primary percentage.
- Rarity supplies innate traits. Level-5/9 milestones require separate awakening.
  Iron Skin: +3% dodge, then +6% dodge replacing the +3%, not stacking with it.
- One gem type. Level-5 cost by rarity: 1/2/3/4/5; level-9 cost: 2/4/6/8/10.
  Awaken in order and only once. Leveling still works without gems.
- Demo rewards: woodland 3 Common copies; elite 2 Uncommon copies + 1 gem;
  boss 1 Rare + 1 Epic copy + 3 gems. Final game drop tuning is still open.
- Inventory prototype uses one trained primary per kind/rarity stack, with
  remaining untrained spare copies. Protect that final trained copy while
  Enhancing. This inventory policy must be represented explicitly in the save.

### Hold interaction

A starts one offering immediately. While held, offer the same selected material
stack at roughly 485, 430, 375... ms intervals, with a 260ms floor. Add 160ms for
level-up impact. Release stops future consumption; finish the in-flight visual.
Stop on cap, stack depletion, a newly reached level-5/9 milestone, or screen exit.
An empty material stack stays selected and disables Enhance. Never silently
switch stacks or consume a trained last copy. Never automatically spend gems.
A deliberate new hold may continue past a locked attribute.

Animate one source card toward the recipient with ease-out travel, a small
recipient pulse, sparse sparks and interpolated growth. Level-up gets a brighter,
longer beat. Use fixed-point / integer native effects and respect sprite budgets;
reduced effects are preferable to failed allocations. Browser timing math is
illustrative: translate it to 60Hz game ticks, not wall-clock timers.

### Experimental fusion

Level 5+ Sharp Edge + level 5+ Keen Eye -> Bladesong, Ultra-rare. It cannot drop
on runs. Consume the trained primary of each source, resetting any remaining
spares to level 1 / zero growth / no awakening. Result retains the higher source
level, its growth and awakening; larger growth breaks a level tie. The model
uses damage + a second critical percentage and echo/recall traits. Fusion
cards cannot be consumed as Enhance material in this experiment. Keep the
recipe data-driven; this example does not settle the full fusion system.

## Implementation sequence and acceptance

1. Integrate native chrome and collection/detail screens without changing saves.
2. Add versioned progression storage and migration for existing collections;
   never import the browser demo save or reset the player's SRAM.
3. Add Enhance with explicit material choice, hold/release and protected copies.
4. Add gem balance / rewards / Awaken and then the optional trial fusion.
5. Verify on the ROM: card IDs/order, palette and VRAM budgets, repeated holds,
   release timing, depleted stack, cap, milestone pause, attribute replacement,
   fusion consumption, safe saving and persistence after restart.

Reference checks run for this handoff: `npm run test:card-menu`, native Python
card-art checks and package validation of 4bpp/dimensions/palettes. Existing ROM
tests are available via `npm run test:cards` and `npm run test:card-art`; no new
ROM menu/progression implementation is claimed by this kit.

## Ready-to-paste request

Implement the card workshop described in docs/art/CARD_IMPLEMENTATION_HANDOFF.md.
Use web/card-menu/model.mjs as the provisional progression reference, the current
browser workshop as the interaction reference, and build/card-handoff/native for
the native card/UI art. Preserve existing saves, stage the integration, and test
VRAM/palette headroom and progression persistence on the ROM. Do not recreate
the artwork or copy desktop-only demo controls into the GBA UI.
