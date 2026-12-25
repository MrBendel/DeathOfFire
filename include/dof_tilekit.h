#ifndef DOF_TILEKIT_H
#define DOF_TILEKIT_H

#include "bn_color.h"
#include "bn_tile.h"

#include <cstdint>

namespace dof
{
    // The pictures a generated level is drawn with (docs/LEVELS.md). Every
    // biome's kit has the same pieces in the same order, so a layout doesn't
    // care which biome it's in.
    enum class kit_piece : uint8_t
    {
        ground0, ground1, ground2,
        path, mossy,            // overlays with a thinned-out rim
        border,                 // floor under the trees
        bank_nw, bank_se, bank_n, bank_s,
        stone, stone_se, stone_nw, stone_n, stone_s, stone_w,
        bridge, rail,
        // Borders of trees: broad, small, very tall, and undergrowth. Walls of
        // rock: a high block, a middling one, a pillar to stand on it, a low one.
        tall0, tall1, tall2,
        bush,                   // low enough to stand in front of the floor
        deep,                   // under water cells, where no layer shows through
        emblem,                 // set in the middle of the paving
        cliff0, cliff1, cliff2, // the drop below a gorge's upper left edge, in three slices
        bridge_side,            // below a stone deck: drawn before the ground, which hides its foot
        arch_far, arch_near,    // the same where the bridge meets the ground, up or down the screen
        count
    };

    struct tilekit
    {
        // Position and size in 8 px cells; x and y from the map cell's own
        // top-left corner.
        struct piece
        {
            int8_t x, y;
            uint8_t w, h;
            uint16_t first;         // into refs
        };

        const bn::tile* tiles;      // tile 0 is empty
        int tile_count;
        const uint8_t* solid;       // 1: no clear pixels, hides whatever is under it
        const uint16_t* refs;       // tile << 1 | mirrored
        const piece* pieces;
        const bn::color* colors;    // four shades of 16, sunlit to deep shade
        bool walls;                 // borders are rock, not trees
        bool wooden;                // bridges have a handrail in front of the hero
        bool gorge;                 // water cells are a drop, with cliffs on the far sides
    };

    extern const tilekit forest_tilekit;
    extern const tilekit marsh_tilekit;
    extern const tilekit desert_tilekit;
    extern const tilekit cavern_tilekit;
    extern const tilekit frost_tilekit;
    extern const tilekit ember_tilekit;
}

#endif
