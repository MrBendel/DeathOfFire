#include "dof_level_paint.h"

namespace dof
{
    void stack_cells(cell_stack& s, const uint16_t* refs, int ref_stride, int ref_step, int mirrored,
                     uint16_t* out, int out_stride, int w, int h)
    {
        for(; h > 0; --h, refs += ref_stride, out += out_stride)
        {
            const uint16_t* in = refs;
            for(int x = 0; x < w; ++x, in += ref_step)
            {
                unsigned over = *in;
                if(! over) continue;
                over ^= unsigned(mirrored);
                unsigned under = out[x];
                if(! under || s.solid[over >> 1])
                {
                    out[x] = uint16_t(over);
                    continue;
                }

                unsigned flip = over & 1;           // keep one copy of mirror images
                uint32_t key = (under ^ flip) << 16 | (over ^ flip);
                unsigned slot = (key * 2654435761u) >> 19;
                int node = -1;
                while(s.hash[slot])
                {
                    int n = s.hash[slot] - 1;
                    if(s.nodes[n] == key)
                    {
                        node = n;
                        break;
                    }
                    slot = (slot + 1) & (cell_stack::hash_size - 1);
                }
                if(node < 0)
                {
                    if(s.node_count == cell_stack::max_nodes)
                    {
                        s.full = true;
                        out[x] = uint16_t(over);
                        continue;
                    }
                    node = s.node_count++;
                    s.nodes[node] = key;
                    s.hash[slot] = uint16_t(node + 1);
                }
                out[x] = uint16_t(unsigned(s.tile_count + node) << 1 | flip);
            }
        }
    }

    namespace
    {
        [[gnu::always_inline]] inline uint32_t row_of(const cell_stack& s, unsigned ref, int y)
        {
            uint32_t w = s.tiles[ref >> 1].data[y];
            if(ref & 1)
            {
                w = (w >> 16) | (w << 16);
                w = ((w >> 8) & 0x00FF00FF) | ((w & 0x00FF00FF) << 8);
                w = ((w >> 4) & 0x0F0F0F0F) | ((w & 0x0F0F0F0F) << 4);
            }
            return w;
        }
    }

    void draw_cell(const cell_stack& s, int id, bn::tile& out)
    {
        constexpr int max_depth = 24;
        uint16_t over[max_depth];
        int depth = 0;
        unsigned ref = unsigned(id) << 1;
        while(int(ref >> 1) >= s.tile_count && depth < max_depth)
        {
            uint32_t node = s.nodes[int(ref >> 1) - s.tile_count];
            over[depth++] = uint16_t((node & 0xFFFF) ^ (ref & 1));
            ref = (node >> 16) ^ (ref & 1);
        }
        if(int(ref >> 1) >= s.tile_count) ref = 0;      // deeper than any room stacks
        for(int y = 0; y < 8; ++y)
        {
            uint32_t w = row_of(s, ref, y);
            for(int i = depth - 1; i >= 0; --i)
            {
                uint32_t o = row_of(s, over[i], y);
                uint32_t mask = (o | o >> 1 | o >> 2 | o >> 3) & 0x11111111;
                w = (w & ~(mask * 15)) | o;
            }
            out.data[y] = w;
        }
    }
}
