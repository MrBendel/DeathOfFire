# Death of Fire: Gameplay Design

This is a living document. It describes what the game is trying to be and what
is built so far. Sections marked **(built)** are in the game. Everything else
is a plan that can change after playtesting.

The full list of planned power-ups is in [ARSENAL.md](ARSENAL.md), and
Diablo-style equipment is in [GEAR.md](GEAR.md).

## The core idea

Each run should feel different because the upgrades you collect **change what
your moves do**, and upgrades from different sources **combine** into effects
that neither does alone. Flat stat bonuses (more damage, more health) are
filler. The interesting upgrades change how you play.

Five rules follow from that:

1. **An upgrade changes a move.** Prefer "your strike sets enemies alight" to
   "+1 damage".
2. **Slots force choices.** Each move holds one main upgrade. Taking a new one
   replaces the old one, so every pick is a trade.
3. **Shared effects make upgrades combine.** Each source of upgrades puts its
   own effect on enemies, and upgrades from *other* sources react to it.
4. **Paired upgrades are the payoff.** Some upgrades are only offered once you
   hold upgrades from two sources. They are the "wait, these do *that*
   together?" moments.
5. **You steer the build.** Exit doors show their reward before you choose, so
   picking a door is picking what your build goes for next.

## Moves and slots

| Button | Move | Slot | Status |
|---|---|---|---|
| A | **Strike**: the sword slash | one Strike upgrade | (built) |
| B | **Dash**: two charges | one Dash upgrade | (built) |
| R | **Throw**: the returning knife on its chain | one Throw upgrade | move built, upgrades planned |
| L | **Kindle**: place a fire trap | one Kindle upgrade | planned |

Passive upgrades have no slot and can stack: "burning enemies take more
damage", "chains jump further".

## The four Flames

Every upgrade belongs to one of four Flames, or to the Hearth (neutral). Each
Flame has an effect it puts on enemies.

| Flame | Effect on enemies | Feel | Status |
|---|---|---|---|
| **Cinder** | **Burn**: stacks; each tick deals 1 damage and uses up a stack | slow, sure damage | (built) |
| **Spark** | **Charge**: stacks; at 3, or when a Charged enemy dies, it *overloads* and lightning jumps to nearby enemies | crowd chain reactions | (built) |
| **Ash** | **Ashen**: slowed, takes extra damage, spreads to neighbours on death | control | planned |
| **Smoke** | **Veil**: smoke copies of the hero that distract enemies; uses the dash afterimages | evasive, dash builds | planned |

### Cinder upgrades (built)

| Upgrade | Slot | What it does |
|---|---|---|
| Searing Strike | Strike | Strike hits add Burn (2 stacks, +1 a level) |
| Ember Wake | Dash | Dashing leaves burning flames on the ground that add Burn |
| Kindling | Passive | Burn ticks faster |
| Flashpoint | Passive | A burning enemy that dies bursts and spreads its Burn to enemies nearby |
| Deep Coals | Passive | Burn deals 1 more damage a tick from 3 stacks |

### Spark upgrades (built)

| Upgrade | Slot | What it does |
|---|---|---|
| Static Strike | Strike | Strike hits add Charge (1 stack, 2 from level 3) |
| Thunder Dash | Dash | Dashing through enemies adds Charge |
| Stormcall | Passive | Hits and dashes call lightning on the nearest enemies |
| Conductor | Passive | Overloads jump to one more enemy |
| Overvolt | Passive | Overload lightning deals 1 more damage |

### Paired upgrades

| Upgrade | Needs | What it does | Status |
|---|---|---|---|
| **Firestorm** | Cinder + Spark | Each Burn tick adds Charge, and lightning adds Burn. A burning crowd sets off a chain reaction. | (built) |
| Smouldering Trail | Cinder + Smoke | Smoke copies leave burning ground | planned |
| Ash Conduit | Ash + Spark | Lightning jumps twice as far between Ashen enemies | planned |
| Choking Cloud | Ash + Smoke | Smoke copies make enemies Ashen | planned |
| Cinder Ash | Cinder + Ash | Ashen enemies take double Burn damage | planned |
| Will-o'-Wisp | Spark + Smoke | Smoke copies overload when struck | planned |

### Hearth upgrades (neutral, built)

Kindled Blade (+1 strike damage), Quickstep (move faster), Hearthstone (+1 max
health), Tailwind (dash recharges faster), Wide Arc (Small to Medium to Large;
one tier per reward, two ranks maximum), Second Wind
(heal to full), Phantom Knives (orbiting blades). These are the filler and
safety picks.

## Rarity and Stoke (built)

- Each offered upgrade rolls a rarity: **Common** (level 1), **Rare** (starts
  at level 2) or **Epic** (starts at level 3). Higher Heat makes Rare and Epic
  a little more likely.
- Upgrades have up to 4 levels.
- A **Stoke** door lets you level up one upgrade you already hold, chosen from
  up to three.

## A run

- **8 rooms**, the last one the Warden (built). The plan is 10 to 12 rooms
  over two areas once there is a second boss.
- After clearing a room, two doors open. Each shows its reward (built):
  - a **Cinder**, **Spark** or **Hearth** upgrade (choose 1 of 3);
  - **Stoke** (level up an upgrade, offered once you hold one);
  - **Heal** (offered when you are hurt);
  - **Embers** (experience, banked for the campsite);
  - a **Merchant** (spend gold).
  - a **Cache** (a chest of gear: see [GEAR.md](GEAR.md)).
- Upgrade choices of 3 always include at least one upgrade from the door's
  Flame. Paired upgrades appear in a Flame door's choices once you qualify.

## Rewards and progression: planned

Each source of reward has one job:

| Source | You get | It's for |
|---|---|---|
| **Clearing a room** | the reward on the door you pick | **upgrades for this run** (Hades style) |
| **Killing enemies** | **Gold** and **Embers** (experience) | Gold: spent **during** the run. Embers: banked for the **campsite** |
| **Gear** | items from enemies, elites, chests and the Warden | **stats for this run**, plus one heirloom kept ([GEAR.md](GEAR.md)) |
| **The campsite** | permanent upgrades, paid for with Embers | **getting stronger between runs** |

### Gold: spent during the run

- **Drops:** hounds and globs have a 1 in 4 chance of 1 gold; wisps drop 1;
  barrels and urns drop 1 to 3; clearing a room gives 5.
- **Spent at a Merchant,** a new door reward. The Merchant has 3 items:

  | Item | Price |
  |---|---|
  | A Flame upgrade | ~60 gold |
  | Stoke | ~40 gold |
  | Heal 2 | ~25 gold |
  | Reroll the stock | 10 gold |

- **Gold is lost when the run ends,** so there is always a reason to spend it.
- **About 80 to 100 gold a run,** enough for one or two good purchases.

### Embers: experience banked for the campsite

- **Drops:** hounds and globs drop 1, wisps 2, the Warden 20. A run at Heat 0
  is about 170 Embers if you reach the Warden.
- **You keep every Ember you picked up, even if you die.** Getting further
  earns more, so a failed run still moves you forward.
- **Higher Heat multiplies the Embers you earn:** +20% for each Heat level.

### The campsite: spend Embers on permanent upgrades

Each upgrade has ranks. Every rank costs more than the last (base cost ×
rank), so the first ranks come quickly and the last ones are a long-term goal.

| Upgrade | Each rank | Ranks | Base cost |
|---|---|---|---|
| **Strength** | +10% damage | 5 | 60 |
| **Vitality** | +1 max health | 3 | 100 |
| **Defense** | 8% chance to shrug off a hit | 4 | 80 |
| **Speed** | +4% move speed | 3 | 60 |
| **Dash** | dash recharges faster; rank 3 adds a third charge | 3 | 90 |
| **Greed** | +15% gold | 3 | 50 |
| **Insight** | +10% Embers | 3 | 70 |
| **Fortune** | Rare and Epic upgrades more likely | 3 | 80 |
| **Precision** | 5% critical hit chance (double damage) | 3 | 90 |

The campsite also unlocks things with Embers, which are worth more than raw
stats:

- **New upgrades into the pool:** Legendaries, paired upgrades, Ash and Smoke.
- **Keepsakes** (see [ARSENAL.md](ARSENAL.md)).
- **Hollow doors** (risk-for-reward pacts).

A run of about 170 Embers buys one or two early ranks, or one unlock. Buying
everything takes roughly 25 to 30 runs.

### Keeping it fair

- Stats are capped by their ranks, so permanent power has a ceiling.
- Heat raises enemy health and adds vows faster than stats grow. Stats make
  the early runs kinder; Heat is where the challenge lives.
- **Engine note:** percentage damage needs finer health numbers. Enemy health
  and damage move to tenths (a hound has 20 instead of 2; a slash deals 10),
  so +10% is visible.

### Upgrades in one run

7 doors, about 5 of them upgrades, plus 1 or 2 bought from a Merchant: **6 to
8 upgrades a run**, plus Stokes. That's few enough that every pick matters.
More picks can come from adding rooms later.

## Heat (New Game Plus): planned

Heat today adds enemy health. The plan is to make each Heat level a **vow you
choose**, like Hades' Pact of Punishment:

- **Swarm**: more enemies a wave.
- **Elite**: one tougher enemy each room.
- **Scarcity**: Heal doors are rarer.
- **Wrath**: the Warden gets a second phase.
- **Embers' Spite**: enemies leave fire behind when they die.

Higher Heat pays out more Embers (+20% each level). Choosing the vows keeps New Game Plus
interesting instead of just harder.

## The campsite (meta progression): planned

The walkable campsite replaces the Hearth menu. It is where Embers become
permanent upgrades, unlocks and Keepsakes: see "Rewards and progression" above.
Today it buys three flat upgrades (health, damage, dash). Those become the
first ranks of Vitality, Strength and Dash.

## Atmosphere: environment effects

Each room already has a weather layer: a see-through background that drifts
over the room (Forest mist and light patches, Sandstone sand haze, Sanctum
smoke). These are the GBA effects we can add on top of it, almost for free:

| Effect | How the GBA does it | Use it for |
|---|---|---|
| See-through layers | Hardware blending: one strength at a time, shared with the hero's shadow and dash afterimages | Haze, mist, smoke, light patches |
| Fade to white or black | Hardware brightness, limited to chosen layers | Hit flashes, Firestorm, dark rooms |
| Windows | Two rectangles plus a mask cut from sprite shapes, where effects turn on or off | A torch circle around the hero |
| Per-line changes | Changing a setting on each of the 160 screen lines as it draws | Heat shimmer, swaying light, fog that thickens with distance, round windows |
| Colour cycling | Changing a few palette colours over time | Glowing, flowing lava; flickering torches |
| Room tint | Butano palette fades, tints and desaturation | A red tint that grows with Heat |
| Mosaic | Hardware pixelation of a layer or sprites | Teleports, room changes, death, falls |
| Particles | Sprites (128 at most, shared with enemies and effects) | Leaves, fireflies, embers, ash |

Limits:

- A run room already uses three background layers (room, weather, canopy),
  so new effects reuse the weather layer or work through colours, sprites and
  per-line changes.
- Each room is one painted picture. Heat shimmer that bends only the lava
  needs the lava painted on its own layer; colour cycling needs the lava
  painted with a few colours used for nothing else. Both are jobs for the art
  pipeline.
- Blending has one strength for the whole screen, so the haze and the shadows
  share it.
- The frame is already nearly full. A per-line sway on the Forest's weather
  layer dropped a frame whenever a slash started (making the slash sprites is
  the heaviest frame), so the Forest sways the whole layer instead. Heat
  shimmer and distance fog need per-line changes, so free some CPU first: for
  example, keep the slash sprites alive between swings instead of making new
  ones each time.

Plan by biome:

- **Forest (built):** the light patches and leaf shadows sway as the weather
  layer rocks gently; gold leaves fall, sway and spin across the screen; pollen
  motes drift and pulse. Code: `include/dof_ambient.h`, `src/dof_ambient.cpp`;
  sprites from `scripts/make_ambient_sprites.py`.
- **Sandstone:** the sand haze, plus fog that thickens towards the top of the
  screen and dust devils as particles.
- **Sanctum:** glowing, flowing lava by colour cycling, heat shimmer over the
  lava, and embers rising as particles.
- **Deeper rooms and higher Heat:** a dark vignette with a torch circle around
  the hero, and a red tint that grows with Heat.
- **Everywhere:** mosaic on room changes and death.

## How it is built

- `include/dof_boons.h`, `src/dof_boons.cpp`: the upgrade table (name,
  description, Flame, slot, max level), the run's held upgrades and levels,
  choice rolls, rarity, Stoke and door reward rolls. Pure logic with no
  sprites, so it can be reasoned about and tested on its own.
- Each enemy carries a small `enemy_status` (Burn stacks and timer, Charge
  stacks). `dof_run.cpp` asks the boon state what should happen at each hook:
  strike hit, dash, Burn tick, overload and death.
- Adding an upgrade is mostly a new row in the table plus a few lines at the
  hook it uses.
- Budget: at most 16 enemies and 128 sprites on screen. Effects reuse the
  existing lightning, flame and particle sprites.

## Playtest questions for this slice

1. Does choosing a door by its reward feel like steering a build?
2. Is Firestorm's chain reaction exciting, or just noise?
3. Is Burn too slow or Charge too fiddly against 2-health enemies?
4. Do the Strike and Dash slots make picks feel like real trades?
