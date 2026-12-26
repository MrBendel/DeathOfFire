# Generated levels

Every room of a run, bosses' included, is laid out by the game itself. A
template gives the room its shape, a seed gives it proportions and dressing,
and a kit of 64x32 px diamond tiles draws it in the act's own look. Each act
also keeps one or two rooms built offline from the same tiles (Sunken Causeway,
Brook Trail, Mistwood Marsh and so on), which turn up behind doors now and then.

The older painted rooms are still in the ROM (SELECT on a run steps through
them, then through every generated room) but runs no longer pick them.

Not generated: the camp.

## Templates

| Template | Banner in the woods | Shape | What the seed changes |
|---|---|---|---|
| `bend` | Crooked Path | L: two arms and a corner | arm widths, paved or cut corner |
| `hall` | Twin Clearings | I with serifs: two clearings joined by a corridor | depths, corridor width and place, border, pools or bridges beside it |
| `courtyard` | Moated Court | square walk around a moated stone court | two to four ways in, a well in the middle |
| `islands` | Stepping Isles | three or four islands joined by bridges | sizes, bridge places, one bridge missing |
| `crossroads` | Old Crossroads | four arms meeting at a stone plaza | arm widths, a side clearing or ponds |
| `switchback` | Winding Trail | three lanes joined at alternating ends | hedges or streams, a short-cut bridge |
| `lake` | Mirror Lake | a loop around water with an islet | one or two bridges |
| `gorge` | Old Causeways | a wide drop crossed by two broad stone causeways | width of the drop, where the causeways and the old courts are |

Each is also turned and mirrored at random, corners are knocked off, and the
border wanders.

## Boss arenas

One per act (`boss_arena(biome)`), on a 13x13 square so there's a middle cell
for the boss. The hero comes in at the bottom of the screen, the way out is at
the top. Each suits its boss; the seed changes sizes, corners and what stands
where.

| Biome | Arena | Boss | Shape |
|---|---|---|---|
| `forest` | Grove Ring | Thornhide | open grass, nothing in the way of a charge; the way in is out of reach of the first one |
| `marsh` | Bog Hollow | Briarbill | ponds, which the hero goes round and Briarbill leaps over |
| `desert` | Sunspire Ring | Sunstone Warden | broken walls that stop its shots |
| `cavern` | Crystal Abyss | Crystal Behemoth | an island above the underground river |
| `frost` | Glacial Crown | Glacier Sovereign | crevasses run in from the sides; one dash clears them |
| `ember` | Sanctum Ring | The Warden | a court in a broken ring of lava |

Trees, columns and barrels keep away from the middle. R+B+SELECT on a run goes
straight to a boss: Thornhide, or with Left Briarbill, Up the Sunstone Warden,
Right the Behemoth, Down the Sovereign, L the Warden.

## Biomes

| Biome | Rooms | Border | Under the bridges |
|---|---|---|---|
| `forest` | 1-3 | trees, redwoods | brook |
| `marsh` | 5 | swamp trees, cypresses | bog water |
| `desert` | 7-8 | rock steps, temple columns | deep gorge (drawn by the kit) |
| `cavern` | 10 | rock steps, stalagmites | underground river |
| `frost` | 12 | rock steps, ice spires | glacial water |
| `ember` | 14-15 | basalt steps, monoliths | lava |

`level_biome_of(shape)` says which one any room belongs to, built or generated;
props, barrels, weather, hazards and enemy colours all go by it.

## How a room is made

1. **Plan.** The template draws on a 12x12 square inside a 20x20 grid of
   diamonds (`level_cell`). A diamond is exactly 32x32 world units.
2. **Check.** Every floor cell must be reachable on foot, or the plan is
   thrown away and drawn again. The hero starts at one end of the longest
   walk and the way out is at the other, with a worn trail between them.
3. **Paint.** Kit pieces are stacked back to front, cell by cell. Equal
   stacks share a tile, so a 1024x512 room fits in 860 background tiles. If it
   doesn't, it's painted again with one kind of tree (`thrift`).
4. **Shade.** Each 8x8 cell picks one of four palettes by how deep in the
   border it is, which costs no tiles.

Collision, spawns, props and barrels read the same grid, so there's no mask to
paint. Enemies use it to walk round corners and over bridges (`level::steer`).

## Changing it

- **A new template:** add it to `level_layout`, write a `draw_...` function in
  `src/dof_level_gen.cpp`, give it names there, and add it to `NAMES` in
  `scripts/tests/test_level_gen_rom.mjs`, `scripts/view_levels.mjs` and
  `scripts/tests/test_sprite_memory_rom.mjs`. The door pool in
  `src/dof_run.cpp` has a check on its size to update. The tests know the rooms
  by number, so their counts move too. Keep channels at least
  one cell wide and anything the hero must cross at least one cell of floor.
- **New art:** replace a sheet in `art/source/tiles/forest/` (private art repo)
  and run `npm run art:tilekit`. `build/tilekit-forest.png` shows every piece.
- **Another biome:** add it to `level_biome`, put its sheets in
  `art/source/tiles/<biome>/`, and describe it in `biome_kit()` in
  `scripts/build_tilekit.py`: which pixels are liquid, and where a cliff can be
  sampled for the walls. Kits have the same pieces in the same order
  (`kit_piece`), so the templates don't change. Then add it to `kits` and
  `names` in `src/dof_level_gen.cpp`, and its water, weather and drifting
  particles in `src/dof_room_gen.cpp`.

## The run

Six acts of four levels of five rooms, 1-1 to 6-4: 120 rooms in all
(`include/dof_scenes.h`). The level's name shows as it starts (`level_name`),
and its number and a pip for each room stay in the bottom left corner.

| Room of the level | What's there |
|---|---|
| 1 to 4 | Waves: four in room 1-1, five in the rest of the first act, six after it |
| 5, levels 1 to 3 | A mini-boss with followers (`mini_boss_for_room`), with a health bar; from the desert on some come in pairs, and the third level's is one of each of the first two |
| 5, level 4 | The act's boss |

- **Kept runs** (`src/dof_checkpoint.cpp`): the run is saved at the start of
  each level, with its boons, health, hand and embers, and offered again when
  setting out. Dying drops it, and so does an update that
  changes the size of what's saved (new boons do). Change `run_tag` for any other change.
- **Later starts:** beating an act's boss opens a start at the next act, with two
  boons to pick for each act skipped (`catch_up_per_act`). The choice is
  `choose_start()`, and only shows once there is one to make.
- Boons come from the doors of a level's second room and its mini-boss. The
  others pay embers or healing, or every build would fill up before the end;
  an unhurt hero gets a Hearth boon at the third.
- A level never repeats a room. The next one can.
- `depth_of_room` turns the 120 rooms into a depth of 1 to 16, for small foes'
  health, the size of the crowds, and card odds.
- The slash starts at 2 damage, so each +1 is a small step, not a doubling. A
  small foe has 10 health: a fresh hero needs a whole combo for it, and
  mowing them down is earned. They toughen half as fast as big foes, so it
  does come.
- After a finisher (the spin or the lunge) the blade rests before the next
  chain (`combo_rest_ticks`): an empty pip shows over the hero, and fills when
  it's ready. Moving, dashing and throwing still work, and dashing out of the
  spin doesn't skip it.
- Every other small foe drops an ember, as rooms are long.
- Boss health is a table by act (`boss_hp`), mini-boss health a rule
  (`mini_boss_hp`): both keep up with the hero's boons.
- Elites, mini-bosses, big foes below half health and everything from depth 6
  are `fierce`: quicker slams in pairs with rolling rubble, and more stones.
- **Playtest:** R+B+SELECT goes to a boss: Thornhide, or with Left, Up, Right,
  Down or L a later act's. Add A for that act's first mini-boss, START for its
  second, or both for its third.
- `npm run test:run` walks every act from its first mini-boss to its boss, and
  `node scripts/tests/test_checkpoint_rom.mjs` leaves a run and picks it up again.

## Deep gorges

In the desert, cavern, frost and ember acts the drops have tall cliffs on their far sides
(`cliff0` to `cliff2`: three slices that run on from cell to cell).

- **Desert:** 104 px, fading into haze, cut from the painted Twin Bridges room
  (`gorge_cliff` in `scripts/build_tilekit.py`).
- **Cavern, frost:** 84 px, darkening, then thinning out so the moving river
  shows at the bottom. The rock comes from the tile sheets (`RIVER_CLIFFS`).
- **Ember:** the same, but only 58 px, so the lava still shows in drops two cells wide,
  and its light climbs the rock (`GLOW`), which marks the one-cell ones.

The painter does the haze first, then the cliffs from back to front, then the
ground, so whatever is nearer covers them (`stamp_cliffs`). For another biome,
add it to `RIVER_CLIFFS`, `RIVER_DEPTH` and `RIMS`.

## Stone bridges

Drawn to the grid by the kit builder, not cut from a sheet: the deck runs from
one edge of its cell to the other, so ends lie flush with the ground and longer
spans join up. The side below it is drawn before the ground, which hides its
foot, and `arch_far` and `arch_near` make one arch from bank to bank however
long the bridge is. The colours are in `BRIDGE_TONES`. The woods and the marsh
keep their wooden bridges, cut from the sheets.

## Endless columns

The cavern's stalagmites and the ice spires are drawn without a top: they run
on up out of the picture, and where the art stops must never be seen. So
`fill_prop_spots` in `src/dof_room_gen.cpp` works out how high the camera can
get in each strip of the room and only stands them where their top stays off
screen, which is mostly the upper half. Their middle is repeated for height
(`endless_column_middles`). `scripts/tests/test_column_tops_rom.mjs` takes the
hero to the highest spots of every cavern and frost room to check.

## Gaps

One dash clears a gap one cell wide, a double dash two cells. Anything wider
needs a bridge.

## Looking and testing

- `npm run view:levels -- 3` draws whole rooms to `build/levels/`, three of each;
  `-- 1 0 desert` draws one biome.
- `npm run test:levels` plays every template in the ROM: walks start to end,
  and checks a foe can follow. `-- 1 0 desert` plays one biome.
- `npm run test:boss-arenas` starts every boss in its arena: the boss reaches
  the hero, and a rough fight goes well. `-- 3 marsh` plays three marsh ones.
- B+SELECT on a run shows the edges.
- Hold L while setting out from camp to start in Sunlit Glade. The fight tests
  do this, since they need a room that's always the same.
