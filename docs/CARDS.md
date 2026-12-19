# Death of Fire: Cards

**Cards are the game's hook.** On a run you don't collect equipment, you
collect cards, from Common to Ultra-rare. You equip cards, and back at camp
you combine the copies you found to level them up. Enough copies and a card
changes into something stronger. The loop is **collect, upgrade, play**.

Cards replace gear entirely ([GEAR.md](GEAR.md) is kept only as a record of
what was built). Numbers below are placeholders until playtesting.

## Decisions

- **Cards replace gear.** No weapons, armour, charms or rings.
- **You never lose cards.** Every card you pick up is yours, even if you die
  in the first room.
- **One slot per card,** whatever its rarity. A Common and an Ultra-rare cost
  the same slot, so the choice is about what you want, not a budget.
- **Cards are equipped only at the start of a run.** Your hand is fixed
  until the run ends; a card you find joins the collection and can be
  equipped next run.
- **As many cards as the game needs.** There is no fixed number: the first
  set is the ~20 drafted below, and new cards are added over time for depth
  and longevity. The code and save format are built to hold up to 256 kinds
  of card, so adding one is data and art, not new systems.
- **Boons stay as the in-run layer.** Cinder, Spark and Hearth upgrades are
  still offered at room doors and still change each run. Cards are what you
  keep and build over many runs; boons are what you improvise in one.

## The loop

1. **Camp:** choose your hand (the cards you equip), combine copies to level
   cards up.
2. **Run:** fight through rooms; elites, chests and bosses drop cards.
3. **Home:** every card found goes into your collection, alive or dead.
4. Back to 1 with a stronger collection.

## Rarity

| Rarity | Frame | How often (Heat 0) | What they are |
|---|---|---|---|
| Common | grey | 60% | basic stats: speed, attack, health |
| Uncommon | green | 25% | stronger stats, simple twists |
| Rare | blue | 10% | power-ups: start with a boon, new move effects |
| Epic | purple | 4% | build-shaping effects |
| Ultra-rare | gold | 1% | rule-breakers: a new move, a second life |

Deeper rooms and higher Heat shift the odds toward rarer cards. Rarity sets
how often a card drops and how strong it is, never its slot cost.

## Where cards come from

| Source | Cards |
|---|---|
| Ordinary enemies | 2% chance of a Common or Uncommon |
| Elites (one a room from room 2) | 1 card |
| Cache door (chest) | 2 cards, at least one Uncommon |
| Boss | 2 cards, at least one Rare |

That's about 6 to 10 cards a run, so even a short run brings something home.
A card drops as a spinning card on the ground; picking it up shows its face
for a moment.

## Your hand: equipping cards

- **Slots:** 3 at the start, up to 6 bought at camp with Embers.
- **One copy of a card at a time.** Two Dash Distance cards don't stack in two
  slots; combine them instead.
- **The hand is set before the run and fixed until it ends.** Cards found
  on a run join the collection and can be equipped on the next one.

## Combining: levelling cards up

Copies of the same card are combined at camp. Each level needs more copies
and some Embers:

| Level | Copies to reach it | Embers |
|---|---|---|
| 1 | the first copy | - |
| 2 | 2 more | 20 |
| 3 | 3 more | 50 |
| 4 | 4 more | 100 |
| 5 | 5 more | 200 |

A level makes the card's number bigger (Attack: +10% damage a level).

**At level 5 a card transforms.** It becomes a new card with a new effect, the
"change in power". The transformed card is a new collection entry with its
own art, so maxing a card is something to show off.

## Card list (first draft)

### Basic cards (Common, Uncommon)

| Card | Each level | Transforms into | Which does |
|---|---|---|---|
| **Swift Feet** | +4% run speed | **Windrunner** | run speed, and a short burst of speed after each kill |
| **Quick Dash** | dash moves faster | **Flash Step** | the dash is near-instant and leaves an afterimage that draws attacks |
| **Long Dash** | dash goes further | **Blink** | dash through enemies, and the first enemy you pass takes a hit |
| **Quick Breath** | dash recharges faster | **Third Charge** | a third dash charge |
| **Sharp Edge** | +10% damage | **Cleave** | strikes hit everything in the arc for full damage, and the arc grows |
| **Keen Eye** | +5% critical chance | **Executioner** | crits on enemies under a third of their health always land |
| **Thick Hide** | +1 max health | **Heartwood** | +max health, and heal 1 when you clear a room |
| **Iron Skin** | 8% chance to shrug off a hit | **Bulwark** | the first hit in each room is always blocked |
| **Sure Throw** | +1 knife damage | **Twin Knives** | the knife throws a second blade |
| **Ember Sense** | +10% Embers | **Ember Magnet** | Embers fly to you from across the room |

### Power-up cards (Rare, Epic)

| Card | Rarity | What it does |
|---|---|---|
| **Cinder Seed** | Rare | start each run with Searing Strike |
| **Spark Seed** | Rare | start each run with Static Strike |
| **Ember Wake** | Rare | start each run with Ember Wake |
| **Phantom Knives** | Rare | start each run with orbiting blades |
| **Ricochet** | Epic | the knife bounces to a second enemy before returning |
| **Kindling Heart** | Epic | Burn ticks faster on every enemy you touch |
| **Lucky Door** | Epic | door upgrades roll one rarity higher |

Levels on a Seed card start the boon at a higher level (level 5: the boon
starts at its maximum).

### Ultra-rare cards

| Card | What it does |
|---|---|
| **Flare** | an L special: a burst of fire around you, paid for with magic points |
| **Phoenix** | once a run, burning out brings you back with half health |
| **Firestorm Seed** | start each run with Firestorm |

## On the GBA

- **Save data is tiny:** each card is a count and a level, 2 bytes. Room for
  256 kinds of card (transformed forms included) is 512 bytes of SRAM.
- **Card art:** a 32×32 sprite per card face (frame tinted by rarity through
  the palette, a 16×16 icon in the middle), so one frame image and one icon
  per card.
- **Card effects reuse what's built:** stat cards map onto the gear stats that
  already work (damage, crit, max health, block, move speed, dash recharge,
  knife damage, Embers found), and Seed cards hand out existing boons.

## What it changes in what we have

| Today | With cards |
|---|---|
| Gear: 4 slots, random stat rolls, lost at the end of a run | Cards: 3 to 6 slots, fixed effects, kept forever |
| Chest drops a gear item | Chest drops cards |
| Cache door: a chest of gear | Cache door: a chest of cards |
| Campsite buys flat stat ranks | Campsite combines cards and buys slots; the stat ranks become cards |
| START: the gear inventory | START: your hand and the cards found this run |

## Build order

1. **Cards and the collection:** card data, save format, drops from elites,
   chests and the boss, the pickup flash. Stat cards replace the gear stats.
2. **The hand:** equip cards at camp, effects apply in the run.
3. **Combining:** the camp screen to merge copies and level up.
4. **Transforms** and the Rare to Ultra-rare power-ups.

## Open questions

- Gold now comes home (minus a toll, see DESIGN.md "Gold"). What does it buy
  at camp that Embers don't?
