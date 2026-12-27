#ifndef DOF_LEVEL_GEN_H
#define DOF_LEVEL_GEN_H

#include "bn_fixed_point.h"
#include "bn_regular_bg_ptr.h"
#include "bn_string_view.h"

#include <cstdint>

namespace dof
{
    struct tilekit;

    // The templates. Each has random proportions and is turned or mirrored at
    // random, so one template gives many rooms.
    enum class level_layout : uint8_t
    {
        bend,           // L: two arms and a corner
        hall,           // I with serifs: two clearings joined by a corridor
        courtyard,      // a square walk around a moated stone court
        islands,        // three or four islands joined by bridges
        crossroads,     // four arms meeting at a stone plaza
        switchback,     // three lanes joined at alternating ends
        lake,           // a loop around water, with an islet in the middle
        gorge,          // a wide drop crossed by two broad causeways
        count,
        arena = count,  // the act's boss fight: drawn differently in every biome
        clearing,       // plain ground, if nothing else works out
    };

    // The acts, in the order a run visits them. Each has its own tile kit and
    // the same templates.
    enum class level_biome : uint8_t
    {
        forest, marsh, desert, cavern, frost, ember,
        count
    };

    enum class level_cell : uint8_t
    {
        border,         // trees or rock; everything outside the grid is this too
        water,
        ground,
        path,
        mossy,
        stone,
        bridge_u,       // crossed along u, "\" on screen
        bridge_v,       // crossed along v, "/" on screen
    };

    // Read by scripts/tests/test_level_gen_rom.mjs.
    struct level_probe_t
    {
        int layout = -1;
        int biome = -1;
        int seed = 0;
        int tries = 0;          // plans thrown away before this one
        int thrift = 0;         // 0: full variety; higher: simplified to fit the tile budget
        int tiles = 0;          // background tiles used
        int wanted[3] = {};     // tiles each thrift level tried would have needed
        int nodes = 0;          // stacked cells worked out while drawing
        int floor_cells = 0;
        int unreachable = 0;    // floor cells the hero can't walk to (must stay 0)
        int hero_cell = 0, exit_cell = 0;   // v * 20 + u
        int route = 0;          // walking distance between them, in cells
        int failed = 0;         // rooms that had to fall back to the plain clearing
        int vram = 0;           // address of the first tile, for the room viewer
    };

    extern level_probe_t level_probe;

    // One generated level at a time: a grid of 64x32 px diamonds, each exactly
    // 32x32 world units, holding what the room is made of. Collision, spawn
    // points, enemy routes and the picture all come from this grid.
    namespace level
    {
        constexpr int size = 20;
        constexpr int cell_units = 32;
        constexpr int map_w = 1024, map_h = 512;

        void generate(level_biome biome, level_layout layout, unsigned seed);
        [[nodiscard]] level_layout layout();
        [[nodiscard]] bool wooden_bridges();
        [[nodiscard]] bn::string_view name(level_biome biome, level_layout layout);
        [[nodiscard]] bn::string_view short_name(level_biome biome, level_layout layout);

        [[nodiscard]] level_cell at(int u, int v);
        [[nodiscard]] level_cell at(const bn::fixed_point& world);
        [[nodiscard]] bool walkable(int u, int v);
        [[nodiscard]] bn::fixed_point centre(int cell);

        [[nodiscard]] bn::fixed_point hero_spot();
        [[nodiscard]] bn::fixed_point exit_spot();
        [[nodiscard]] bn::fixed_point middle_spot();
        // Cells with floor all round, in an order picked by the seed.
        int open_spots(bn::fixed_point* out, int max_count, unsigned seed, int* tried = nullptr);

        // Keeps a circle out of trees and, unless over_water, off the water.
        [[nodiscard]] bn::fixed_point push_out(bn::fixed_point p, int radius, bool over_water);

        // Call once a frame: keeps the distances behind steer() up to date.
        void update();

        // Where to walk next to reach the hero: straight at them when nothing
        // is in the way, otherwise round the corner or over the bridge.
        [[nodiscard]] bn::fixed_point steer(const bn::fixed_point& from, const bn::fixed_point& hero);
        // A place to spawn an enemy, a few cells' walk from the hero.
        [[nodiscard]] bn::fixed_point spawn_near(const bn::fixed_point& hero, unsigned random);

        // Puts the picture in video memory. Cheap to call again after a menu:
        // the room is only worked out once.
        [[nodiscard]] bn::regular_bg_ptr create_bg();
    }
}

#endif
