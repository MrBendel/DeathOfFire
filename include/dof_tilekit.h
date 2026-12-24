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
        tall0, tall1, tall2,    // border props: broad, small, very tall
        bush,                   // low enough to stand in front of the floor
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
    };

    extern const tilekit forest_tilekit;
}

#endif
