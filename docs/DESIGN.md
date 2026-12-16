# Death of Fire: Gameplay Design

This is a living document. It describes what the game is trying to be and what
is built so far. Sections marked **(built)** are in the game. Everything else
is a plan that can change after playtesting.

The full list of planned power-ups is in [ARSENAL.md](ARSENAL.md).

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
health), Tailwind (dash recharges faster), Wide Arc (bigger slash), Second Wind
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
  - **Embers** (meta currency for the Hearth, and experience during the run).
- Upgrade choices of 3 always include at least one upgrade from the door's
  Flame. Paired upgrades appear in a Flame door's choices once you qualify.

## Experience and pacing: planned

Upgrades come from two places, and each has its own job:

- **Doors give breadth.** Clearing a room opens two doors. The reward you pick
  is how a **new** Flame enters your build. That's 7 rewards a run.
- **Experience gives depth.** Enemies drop **Embers**. Picking them up fills
  the **Flame meter**, and each time it fills you level up and choose 1 of 3:
  - **Stoke** an upgrade you already hold, or
  - a new upgrade from a Flame you **already** have, or
  - a Hearth upgrade.

  Level-ups never add a new Flame. That keeps doors the way you steer.

Embers do double duty: every Ember counts as experience during the run and is
still banked for the Hearth afterwards. No new pickup, no new art.

### How much experience

Hounds and globs drop 1 Ember, wisps drop 2, and the Warden drops none. At
Heat 0, one run has about 140 enemies, so roughly 170 Embers.

| Room | Enemies | Embers | Total |
|---|---|---|---|
| 1 | 6 | ~7 | 7 |
| 2 | 8 | ~9 | 16 |
| 3 | 18 | ~22 | 38 |
| 4 | 21 | ~25 | 63 |
| 5 | 26 | ~32 | 95 |
| 6 | 29 | ~35 | 130 |
| 7 | 30 | ~36 | 166 |
| 8 | the Warden | none | |

Level *n* needs **6 + 6n** Embers (12, 18, 24, 30, 36, 42), so the meter
fills at 12, 30, 54, 84, 120 and 162 Embers:

| Level | Embers needed | Total | Usually reached in |
|---|---|---|---|
| 1 | 12 | 12 | room 2 |
| 2 | 18 | 30 | room 3 |
| 3 | 24 | 54 | room 4 |
| 4 | 30 | 84 | room 5 |
| 5 | 36 | 120 | room 6 |
| 6 | 42 | 162 | room 7 |

### Upgrades in one run

| Source | Count |
|---|---|
| Doors (rooms 1 to 7) | 7, about 5 of them upgrades and the rest Heal or Embers |
| Level-ups | about 6 |
| **Total** | **about 11 to 13 picks** |

That's enough for a build of 7 to 9 upgrades plus a few Stokes, and enough for
a paired upgrade and sometimes a Legendary. Higher Heat means more enemies and
more experience. That's fine, because it also means harder rooms.

### When you choose

A level-up flashes the hero and heals 1 straight away. The choice of 3 opens
**when the current wave is cleared**, so a fight is never paused mid-swing.
Several level-ups in one wave queue up.

### The HUD

A thin meter under the hearts shows experience towards the next level. The
level number sits beside it.

## Heat (New Game Plus): planned

Heat today adds enemy health. The plan is to make each Heat level a **vow you
choose**, like Hades' Pact of Punishment:

- **Swarm**: more enemies a wave.
- **Elite**: one tougher enemy each room.
- **Scarcity**: Heal doors are rarer.
- **Wrath**: the Warden gets a second phase.
- **Embers' Spite**: enemies leave fire behind when they die.

Higher Heat pays out more Embers. Choosing the vows keeps New Game Plus
interesting instead of just harder.

## The Hearth (meta progression): planned

Today the Hearth buys flat upgrades (health, damage, dash). The plan:

- **Unlock upgrades into the pool.** New runs get more variety, not just more
  power. Some upgrades (Flashpoint, Firestorm) start locked.
- **Keepsakes**: pick one before a run to make one Flame more likely.
- Keep a small number of flat upgrades for players who are stuck.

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
