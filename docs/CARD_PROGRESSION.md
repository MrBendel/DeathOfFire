# Death of Fire: Card progression

How cards grow once you own them. This records decisions made in December
2026 and follows the "cards feed cards" direction in [CARDS.md](CARDS.md)
(levels, gems, awakening at levels 5 and 9). Numbers are placeholders until
playtesting. The ROM still uses the older copy-promotion rules; nothing here
is built yet.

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
| Knife (Sure Throw) | +knife damage | knife pierces | knife bounces to a second enemy | knife returns twice |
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
