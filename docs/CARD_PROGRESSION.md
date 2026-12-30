# Death of Fire: Card progression

How cards grow once you own them. This records decisions made in December
2026 and follows the "cards feed cards" direction in [CARDS.md](CARDS.md)
(levels, gems, awakening at levels 5 and 9). Numbers are placeholders until
playtesting.

## Built so far: the card workshop

The camp workshop from Codex's handoff
([CARD_IMPLEMENTATION_HANDOFF.md](art/CARD_IMPLEMENTATION_HANDOFF.md)), with
Enhance taking **only copies of the same card** (same kind and rarity).

- **Opening it:** L or the camp menu, or SELECT on the hand screen (it comes back
  there). Code: `src/dof_workshop_scene.cpp`.
- **Collection:** every card you own, twelve to a page, rarest first; each
  rarity of a kind is its own card with its own level. A opens a card.
- **One cursor, one help bar:** a hand does all the pointing (a held
  direction repeats), and the bar along the bottom always says what A does
  there, or why it can't, with B: Back beside it.
- **Collection marks:** a mint arrow on a card that can be enhanced, a gem
  on one with an attribute ready to awaken.
- **Card screen:** three windows. The card; the commands under it (Enhance,
  Fuse, Scrap; one that can't be used is dimmed, and Fuse is only listed for
  a card with a recipe); and its numbers: rarity in its own colour,
  "Lv 5 -> 6", "+13% -> +15%", the growth meter and the spares. L/R change
  card.
- **Attributes** are a row of stat icons with their numbers underneath;
  locked ones are dimmed, with a lock and the level that unlocks them. Right
  steps over to them, a pop-up says what the chosen one does, and the help
  bar how to get it. One that can be awakened pulses; A there awakens it.
- **Stat icons are placeholders** (`card_ui_stats`, drawn by
  `npm run art:workshop`) until Codex draws the real ones: 16x16, one per
  stat in card_stat order, plus dimmed copies and a small lock.
- **Enhance:** hold A. Spare copies fly into the card, each one sooner than
  the last (29 frames apart down to 16, a little longer after a level-up).
  Letting go stops it; the copy in flight still lands. It also stops when
  the spares run out, at level 12, and on reaching level 5 or 9 with that
  attribute still locked; a new hold carries on past it. The last copy is
  never used. Growth per copy: 20 / 40 / 75 / 120 / 200 by rarity; a level
  needs 20 + 10 x level.
- **Main stat** grows with level, whatever the rarity (Sharp Edge: +5%
  damage at level 1, +2% a level). **Rarity** adds attributes from the
  start: Uncommon one, Rare two, Epic and Ultra-rare three. **Levels 5 and
  9** add one each once awakened.
- **Awaken:** spends gems, never automatically: rarity + 1 gems at level 5,
  twice that at level 9.
- **Gems:** 1 from every elite, 3 from each boss, saved at once and kept on
  death. The run-end screen shows them.
- **Fuse:** Sharp Edge + Keen Eye, both level 5 or more, make **Bladesong**
  (Ultra-rare, never drops). The preview names the result and its level and
  says both are used up; A confirms. The trained copy of each is used; their
  spare copies stay, back at level 1. Bladesong keeps the stronger card's
  level, growth and awakening. A second Bladesong is a spare to Enhance it.
- **Scrap:** a spare copy for Embers (1 / 3 / 8 / 20 / 50 by rarity), after
  a confirm. The last copy is kept.
- **Hand:** the hand screen lists each rarity separately; A on another
  rarity of a kind in the hand swaps it in. The hand's stats use each card's
  level and unlocked attributes.
- **Save:** a new training block after the collection in SRAM (levels,
  growth, awakenings, gems, the hand's rarities). An older save gets it on
  its first boot, with every card at level 1 and no gems; its cards stay.
- **Every attribute works in play:** for now they use stats the run already
  has (damage, critical, dodge, hearts, speed, dash, knife, Embers). Effects
  like double hit, reflect, regen and bleed come with the families below.
- **Art:** Codex's card faces, backs, shine and workshop skin; the buttons,
  meter, selection ring and backdrop are cut from that skin at native size
  by `npm run art:workshop` (`scripts/build_card_workshop_ui.py`).
- **Test:** `npm run test:workshop`.
- **Not yet:** Ascend, the other fusion recipes and families, the
  collection book, level caps by rarity.

## Sure Throw, the projectile card

- **Every level:** projectile damage, +25% at level 1 and +5% a level. It
  covers the thrown weapon, Wren's arrows, Tor's flying axe, and four
  power-ups: Phantom Knives, Cinder Bomb, Volt Boomerang and Ember Flock.
- **Levels 5 and 9, once awakened:** +1 projectile each, whatever the rarity.
  Two extra is the most (`max_extra_projectiles`).
- **What an extra one is:** another thrown weapon, 12 degrees to the side and
  without a chain; another arrow in each of Wren's volleys; another axe on
  Tor's circle; one more orbiting knife, bomb and boomerang each. Ember Flock
  gets the damage but no extra bird.
- **Extras do half damage** (never below 1), so the first one isn't simply
  double damage. Each can hit a foe the main one also hits.
- Extra throws, bombs and boomerangs are skipped when sprites run low.
- **Test:** `npm run test:extra-shots`.

## Decisions

- **Rarity is fixed.** A card is born Common, Uncommon, Rare, Epic or
  Ultra-rare and stays that way. "Attack" is a *family*: Common Attack,
  Rare Attack and Ultra-rare Attack are separate cards.
- **Duplicates give experience.** A spare copy of a card feeds that card's
  experience. Enough experience lets you level it up at camp.
- **Levels raise the main stat** a little at every level.
- **Higher rarities gain attributes as they level.** Each attribute is fixed
  per card (no random rolls): easier to balance, easier to draw.
- **Gems** are a rare currency found on runs (elites, bosses, chests, more
  at higher Heat). Embers pay for levelling Common and Uncommon cards; Rare
  and better also need gems. Gems make deep runs worth it. Gems are kept
  when you die, like cards; only gold is partly lost on the way home.
- **Some cards only come from merging,** especially at the top rarities.
  Every Ultra-rare is merge-only, and merging uses up its inputs.

## Attributes by rarity

| Rarity | Attributes | When they unlock |
|---|---|---|
| Common | 1 (the family's main stat) | from the start |
| Uncommon | 1, stronger | from the start |
| Rare | 2 | second at level 5 |
| Epic | 3 | second at level 5, third at level 9 |
| Ultra-rare | the Epic's 3 + one unique effect | all three from the start, unique at level 5 |

So one levelled high-rarity card is a small build in a single slot, which is
why rarity is worth chasing when every card takes one slot.

## Families (first draft)

Each new attribute stays in the family's theme. Where a family matches one
of today's ten basic cards, that card is named.

| Family | Main stat | Rare adds | Epic adds | Ultra-rare unique |
|---|---|---|---|---|
| Attack (Sharp Edge) | +damage | crit chance | double hit chance | crits set enemies burning |
| Defense (Iron Skin) | -damage taken | dodge chance | reflect damage | a dodge recharges your dash |
| Vitality (Thick Hide) | +max health | heal a little each room | hearts heal more | once a run, survive a killing blow |
| Regen | slowly heal over time | heal faster while untouched | kills heal a little | overhealing becomes a short shield |
| Bleed | lose health slowly; missing health adds attack | missing health also adds crit | bleeding stops at 1 HP | under 25% health, hits steal life |
| Swiftness (Swift Feet) | +run speed | +dash distance | dashing leaves a fire trail | speed boost after each kill |
| Dash (Quick Breath) | +dash charge | longer dash invulnerability | dashing through enemies hurts them | a double dash makes a shockwave |
| Projectile (Sure Throw) | +projectile damage | +1 projectile (built: awakened at level 5) | +1 projectile (built: awakened at level 9) | knife returns twice |
| Spin | +spin damage | spin pulls enemies in | spin leaves a ring of fire | spin charges the L special faster |
| Fortune (Ember Sense) | +Embers | gem find | pickups fly to you | elites drop a card |

Later families: Burn (longer burn, spreading, explosions), Lightning (chains,
more jumps), Magic (more MP, MP regen, cheaper specials).

**Regen and Bleed are meant to pair:** Bleed rewards low health, Regen keeps
you alive there, so together they make a "ride the edge" build. Bleed is a
deliberate glass-cannon choice; if a Common Bleed proves a trap for new
players, move the 1 HP floor down to Common.

**Needs the health meter.** Slow healing, bleeding and "missing health adds
attack" need health as a bar, not today's 3 points. The meter has to come
before or with these cards.

## Merging

Merging happens at a camp station (a forge). It turns finished cards into a
card that can't drop. Recipes are fixed; the collection book lists the ones
you've found and shows the rest as silhouettes to chase.

**Rules**

- **The cards you put in are used up.** Each merge is a real choice, and
  duplicates and levelling stay worth something over a long collection.
  "You never lose cards" is about death; merging is your own choice and
  always gives back more than it takes.
- **Inputs must be levelled:** max level to ascend, level 5 to fuse.
- **Investment carries over.** The new card starts at a level based on its
  inputs, and gems spent on them count toward its next unlocks.
- **The result beats its inputs:** a fused card holds both families in one
  slot, freeing a slot in your hand.
- **Preview, then confirm.** The forge shows the new card and its attributes
  before anything is used up; a merge can't be undone.
- **The book remembers** a family you merged away.

**Ascend (one family):** two max-level cards of the same family and rarity,
plus gems, make the next rarity up. Example: two max-level Rare Attacks make
an Epic Attack. Drops reach Rare; ascending is the reliable road to Epic.

**Fuse (two families):** two cards of different families make a merge-only
card with both main stats and a combined effect.

### Rare fusions (two Rares)

| Card | Recipe | Combined effect |
|---|---|---|
| **Slipstream** | Swiftness + Dash | a dash right after a kill costs no charge |
| **Cyclone** | Attack + Spin | the spin strikes twice |
| **Ironbark** | Defense + Vitality | the first hit in each room is blocked |
| **Ember Heart** | Regen + Bleed | health you bleed away comes back on kills |
| **Pickpocket** | Knife + Fortune | knife hits knock Embers loose |
| **Thorn Ward** | Defense + Spin | spinning knocks projectiles back at enemies |

### Ultra-rare fusions (two Epics)

An Ultra-rare keeps all six attributes of its two Epics and adds a unique
effect at level 5.

| Card | Recipe | Unique effect |
|---|---|---|
| **Bladesong** | Attack + Knife | every third strike also throws a knife |
| **Stormstride** | Swiftness + Dash | dashes recharge while you run |
| **Old Oak** | Defense + Vitality | standing still roots you: much less damage taken, slow healing |
| **Phoenix** | Vitality + Regen | once a run, burning out brings you back at half health |
| **Bloodfire** | Attack + Bleed | missing health also adds burn; crits at low health explode |
| **Tempest** | Spin + Dash | every dash ends in a free spin |
| **Ember King** | Fortune + Swiftness | picking up Embers briefly boosts speed and damage |

Every family appears in at least one recipe. Bladesong, Stormstride, Old Oak
and Phoenix reuse names from the older Ultra-rare list in
[CARDS.md](CARDS.md), moved onto the new families. Later families (Burn,
Lightning, Magic) get their own recipes when they're added.

## Open questions

1. Level caps per rarity (for example Common 5, Epic 10) and the experience
   and gem cost curves.
