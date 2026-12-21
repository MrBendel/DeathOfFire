# Camp card progression prototype

Run `npm run prototype:cards` and open `/card-menu` on the art preview server.
Sources live in `web/card-menu/`. The preview reuses committed card frames,
rarity shine, icons, camp background and the game font at native 240 x 160.

This browser experiment replaces the earlier rarity-XP / copy-promotion UI.
It does not change the ROM, SRAM or its implemented progression. The separate
`dof.card-menu-prototype.v3` browser save supports Undo and Reset demo.

## Direction

- Any spare card can feed another card. There are no experience wallets.
  Growth stays on the recipient; higher rarity materials give more growth.
- Level determines the primary percentage. All rarities can reach level 12.
  A Common Sharp Edge at level 6 gives +15% damage; a Rare at level 1 gives
  +5%. Rarity adds innate traits: the Rare also has crit damage and bleed.
- Milestones at levels 5 and 9 add or improve attributes. Iron Skin gains
  dodge +3%, then replaces it with dodge +6%; these bonuses do not stack.
  Each milestone requires an explicit gem awakening after reaching its level.
- Training does not change rarity. These values and traits are tuning examples.

## Gem milestones

One shared gem type awakens level-5 and level-9 attributes. Costs are
`(rarity index + 1)` gems at level 5 and twice that at level 9: Common 1/2,
Uncommon 2/4, Rare 3/6, Epic 4/8 and Ultra-rare 5/10. Values are provisional.
Main-stat leveling continues even if you cannot afford an awakening. Innate
rarity traits require no gems. Milestones must be awakened in order, once each.
Feed and Traits both offer the Awaken action with the cost and balance visible.
Undo restores gems and attributes together. Existing level-5+ sample cards
start with their first milestone already awakened; new drops start unawakened.
Fusion carries the stronger source's awakening along with its level/progress;
remaining source spares lose their awakening when the trained copy is consumed.
The v3 demo key resets the earlier browser sample; ROM saves are untouched.

## Screens and controls

Collection has six entries per page, including separate Common and Rare
versions of the same card. Inspect opens Card view, Feed, Traits and Fuse.
Feed previews the next level and percentage, with the next attribute and its
gem cost. Awaken spends gems explicitly; feeding never spends gems.
Use the feeder selector or Q/E to choose material. Enter/Space acts as A;
Escape/Backspace as B. Arrows move selection; Q/E changes collection pages.
Mouse/touch and the surrounding accessible HTML controls mirror the actions.
Sample runs award copies. Elite hunts also grant 1 gem, boss clears 3.
The demo starts at zero gems so the earn / train / awaken loop can be tried.

One trained primary is stored per kind/rarity stack. Additional copies are
untrained spares; feeding protects the last trained copy of each stack.
This avoids accidental loss during the experiment, but is a provisional
inventory policy. Growth carries through levels, and feeding stops at cap.
The final material may have excess growth; unused additional copies are kept.

## Experimental fusion

Level 5+ Sharp Edge + level 5+ Keen Eye creates Bladesong, a fusion-only card
with damage, critical chance and an echo trait. Runs cannot drop Bladesong.
Its paired icons are placeholder art. It uses the existing Ultra-rare frame.
The recipe, rarity and abilities are examples, not settled design.

Fusion consumes the two trained primary copies; any remaining spare copies
return to level 1 with zero growth. The result preserves the higher source
level and its growth (greater growth breaks a level tie). The interface
states the consumption policy before crafting. Undo can restore both cards.
Fusion cards are excluded from feeding materials to protect the experiment.

## Validation

`npm run test:card-menu` covers cross-kind feeding, rarity-independent main
stats, growth carry, last-copy protection, level caps, milestone replacement,
immutable transactions, fusion eligibility and source consumption, fusion-only
rewards and save validation. Browser checks cover feeding Iron Skin into its
level-5 training, earning an elite gem and awakening dodge, plus fusion,
Undo and Reset.

## Earlier ledger study

The card room uses a moss-green ledger theme with parchment gem panels,
muted brass rules, coral selected actions and restrained diamond ornaments.
The native canvas retains the existing game font, card frames and artwork;
the camp background shows faintly through its green bookcloth surface.
The desktop controls use matching serif typography and squared wood/brass
frames, with designer explanations in an expandable ledger-notes section.

Reference studies: `assets/ui_and_fonts/commu07_1.png` (slender gold/wood
menu borders), `commu08_1.png` (parchment and quiet ledger rules), and
`commu09c_1.png` (green book cover, coral geometry, gold corner details).
These informed the original CSS/canvas chrome; the extracted sheets are
reference material and are not runtime dependencies of this prototype.
No progression rules or game art palettes changed in this visual pass.

## Hold-to-feed interaction

Feed uses one Hold to feed button instead of quantity choices. Hold the mouse,
touch or Enter/Space to stream spare copies from the selected feeder stack;
release to stop. Each copy flies into the recipient with a pulse, sparks and
an animated growth bar. Level-ups have a longer, brighter beat. The stream
accelerates from roughly half a second per card to a quarter second. Reduced
motion disables the flight, scaling and sparks while retaining progress feedback.

A hold stops at a newly reached level-5/9 milestone, the level cap, or when
its chosen stack has no spares. The final trained copy remains protected.
The empty feeder stays selected until another is chosen. Further deliberate
feeding can continue past a locked attribute; gems are never spent by feeding.
Pointer cancellation, window blur and tab hiding also stop the stream.
Every completed hold is one Undo transaction, restoring all consumed copies
and growth together. A tap offers one card; assistive button activation also
supports one offering at a time.

Browser checks: a 700ms hold consumed two copies and release stopped the
stream; Undo restored both. A longer hold exhausted three spare copies and
kept the final trained card without consuming a different stack.

## Current direction: mobile RPG workshop

The latest visual pass replaces the ledger theme with a playful mobile RPG
workshop: midnight-blue surfaces, lavender highlights, mint upgrade actions,
rounded panels, generous touch targets and raised button feedback. Original
painted card sprites and the native game font remain inside the 240 x 160
preview; surrounding controls use bold, readable system typography. The gem
balance gets its own bright panel, and rules stay in an expandable section.
The narrow layout stacks the workshop and reward panels vertically.

The single hold-to-feed action includes accelerating offerings, card pulses,
sparks, growth interpolation and a longer level-up beat. Browser verification
confirmed that a long hold on level-4 Iron Skin stops after reaching level 5,
leaving two spares and spending no gems. Previous hold/release, stack exhaustion
and grouped Undo checks still apply. This is a browser presentation experiment;
no new ROM art or gameplay changes are included.

Keyboard hold was also checked: Enter streamed the remaining two spares,
kept the empty feeder selected, and disabled feeding until a new material
was chosen. Undo restored both copies.

## Player-facing terminology

The card action and screen use **Enhance** / **Enhance card**, with the helper
“Hold to use spare cards.” **Awaken** unlocks gem milestones and **Fuse**
creates a different card. Internal feeding identifiers retain their names.
