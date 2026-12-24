# Generated levels

Rooms 1 to 3 of a run (Whispering Woods) are laid out by the game itself each
time. A template gives the room its shape, a seed gives it proportions and
dressing, and a kit of 64x32 px diamond tiles draws it. Brook Trail and Sunken
Causeway, built from the same tiles offline, stay in the mix. The painted
forest rooms are still in the ROM (SELECT on a run steps through them) but
runs no longer pick them.

Still painted: Thornhide's arena, Twin Bridges, the final arena and the camp.

## Templates

| Template | Banner | Shape | What the seed changes |
|---|---|---|---|
| `bend` | Crooked Path | L: two arms and a corner | arm widths, paved or cut corner |
| `hall` | Twin Clearings | I with serifs: two clearings joined by a corridor | depths, corridor width and place, trees, pools or bridges beside it |
| `courtyard` | Moated Court | square walk around a moated stone court | two to four ways in, a well in the middle |
| `islands` | Stepping Isles | three or four islands joined by bridges | sizes, bridge places, one bridge missing |
| `crossroads` | Old Crossroads | four arms meeting at a stone plaza | arm widths, a side clearing or ponds |
| `switchback` | Winding Trail | three lanes joined at alternating ends | hedges or streams, a short-cut bridge |
| `lake` | Mirror Lake | a loop around water with an islet | one or two bridges |

Each is also turned and mirrored at random, corners are knocked off, and the
tree line wanders.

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
   trees it is, which costs no tiles.

Collision, spawns, props and barrels read the same grid, so there's no mask to
paint. Enemies use it to walk round corners and over bridges (`level::steer`).

## Changing it

- **A new template:** add it to `level_layout`, write a `draw_...` function in
  `src/dof_level_gen.cpp`, give it names there, and add it to `NAMES` in
  `scripts/tests/test_level_gen_rom.mjs`, `scripts/view_levels.mjs` and
  `scripts/tests/test_sprite_memory_rom.mjs`. The forest door pool in
  `src/dof_run.cpp` has a check on its size to update. Keep channels at least
  one cell wide and anything the hero must cross at least one cell of floor.
- **New art:** replace a sheet in `art/source/tiles/forest/` (private art repo)
  and run `npm run art:tilekit`. `build/tilekit-forest.png` shows every piece.
- **Another biome:** make a kit with the same pieces in the same order
  (`kit_piece`), and choose it by biome in `level::generate`. The templates
  don't change.

## Looking and testing

- `npm run view:levels -- 3` draws whole rooms to `build/levels/`, three of each.
- `npm run test:levels` plays every template in the ROM: walks start to end,
  and checks a foe can follow.
- B+SELECT on a run shows the edges.
- Hold L while setting out from camp to start in Sunlit Glade. The fight tests
  do this, since they need a room that's always the same.
