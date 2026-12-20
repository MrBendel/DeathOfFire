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
  and better also need gems. Gems make deep runs worth it.
- **Some cards only come from merging,** especially at the top rarities.
  Every Ultra-rare is merge-only.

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

Merging turns specific cards into a card that can't drop. Recipes are fixed,
and the collection book shows unknown recipes as silhouettes to chase.

- **Up a rarity:** for example three levelled Rares of a family make its Epic.
- **Two families into one:** for example Swiftness + Dash makes a merge-only
  Rare; two specific Epics make an Ultra-rare (Sharp Edge + Keen Eye make
  Bladesong, as in the card-menu prototype).

## Open questions

1. **Does merging use up the cards you put in,** or only need them at a
   certain level? Using them up makes merging a real choice; keeping them
   fits "you never lose cards".
2. **Are gems kept when you die,** like cards, or partly lost like gold?
3. Level caps per rarity (for example Common 5, Epic 10) and the experience
   and gem cost curves.
