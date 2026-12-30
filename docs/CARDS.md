# Death of Fire: Cards

**Cards are the game's hook.** On a run you don't collect equipment, you
collect cards. Each card, such as Attack, comes in rarity tiers from Common
up to Epic (a few reach Ultra-rare), and a rarer copy is a stronger version.
You equip cards, and back at camp you combine copies of the same card and
tier to make the next tier up. The loop is **collect, upgrade, play**.

Cards replace gear entirely ([GEAR.md](GEAR.md) is kept only as a record of
what was built). Numbers below are placeholders until playtesting.

## Built so far (steps 1 and 2)

- **The ten basic cards** (Swift Feet to Ember Sense), Common to Epic, with
  the per-tier numbers below. Epic twists (Blink, Cleave) aren't in yet.
  Code: `include/dof_cards.h`, `src/dof_cards.cpp`.
- **Drops replace gear:** about one chest in four, 1 in 5 elites, 0.8% of
  kills, and 2 cards from each boss (the first at least Rare). Odds by
  depth, luck protection and smart drops as described below.
- **Picking one up:** the card flips over above the hero with its name,
  effect and progress ("1/3 to Uncommon"); Rare and better add a short
  pause, a shake and a bigger sound.
- **Saved at once** to SRAM (after the old save, so nobody lost Embers or
  Heat). Cards are kept when you die.
- **Choosing the hand (step 2):** leaving camp (the gate, or START) opens
  the hand screen: your slots on top, then every card you own in a row,
  rarest first, six to a page (L/R), and what the chosen one does. A puts a
  card in, takes it out, or replaces the rarity of that kind already there.
  With a full hand, A on a new kind asks which slot it takes: the cursor
  goes up to the slots, the text describes the card you'd lose, A swaps and
  B backs out. START sets out, SELECT opens the card workshop, B
  goes back to camp; either way the choice is saved and
  the next run starts with it. Until you've chosen, the hand is your best
  three. With no cards yet, the screen is skipped.
  Code: `src/dof_hand_scene.cpp`. The cursor, help bar and colours are
  shared with the workshop: `include/dof_menu.h`. Test: `npm run test:hand`.
- **On a run** the hand is fixed. START opens the pause menu
  (`src/dof_pause_menu.cpp`): Hand, Boons, Found (the newest first) and
  Debug, each shown in the panel beside the list. A or Right steps in, B
  steps out, START closes it. Debug holds the playtest shortcuts (clear the
  room, next arena, choose a boon, drop a card, show walls); the button
  chords still work too, because the tests use them.
- **At camp** SELECT opens the camp menu (`src/dof_menus.cpp`): Set out,
  Cards, Hearth, Bestiary, Training, beside the camp's record. START still
  sets out and L still opens the workshop. Test: `npm run test:menus`.
- **Run end:** "Cards found" and the best three.
- **Placeholder art:** a ground card and a card face in the five tier
  colours, and an icon per card (`npm run art:cards`). The brief for the
  real art is `docs/art/CARD_ART.md`.
- **Playtest chord:** R+START drops a card at your feet.
- **Test:** `npm run test:cards` (drops, pickup, tiers, luck protection,
  saving, the hand screen: taking out, putting in, a full hand, the run
  using the chosen hand, and the choice surviving a restart).
- **The card workshop (step 3):** Enhance with spare copies of the same
  card, levels, rarity attributes, gems and Awaken, Scrap for Embers and the
  Bladesong fusion. See [CARD_PROGRESSION.md](CARD_PROGRESSION.md); it
  replaces the copy-promotion rules and per-tier numbers further down.
- **Not yet:** Ascend, more fusions, power-up cards, the collection book,
  more slots.

## Latest progression direction: cards feed cards

The new direction replaces rarity-specific XP wallets with spare cards as
training material. Level raises the main percentage; rarity adds innate
attributes. A trained Common can outperform a fresh Rare on its primary stat.
Level milestones make abilities available, such as defense unlocking dodge.
One shared gem type, earned from elites and bosses, awakens those attributes
at levels 5 and 9. Rarer cards cost more gems; normal feeding and stat growth
continue without gems. Costs and rewards are provisional in the browser demo.

The interactive 240 x 160 `/card-menu` browser prototype now tests this flow,
with separate training for each kind/rarity and illustrative level-5/9 traits.
It also explores one provisional fusion: trained Sharp Edge + Keen Eye creates
Bladesong, which cannot drop during play. Fusion rules are still open.
See [the prototype notes](art/CARD_MENU_PROTOTYPE.md) for behavior and controls.

These changes are implemented in the browser experiment only. The ROM and
save format still use the earlier rules described below; the rarity numbers,
copy-promotion costs and Ember fees below record that earlier design.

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

The chance of each tier depends on how deep you are (Teamfight Tactics
style), so going deeper is how you find better cards:

| Rooms | Common | Uncommon | Rare | Epic | Ultra-rare |
|---|---|---|---|---|---|
| 1-4 | 80% | 18% | 2% | - | - |
| 5-8 | 70% | 24% | 5% | 1% | - |
| 9-12 | 62% | 28% | 8% | 1.8% | 0.2% |
| 13-16 | 56% | 30% | 11% | 2.7% | 0.3% |
| 17+ | 50% | 32% | 13% | 4.5% | 0.5% |

Frames: Common grey, Uncommon green, Rare blue, Epic purple, Ultra-rare gold.

- **Luck protection (Slay the Spire style).** A hidden bonus to Rare and
  better starts at -3 points and grows 1 point with every Common or Uncommon
  drop, up to +25; it resets when a Rare or better lands. Long dry streaks
  can't happen, and the player never sees it.
- **Smart drops (Hearthstone style).** Which *kind* drops is weighted: kinds
  in your hand are 2.5 times as likely, and kinds you've already taken to
  their top tier almost never drop. Drops go where they help, even as the
  card list grows.
- **Each kind has a tier range.** Basic stat cards run Common to Epic.
  Power-up cards start higher (Rare to Epic).
- **Ultra-rare cards combine stats.** An Ultra-rare carries two cards in one:
  both stats and both Epic twists, in a single slot. They're made by fusing
  two different Epics, or (rarely) found that way. A few Ultra-rares are
  unique cards that exist only at that tier (Phoenix).
- **The top tier adds a twist,** not just a bigger number: Long Dash at Epic
  is **Blink** (dash through enemies). Reaching the top of a card is the
  "change in power" and has its own name and art.
- Higher Heat shifts the odds further toward rarer tiers. Tier never changes
  slot cost.

## Where cards come from

| Source | Cards |
|---|---|
| Ordinary enemies | 0.8% chance each (about 1 card every 6 rooms) |
| Elites (one a room from room 2) | 20% chance of a card |
| Cache door (about every 5th room) | 1 card |
| Boss | 2 cards, the first at least Rare |

A first run finds about 2 cards; a strong player deep in the climb finds 10
to 12. A card drops as a spinning card on the ground; picking it up flips it
over with a flash in its tier's colour.

## Your hand: equipping cards

- **Slots:** 3 at the start, up to 6 bought at camp with Embers.
- **One of each kind.** You can't equip Sharp Edge twice, even at two tiers;
  you equip your best copy.
- **The hand is set before the run and fixed until it ends.** Cards found
  on a run join the collection and can be equipped on the next one.

## Combining: raising a card's tier

At camp, copies of the same card at the same tier combine into 1 copy at the
next tier, plus some Embers. The copies needed climb each tier (Clash Royale
style):

| Combine | Gives | Embers |
|---|---|---|
| 3 Common | 1 Uncommon | 15 |
| 4 Uncommon | 1 Rare | 60 |
| 5 Rare | 1 Epic | 200 |

So an Epic Sharp Edge is one lucky drop, or 60 Commons ground up over many
runs. Duplicates are never wasted, and a rare drop is a shortcut.

**Fusing two Epics makes an Ultra-rare.** Any two *different* Epic cards fuse
into one Ultra-rare that has both cards' stats and twists, for 500 Embers.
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
| **Sure Throw** | projectile damage (built, see CARD_PROGRESSION.md) | **Twin Knives** | extra projectiles, now at levels 5 and 9 |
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

## Proven models we borrow

| Idea | From | Here |
|---|---|---|
| Odds that shift with progress | Teamfight Tactics shop odds by level | tier odds by room depth |
| 3 copies make the next star | Teamfight Tactics | 3 / 4 / 5 copies make the next tier |
| Duplicates plus currency to level, steeper each level | Clash Royale | copies plus Embers to combine |
| Hidden luck bonus that grows until a rare lands | Slay the Spire's rare-card offset | luck protection on Rare and better |
| No unwanted duplicates | Hearthstone duplicate protection | smart drops toward your hand, away from maxed kinds |
| Small starting pool, unlocks grow it | Vampire Survivors, Marvel Snap | 10 kinds at first; rescues and achievements add more |

## What makes collecting and deck building fun

The numbers only matter if the moments feel good. Rules for every card
screen and drop:

1. **Every pickup is a moment.** The card flips over with a flash and a
   sound in its tier's colour; rarer tiers get a bigger flash and a short
   pause, like opening a pack. A Rare or better is announced on the banner.
2. **You're always close to something.** Every card in the collection shows
   its progress to the next tier ("2 / 3 to Uncommon"). The run-end screen
   lists what moved: "Sharp Edge: 3 / 3, ready to combine!". Near-misses are
   what bring you back.
3. **The collection book has a place for every card.** Cards you haven't
   found show as dark silhouettes with their tier range. Rescues and
   achievements add new pages, so the book visibly grows.
4. **Combining is a ceremony.** Three cards slide together, flash, and the
   new one flips over. Fusing two Epics into a named Ultra-rare gets its own
   bigger moment and a name you'll remember.
5. **The hand is a build, not a stat sheet.** If the best hand is always
   "the highest numbers", there's no deck building. So cards need:
   - **synergies** with each other and with boons: Long Dash plus Ember Wake
     leaves a longer trail; Keen Eye plus Ricochet crits on every bounce;
   - **trade-offs**: cards with a downside that unlock a style, like
     *Glass Edge* (+40% damage, -25% max health) or *Featherweight* (dash
     far more often, take more damage);
   - **sets**: three cards of one Flame in your hand (say three Cinder cards)
     give a set bonus, so a themed hand can beat a hand of bigger numbers.
6. **Trying a new card is easy.** Saved hands (presets) let you swap between
   builds in a press, and a newly found card is marked "new" until you take
   it on a run.

## Pacing targets and the simulator

`python scripts/card_sim.py` plays out hundreds of players' careers with
these numbers (drops, odds, luck protection, smart drops, combining, fusing,
slots, a growing pool) and prints when each tier first arrives and how the
hand and depth grow. Change `TUNING` in the script to try other numbers.

| Target | Aim | Simulated (median, 200 players) |
|---|---|---|
| First Uncommon | run 1 to 2 | run 2 |
| First Rare | run 2 to 4 | run 3 |
| First Epic | run 8 to 15 | run 10 |
| First Ultra-rare | run 15 to 40 | run 20 |
| Cards found a run | 2 at first, about 10 deep | 2 on run 1, 10 by run 40 |
| Hand power keeps growing | past run 60 | grows to run 80, then levels off |

The first card set (20 kinds) is fully maxed by about run 100 to 200 in the
simulation. That's expected: the open-ended card list (new kinds through
rescues and achievements) is what keeps the collection going after that.

The player model is deliberately simple: the hand is always the strongest
cards owned, so it doesn't capture synergies, trade-offs or sets. Those are
for playtesting.

## On the GBA

- **Save data is small:** for each kind, a count at each of the 5 tiers.
  Room for 256 kinds is 1.25 KB of the cartridge's 32 KB save; fused
  Ultra-rares are stored as a pair of kinds, 2 bytes each.
- **Card art:** a 32Ãƒâ€”32 card face: a frame tinted by tier through the
  palette and a 16Ãƒâ€”16 icon in the middle. One icon per kind, plus one for its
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
