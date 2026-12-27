# Death of Fire: Gameplay Design

This is a living document. It describes what the game is trying to be and what
is built so far. Sections marked **(built)** are in the game. Everything else
is a plan that can change after playtesting.

The full list of planned power-ups is in [ARSENAL.md](ARSENAL.md). The
game's hook is **cards**: see "The hook: collect, upgrade, play" below and
[CARDS.md](CARDS.md). Cards replace the Diablo-style gear in
[GEAR.md](GEAR.md).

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

## The hook: collect, upgrade, play (planned)

**On a run you collect cards, not equipment.** Cards run from Common to
Ultra-rare. You equip them in slots, and at camp you combine the copies you
found: three copies of one tier make the next tier up (Common to Epic), and
two different Epics fuse into an Ultra-rare that has both.
Basic cards are stats (run speed, dash speed, dash distance, attack, crit);
rarer cards are power-ups (start with a boon, a new knife effect, the Flare).
The full design is in [CARDS.md](CARDS.md).

- **Cards replace gear entirely.**
- **You never lose cards,** even when you die.
- **Every card takes one slot,** whatever its rarity.
- **The climb gets harder until you burn out:** every room is harder than
  the last, with no adapting to you. How far you get is your progress, and a
  stronger hand of cards is how you push further next time.
- **Boons stay as the in-run layer:** door upgrades still change each run;
  cards are what you build across runs.

Why it works: every run, even a bad one, brings cards home to feed into ones
you own, and a named goal ("two more Long Dash cards for Blink") pulls you
into the next run more than a better stat roll does.

## Earlier hook idea: the fire is everything (parked)

*Parked in favour of cards. Its world-fire layer was tried and taken out
(see Layer 2). The Flare survives as an Ultra-rare card.*

Diablo is about going out for loot and coming home rich. Death Must Die is
about hunting gear. Hades is about combining gifts from the gods. **Death of
Fire is about spending yourself.** You are the last flame in a dying world:
your fire is your health, your money and your weapon. You burn it to fight,
the world burns with you, and the embers you carry home relight the world.

Three layers, each feeding the next:

| Layer | In one line | Role |
|---|---|---|
| **1. Your flame** | One resource is your health, your money and your power | The core decision, every room |
| **2. The world burns** | Fire you start spreads through the room | The signature mechanic, what you see |
| **3. Relight the world** | Embers carried home relight places for good | The reason to go home |

The loop: fight → kills feed your flame → burn flame for power → the fire
spreads through the room → more kills, more embers → carry them home →
relight a place → new fuel and powers on the next run.

The name already says it: embers are the currency, Heat is New Game Plus,
home is the Hearth, and death is "You burned out". The hook makes all of that
mean something.

### Layer 1: your flame

- **Health is your flame.** The hearts become flame pips: same numbers, new
  meaning. Losing them all is burning out.
- **Embers feed it.** Embers dropped by enemies refill a little flame as well
  as being money, so aggressive play keeps you alive.
- **Burn it for power.** Some moves and upgrades cost flame: a **Flare** (a
  big burst around you for 1 pip), upgrades that hit harder while you are low,
  Kindle traps that cost a pip to plant. Burning bright is how you clear a bad
  room fast.
- **Or bank it.** At the exit door you can turn spare flame into embers
  carried home. Every room asks one question: **burn bright now, or burn long
  and bank it?**
- **Guard rails:** a Flare can't spend your last pip; Heal doors stay; the
  costs are tuned so playing safe is fine but playing hot is faster and pays
  more.

### Layer 2: the world burns

**Tried and taken out (Dec 2026).** A first slice made forest grass burn:
the knife, Ember Wake, barrels and burning enemies lit it, fire spread cell to
cell, burnt out and gave enemies Burn. In play it read as an atmospheric
effect, not a mechanic: small flames popped up around the room with no clear
cause or payoff, so it was removed (commit 33c52a5, reverted). If world fire
comes back it has to read as something the player did and can use: lit only
by deliberate moves, a visibly burning and scorched patch, and a clear effect
on enemies standing in it.

- **Ground can burn.** Grass, brush, dry leaves, wooden bridges, barrels and
  trees catch fire; stone, sand and water don't. Fire spreads from cell to
  cell, burns out, and leaves scorched ground behind.
- **Fire is a weapon you aim with the room.** Pull enemies into a burning
  patch, light a line of grass with the knife, set off a barrel next to a pack.
  Burning ground adds Burn to enemies, so the Cinder upgrades feed it.
- **Each biome burns differently.** The forest burns fast and big, which makes
  it dangerous and powerful; sandstone barely burns, so you bring your own
  fire; the sanctum's lava is already burning.
- **Rooms change as they burn.** Burnt brush opens new paths; a burnt wooden
  bridge drops into the river. A room at the end of a fight looks like a
  fight happened.
- **Your own fire:** at first it doesn't hurt you. A Heat vow (Embers' Spite)
  can change that.
- **On the GBA:** a third channel in each room's collision mask marks what
  can burn. Fire spreads on a coarse grid (16 px cells), is drawn with pooled
  flame sprites (capped, about 24) and scorch marks, and uses palette tints
  for the burnt ground. It reuses the Ember Wake burning ground that is
  already built.

### Layer 3: relight the world

- **The world is going out.** Each biome has dead places: shrines, a
  village, a forge. At the Hearth a map shows what is lit and what is dark.
- **Embers you carry home relight them, for good.** Relighting a place
  changes every run after it: a shrine adds a new Flame's upgrades to the
  pool, the forge lets you improve gear, a returning traveller opens a
  Merchant door, a lit waystation is a shortcut.
- **You can see the world come back.** Dark places use cold, desaturated
  palettes, and relit ones turn warm (a cheap palette swap on the GBA). The
  rooms you fight in get brighter as you progress.
- **The campsite ranks stay** (Strength, Vitality and the rest), but relit
  places are the headline. They are the reason to go home, not just a shop.

### What it changes in what we have

| Today | With the hook |
|---|---|
| Hearts | Flame pips (same numbers) |
| Embers: money banked for the campsite | Also refill your flame; spare flame can be banked as embers at the door |
| Embers kept even when you die | Embers banked at doors are safe; embers still carried when you burn out are halved |
| Cinder upgrades, Ember Wake | Feed the burning ground; Kindle (L) becomes the fire-starter move |
| Heat: enemies get tougher | Heat is how hot the world burns: more fuel, faster spread, fire that bites back |
| Campsite buys stats | Relighting places is the main goal; stats stay as side ranks |

### Build order

1. ~~**Fire spread in one forest room** (layer 2)~~ (tried, taken out; see Layer 2): burnable cells in the mask,
   spreading flames, scorch, Burn on enemies. It's the most visible part and
   tests the sprite and CPU budget first.
2. **Flare and flame pips** (layer 1): a Flare that costs a pip; embers refill
   flame.
3. **Banking at the door** (layer 1): turn spare flame into safe embers.
4. **The Hearth map and three places to relight** (layer 3), one per biome.

### Open questions

- Should the hero be hurt by their own fire from the start, or only at Heat?
- How much should a Flare cost and do, so burning bright is tempting but not
  always right?
- Do burnt rooms stay burnt between waves only, or for the whole room?
- Does gold survive, or do embers become the only currency?

## Moves and slots

| Button | Move | Slot | Status |
|---|---|---|---|
| A | **Strike**: the sword slash | one Strike upgrade | (built) |
| B | **Dash**: two charges | one Dash upgrade | (built) |
| R | **Throw**: the returning knife on its chain | one Throw upgrade | move built, upgrades planned |
| L | **Special**: a move paid for with magic points (the first is the Flare) | from cards | planned |

### Health and magic: two bars (planned)

- **Health is a bar, your stamina.** It replaces the hearts. Inside the game
  it counts in tenths of today's hearts (3 hearts become 30), so a hit costs
  about what a heart does now, but enemies can hit for different amounts and
  gear-style bonuses (+15% health) work smoothly. The bar flashes where
  damage came off and turns red when you're nearly out.
- **Magic points (MP) run specials.** A second bar under the health bar.
  Specials on L spend MP; fighting (hits, kills, picking up Embers) fills it.
  Which specials you have comes from your cards.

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

- **120 rooms**: six acts of four levels (1-1 to 6-4) of five rooms, each level
  ending in a mini-boss, or the act's boss (built,
  see "The run" in `docs/LEVELS.md`). The plan is an **endless
  climb**: areas (forest, sandstone, sanctum) each ending in a boss, looping
  harder each lap until you burn out, with rescues and achievements as the
  goals instead of an ending (see [CARDS.md](CARDS.md), "The climb").
- After clearing a room, two doors open. Each shows its reward (built):
  - a **Cinder**, **Spark** or **Hearth** upgrade (choose 1 of 3);
  - **Stoke** (level up an upgrade, offered once you hold one);
  - **Heal** (offered when you are hurt);
  - **Embers** (experience, banked for the campsite);
  - a **Merchant** (spend gold).
  - a **Cache** (a chest of gear today; of cards with [CARDS.md](CARDS.md)).
- Upgrade choices of 3 always include at least one upgrade from the door's
  Flame. Paired upgrades appear in a Flame door's choices once you qualify.

## Rewards and progression: planned

Each source of reward has one job:

| Source | You get | It's for |
|---|---|---|
| **Clearing a room** | the reward on the door you pick | **upgrades for this run** (Hades style) |
| **Killing enemies** | **Gold** and **Embers** (experience) | Gold: spent **during** the run. Embers: banked for the **campsite** |
| **Cards** | from elites, chests, the Warden and rarely enemies | **kept forever**, equipped in slots, combined into rarer tiers at camp ([CARDS.md](CARDS.md)) |
| **The campsite** | permanent upgrades, paid for with Embers | **getting stronger between runs** |

### Gold: spent during the run, and some of it comes home

- **Drops:** hounds and globs have a 1 in 4 chance of 1 gold; wisps drop 1;
  barrels and urns drop 1 to 3; clearing a room gives 5.
- **Spent at a Merchant,** a new door reward. The Merchant has 3 items:

  | Item | Price |
  |---|---|
  | A Flame upgrade | ~60 gold |
  | Stoke | ~40 gold |
  | Heal 2 | ~25 gold |
  | Reroll the stock | 10 gold |

- **Getting home costs gold.** When the run ends, alive or dead, you pay a
  share of the gold you carry to get home (placeholder: 30%) and keep the
  rest. Spending gold during the run is never wasted, and saving it costs a
  toll.
- **About 80 to 100 gold a run,** enough for one or two good purchases.
- Open: what carried gold buys at camp that Embers don't, and whether dying
  costs a bigger toll than walking out.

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

The walkable campsite replaces the Hearth menu. With cards it is also where
you choose your hand, buy card slots and combine copies to level cards up
([CARDS.md](CARDS.md)); the stat ranks below become stat cards. It is where Embers become
permanent upgrades, unlocks and Keepsakes: see "Rewards and progression" above.
Today it buys three flat upgrades (health, damage, dash). Those become the
first ranks of Vitality, Strength and Dash.

## Keeping fights at full speed

The game takes one step per drawn frame, so a frame that costs too much is slow
motion. Two things keep crowded fights moving:

- **Effects give way** (`include/dof_pace.h`). While frames run close to the
  limit, the least important things go first, a level at a time, and come back
  once there is time to spare: half the drifting leaves, snow and embers; then
  all of them and the dust puffs; then sparks and the water's ripple. Foes, the
  hero, shots, landing marks and a foe's arrival flames are never given up. A
  new decorative effect should ask `pace` before it spends time.
- **At most 8 foes at once** in an ordinary wave (`crowd_limit`), plus one from
  a Brood Glob. The rest of the wave waits and comes in as those fall, so a room
  holds as many as before.
- **Slow sums are spread out.** The map foes use to find their way to the hero is
  redone over about five frames (`level::update`) while the old one serves; done
  at once it was the most common cause of a dropped frame.
- **Shots do as little as they can.** Anything that flies checks distances with
  `within`, sets its draw order with `fly_z` (each change sorts the sprites again)
  and shows frames with `set_frame`, which does nothing if the frame is up already.
  Shots add up: with 8 foes, 24 of them and every power-up at its best still slow
  the game a little, so be careful with patterns of more than about 24.

A foe on foot costs about 3.5% of a frame, big or small; the stone thrower a
little more, for its stones. Test: `node scripts/tests/test_pace_rom.mjs`.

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
