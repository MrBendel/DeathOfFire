# Death of Fire: The Arsenal

Every power-up planned for the game, and what it does. This is the breadth
pass: numbers are placeholders to be tuned after playtesting. **(built)** marks
what is already in the game. See [DESIGN.md](DESIGN.md) for how the systems fit
together.

## Moves and slots

Each move holds one upgrade at a time. Taking a new one replaces the old one.

| Button | Move | Notes |
|---|---|---|
| A | **Strike** | sword slash (built) |
| B | **Dash** | two charges (built) |
| R | **Throw** | the returning knife on its chain (built by Codex) |
| L | **Kindle** | place something on the ground: a fire, a rod, a pit, a cloud (planned) |

Passives have no slot and stack freely. Each Flame also has one **Legendary**,
offered only once you hold three or more upgrades from that Flame.

## Effects on enemies

| Flame | Effect | What it does |
|---|---|---|
| Cinder | **Burn** | Stacks up to 6. Each tick deals 1 damage and uses up one stack. First tick comes quickly. (built) |
| Spark | **Charge** | Stacks to 3, then the enemy **overloads**: lightning strikes it and jumps to neighbours, charging them. A charged enemy also overloads when it dies. (built) |
| Ash | **Ashen** | Slowed and takes +1 damage from hits. At 3 stacks the enemy is **Crumbling**: the next hit deals double damage and knocks it back hard. |
| Smoke | **Blind** | The enemy loses track of you: it wanders or attacks your decoys, and your hits on it are **critical** (double damage). |

---

## Cinder: fire that keeps burning

The damage-over-time Flame. Strong against tough enemies and crowds you can
leave to burn.

| Upgrade | Slot | What it does |
|---|---|---|
| Searing Strike | Strike | Slash hits add 2 Burn. (built) |
| Ember Wake | Dash | Dashing leaves burning ground that adds Burn. (built) |
| Burning Knife | Throw | The knife sets everything it passes through alight, outbound and returning. |
| Bonfire | Kindle | Plant a fire that burns nearby enemies. Hitting enemies next to it makes it grow. |
| Kindling | Passive | Burn ticks faster. (built) |
| Deep Coals | Passive | Heavy Burn (3+ stacks) deals 1 more damage a tick. (built) |
| Flashpoint | Passive | A burning enemy that dies spreads its Burn to enemies nearby. (built) |
| Wildfire | Passive | Every third Burn tick jumps one stack to the nearest enemy. |
| Afterburn | Passive | Dashing through a burning enemy refunds part of a dash charge. |
| Ember Harvest | Passive | Burning enemies drop an extra Ember, and every 15 burning kills heals 1. |
| **Inferno** | Legendary | An enemy reaching 6 Burn erupts: a big explosion that hits everything near it, then drops back to 3 stacks. |

## Spark: lightning that jumps

The crowd Flame. Weak against a single target, explosive in packs.

| Upgrade | Slot | What it does |
|---|---|---|
| Static Strike | Strike | Slash hits add Charge. (built) |
| Thunder Dash | Dash | Dashing through enemies charges them. (built) |
| Live Wire | Throw | The chain between you and the knife zaps and charges every enemy it touches. |
| Lightning Rod | Kindle | Plant a rod. Any overload in range also strikes the rod, which zaps everything near it. |
| Stormcall | Passive | Hits and dashes call lightning on the nearest enemies. (built by Codex) |
| Conductor | Passive | Overloads jump to one more enemy. (built) |
| Overvolt | Passive | Overload lightning deals 1 more damage. (built) |
| Static Field | Passive | Enemies that touch you gain 2 Charge. |
| Arc Flash | Passive | Overloads stun the enemies they hit for a moment. |
| Quick Current | Passive | Each overload speeds up your dash recharge. |
| **Thunderhead** | Legendary | Every fifth overload calls down a storm: three extra bolts on random enemies. |

## Ash: weight and control

The heavy Flame. Slows enemies down, knocks them around and sets up big hits.

| Upgrade | Slot | What it does |
|---|---|---|
| Ashen Blade | Strike | Slash hits add Ashen. |
| Ash Cloud | Dash | Dashing leaves a cloud that makes enemies inside Ashen. |
| Anchor Chain | Throw | The returning knife drags the first enemy it hit back towards you. |
| Ash Pit | Kindle | Plant a pit that slowly pulls enemies inward and makes them Ashen. |
| Brittle | Passive | Hits on Crumbling enemies deal triple damage instead of double. |
| Settling Dust | Passive | Ashen lasts twice as long. |
| Ash to Ash | Passive | An Ashen enemy that dies makes enemies next to it Ashen. |
| Heavy Hand | Passive | Enemies knocked into walls or props take 2 damage. |
| Grey Ward | Passive | The first hit you take each room is blocked. |
| Gravedigger | Passive | Ashen enemies drop an extra Ember. |
| **Pompeii** | Legendary | Killing a Crumbling enemy turns enemies around it to stone for 2 seconds. |

## Smoke: now you see me

The evasive Flame, built on the dash afterimages. Decoys, invisibility and
critical hits.

| Upgrade | Slot | What it does |
|---|---|---|
| Smoke Strike | Strike | Slash hits Blind the enemy briefly. |
| Phantom Step | Dash | Dashing leaves a smoke decoy that enemies chase and attack for 2 seconds. |
| Shadow Swap | Throw | Press R again while the knife is out to swap places with it. |
| Haze | Kindle | Plant a smoke cloud. While you stand in it, enemies cannot see you. |
| Backstab | Passive | Hits on Blind enemies, or from behind, are critical. |
| Vanish | Passive | Enemies lose track of you for a second after each dash. |
| Lingering Smoke | Passive | Decoys and smoke last longer. |
| Choke | Passive | Blind enemies take 1 damage a second. |
| Feint | Passive | Dashing through an enemy's attack refunds the dash charge. |
| Ambush | Passive | Your first hit on each enemy is critical. |
| **Smoke and Mirrors** | Legendary | Decoys copy your Strike whenever you attack. |

## Paired upgrades

Offered in a Flame's door once you hold upgrades from both of its Flames. Every
pair of Flames gets two.

| Upgrade | Flames | What it does |
|---|---|---|
| Firestorm | Cinder + Spark | Burn ticks add Charge, and lightning adds Burn: a burning crowd sets off a chain reaction. (built) |
| Plasma | Cinder + Spark | Overload lightning leaves burning ground where it strikes. |
| Cinder Ash | Cinder + Ash | Ashen enemies take double Burn damage. |
| Slag | Cinder + Ash | A Crumbling enemy that is burning explodes when hit. |
| Smouldering Trail | Cinder + Smoke | Decoys leave burning ground behind them. |
| Choking Fumes | Cinder + Smoke | Burning enemies Blind the enemies next to them. |
| Ash Conduit | Spark + Ash | Lightning jumps twice as far between Ashen enemies. |
| Magnetize | Spark + Ash | Overloads pull nearby Ashen enemies into a clump. |
| Will-o'-Wisp | Spark + Smoke | Decoys overload when struck, zapping their attackers. |
| Static Haze | Spark + Smoke | Smoke clouds and decoys charge enemies inside them. |
| Choking Cloud | Ash + Smoke | Decoys and smoke make enemies Ashen. |
| Dust Devil | Ash + Smoke | Chained dashes spin up a whirlwind that pulls enemies in. |

## Hearth: neutral upgrades

Stats and safety picks. Offered from Hearth doors and used to fill out choices.

| Upgrade | What it does |
|---|---|
| Kindled Blade | +1 slash damage. (built) |
| Quickstep | Move faster. (built) |
| Hearthstone | +1 max health, heal 1. (built) |
| Tailwind | Dash recovers faster. (built) |
| Wide Arc | Bigger slash. (built) |
| Second Wind | Heal to full. (built) |
| Phantom Knives | Orbiting blades seek enemies. (built by Codex) |
| Third Wind | +1 dash charge (triple dash). |
| Swift Hand | Faster slash and knife throw. |
| Ember Magnet | Embers fly to you from further away. |
| Lucky Coal | Rare and Epic upgrades show up more often. |
| Last Stand | Survive one killing blow with 1 health, once a run. |

## Hollow doors: risk for reward

A rarer door. You accept a curse for the next few rooms, then get a big reward.

| Pact | Curse | Reward |
|---|---|---|
| Glass Ember | Max health 1 for 2 rooms | An Epic upgrade |
| Swarm Pact | 50% more enemies for 3 rooms | +1 level to every upgrade you hold |
| Dimmed | No dash recharge between rooms for 2 rooms | A Legendary, if you qualify, or 2 upgrades |
| Starved | Heal doors don't appear for 4 rooms | 40 Embers |
| Marked | An elite enemy hunts you for 2 rooms | Choose any upgrade from any Flame |
| Ember Tithe | Lose half your Embers now | Stoke three times |

## Keepsakes

Choose one at the Hearth before a run. Unlocked with Embers.

| Keepsake | What it does |
|---|---|
| Cinder Locket | The first door is a Cinder door, and Cinder upgrades are more likely to be Rare. |
| Spark Locket | The same for Spark. |
| Ash Locket | The same for Ash. |
| Smoke Locket | The same for Smoke. |
| Ward Stone | Block the first hit in each room, for the first 3 rooms. |
| Coin Purse | +25% Embers this run. |

## Build archetypes

Examples of the runs this arsenal should make possible:

- **Pyromancer** (Cinder + Spark): Searing Strike, Kindling, Flashpoint and
  Firestorm. Tag everything and watch the room burn down in a chain reaction.
- **Storm Dancer** (Spark + Smoke): Thunder Dash, Phantom Step and Will-o'-Wisp.
  Dash through the pack and let the decoys and lightning do the work.
- **Juggernaut** (Ash + Cinder): Ashen Blade, Anchor Chain, Heavy Hand and Slag.
  Drag enemies in, crumble them and smash them into walls.
- **Ghost** (Smoke): Shadow Swap, Vanish, Backstab and Smoke and Mirrors.
  Never get hit; every hit lands as a critical.

## What it needs to build

- **Kindle (L)** is new, and 4 slot upgrades depend on it. L is the boon test
  key today; that moves to a debug combo.
- **Throw (R)** exists; its 4 upgrades hook the knife's outbound, return and
  chain.
- **New effects:** an Ashen grey tint, a Blind marker, decoy sprites (reuse the
  dash afterimages), a pit, a rod, a cloud and a bonfire. Codex's art pipeline
  can supply these.
- **Counts:** 44 Flame upgrades (10 built), 12 paired upgrades (1 built),
  12 Hearth upgrades (7 built), 6 Hollow pacts and 6 Keepsakes.
