#ifndef DOF_LEVEL_PAINT_H
#define DOF_LEVEL_PAINT_H

#include "bn_common.h"
#include "bn_tile.h"

#include <cstdint>

namespace dof
{
    // The inner loops of the level painter (dof_level_gen.cpp), in fast memory.
    //
    // A cell's picture is a ref: id << 1 | mirrored. Ids below the kit's tile
    // count are kit tiles; the rest are nodes, "this tile on top of that ref".
    // The same stack always gets the same node, so each different-looking cell
    // is drawn into video memory once.
    struct cell_stack
    {
        static constexpr int max_nodes = 4096;
        static constexpr int hash_size = 8192;

        const bn::tile* tiles;
        const uint8_t* solid;
        int tile_count;
        uint32_t* nodes;        // under << 16 | over
        uint16_t* hash;         // node number + 1
        int node_count;
        bool full;
    };

    // Puts a w x h block of refs on top of what the map has there.
    BN_CODE_IWRAM void stack_cells(cell_stack& s, const uint16_t* refs, int ref_stride, int ref_step, int mirrored,
                                   uint16_t* out, int out_stride, int w, int h);

    // Draws one id's picture.
    BN_CODE_IWRAM void draw_cell(const cell_stack& s, int id, bn::tile& out);
}

#endif
