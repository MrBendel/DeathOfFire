# Death of Fire: Cards

**Cards are the game's hook.** On a run you don't collect equipment, you
collect cards. Each card, such as Attack, comes in rarity tiers from Common
up to Epic (a few reach Ultra-rare), and a rarer copy is a stronger version.
You equip cards, and back at camp you combine copies of the same card and
tier to make the next tier up. The loop is **collect, upgrade, play**.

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

1. **Camp:** choose your hand (the cards you equip), combine copies to raise
   cards to a rarer tier.
2. **Run:** fight through rooms; elites, chests and bosses drop cards.
3. **Home:** every card found goes into your collection, alive or dead.
4. Back to 1 with a stronger collection.

## Rarity: every card has tiers

A card is a **kind** (Sharp Edge, Long Dash, Phoenix) at a **tier**. The same
kind can drop at any tier it has, and a higher tier is the same card made
stronger. Sharp Edge at Common is +5% damage; at Epic it's +25% damage and it
gains Cleave.

| Tier | Frame | Chance a drop is this tier (Heat 0) |
|---|---|---|
| Common | grey | 60% |
| Uncommon | green | 25% |
| Rare | blue | 10% |
| Epic | purple | 4% |
| Ultra-rare | gold | 1% |

- **Each kind has a tier range.** Basic stat cards run Common to Epic.
  Power-up cards start higher (Rare to Epic).
- **Ultra-rare cards combine stats.** An Ultra-rare carries two cards in one:
  both stats and both Epic twists, in a single slot. They're made by fusing
  two different Epics, or (rarely) found that way. A few Ultra-rares are
  unique cards that exist only at that tier (Phoenix).
- **The top tier adds a twist,** not just a bigger number: Long Dash at Epic
  is **Blink** (dash through enemies). Reaching the top of a card is the
  "change in power" and has its own name and art.
- Deeper rooms and higher Heat shift the odds toward rarer tiers. Tier never
  changes slot cost.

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
- **One of each kind.** You can't equip Sharp Edge twice, even at two tiers;
  you equip your best copy.
- **The hand is set before the run and fixed until it ends.** Cards found
  on a run join the collection and can be equipped on the next one.

## Combining: raising a card's tier

At camp, **3 copies of the same card at the same tier combine into 1 copy at
the next tier**, plus some Embers:

| Combine | Gives | Embers |
|---|---|---|
| 3 Common | 1 Uncommon | 10 |
| 3 Uncommon | 1 Rare | 30 |
| 3 Rare | 1 Epic | 80 |

So an Epic Sharp Edge is one lucky drop, or 27 Commons ground up over many
runs. Duplicates are never wasted, and a rare drop is a shortcut.

**Fusing two Epics makes an Ultra-rare.** Any two *different* Epic cards fuse
into one Ultra-rare that has both cards' stats and twists, for 200 Embers.
It frees a slot, which is the reason to do it:

| Fuse | Ultra-rare | Does |
|---|---|---|
| Epic Sharp Edge + Epic Keen Eye | **Bladesong** | +25% damage, +15% crit, Cleave and Executioner |
| Epic Long Dash + Epic Quick Breath | **Stormstride** | further, faster-recharging dashes; Blink and a third charge |
| Epic Thick Hide + Epic Iron Skin | **Old Oak** | +40% max health, 16% block, Heartwood and Bulwark |

Pairs that aren't named fuse too, with a generic name made from the two
cards. Named pairs get their own art.

## Card list (first draft)

Numbers are per tier: Common / Uncommon / Rare / Epic.

### Basic cards (Common to Epic)

| Card | Per tier | At Epic it becomes | Which also does |
|---|---|---|---|
| **Swift Feet** | +3 / 6 / 10 / 15% run speed | **Windrunner** | a short burst of speed after each kill |
| **Quick Dash** | dash 5 / 10 / 15 / 20% faster | **Flash Step** | the dash leaves an afterimage that draws attacks |
| **Long Dash** | dash 8 / 15 / 22 / 30% further | **Blink** | dash through enemies; the first one you pass takes a hit |
| **Quick Breath** | dash recharges 8 / 15 / 22 / 30% faster | **Third Charge** | a third dash charge |
| **Sharp Edge** | +5 / 10 / 15 / 25% damage | **Cleave** | strikes hit everything in the arc, and the arc grows |
| **Keen Eye** | +3 / 6 / 10 / 15% critical chance | **Executioner** | crits always land on enemies under a third of their health |
| **Thick Hide** | +10 / 20 / 30 / 40% max health | **Heartwood** | heal a little when you clear a room |
| **Iron Skin** | 4 / 8 / 12 / 16% chance to shrug off a hit | **Bulwark** | the first hit in each room is always blocked |
| **Sure Throw** | +1 / 1 / 2 / 2 knife damage | **Twin Knives** | the knife throws a second blade |
| **Ember Sense** | +5 / 10 / 15 / 25% Embers | **Ember Magnet** | Embers fly to you from across the room |

### Power-up cards (Rare to Epic)

| Card | What it does | Rare / Epic |
|---|---|---|
| **Cinder Seed** | start each run with Searing Strike | boon starts at level 1 / 3 |
| **Spark Seed** | start each run with Static Strike | level 1 / 3 |
| **Ember Wake** | start each run with Ember Wake | level 1 / 3 |
| **Phantom Knives** | start each run with orbiting blades | 1 / 2 blades |
| **Ricochet** | the knife bounces to more enemies before returning | 1 / 2 bounces |
| **Kindling Heart** | Burn ticks faster on every enemy you touch | faster / fastest |
| **Lucky Door** | door upgrades roll rarer | small / big boost |

### Ultra-rare cards

| Card | What it does |
|---|---|
| **Flare** | an L special: a burst of fire around you, paid for with magic points. Exists from Rare (a small burst) to Ultra-rare (a big one that also knocks enemies back) |
| **Phoenix** | Ultra-rare only: once a run, burning out brings you back with half health |
| **Firestorm Seed** | Ultra-rare only: start each run with Firestorm |

## The climb: harder until you burn out

The game doesn't adapt to you. **Every room is harder than the last,** and
the climb keeps going until you burn out. How far you get is your progress,
and your cards are how you push further:

- **Difficulty rises with depth:** enemy health and damage, more enemies a
  wave, elites earlier and more often, tougher enemy kinds, bosses at the end
  of each area. It never levels off.
- **Sooner or later you burn out.** That's the expected end of a run, not a
  failure: you go home with every card you found.
- **Cards move the wall.** A stronger hand gets you further before you burn
  out, and deeper rooms drop rarer tiers, so pushing further pays for the
  next push. Getting stuck at the same depth is the signal to combine and
  upgrade before going again.
- **Your best depth is shown at camp**, so you can see the collection paying
  off run after run.
- **Heat stays** as an extra challenge you choose on top of the climb.

### Endless, with goals along the way

**The climb has no end.** There is no final boss or credits; the goals come
from what you find on the way:

- **Areas in a loop.** The climb goes forest, sandstone, sanctum, each a
  handful of rooms ending in a boss, then round again, harder each lap. Later
  laps reuse the art with new palettes (night, ash, storm), which costs almost
  nothing on the GBA, and new enemy mixes and stronger boss forms.
- **Rescues.** Characters are trapped along the climb, deeper and deeper.
  Reach one and free them, and they come home to camp for good. Each rescue
  unlocks something: a camp service (the one who combines cards, a card
  dealer), new kinds of card in the drop pool, or a new playable hero.
- **Achievements.** Feats like "reach lap 2", "clear a room without a hit",
  "fuse your first Ultra-rare", "beat the Warden with only Common cards".
  Each one unlocks something too: a card slot, a card kind, a hero's
  alternate look.
- **Best depth** is the long-term score, shown at camp.

## On the GBA

- **Save data is small:** for each kind, a count at each of the 5 tiers.
  Room for 256 kinds is 1.25 KB of the cartridge's 32 KB save; fused
  Ultra-rares are stored as a pair of kinds, 2 bytes each.
- **Card art:** a 32×32 card face: a frame tinted by tier through the
  palette and a 16×16 icon in the middle. One icon per kind, plus one for its
  top-tier form; the five tiers reuse the same frame.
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
3. **Combining:** the camp screen to turn 3 copies into the next tier.
4. **Top-tier twists, fusing,** and the climbing difficulty curve.

## Open questions

- Gold now comes home (minus a toll, see DESIGN.md "Gold"). What does it buy
  at camp that Embers don't?
