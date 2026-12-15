#include "dof_room_gen.h"

#include "dof_iso.h"
#include "dof_room_masks.h"

#include "bn_regular_bg_items_arena.h"
#include "bn_regular_bg_items_arena_sandstone.h"
#include "bn_regular_bg_items_arena_sanctum.h"

namespace dof
{
    namespace
    {
        unsigned next_rng(unsigned& state)
        {
            state = state * 1664525u + 1013904223u;
            return state;
        }
    }

    bn::fixed_point procedural_room::screen_to_world(bn::fixed sx, bn::fixed sy)
    {
        // Inverse of iso::project(w, 0): sx = wx - wy, sy = (wx + wy) / 2 + 8
        bn::fixed sum = (sy - 8) * 2;
        return bn::fixed_point((sum + sx) / 2, (sum - sx) / 2);
    }

    room_tile procedural_room::grid_at(int gx, int gy) const
    {
        if(gx < 0 || gx >= grid_w || gy < 0 || gy >= grid_h)
        {
            return room_tile::wall;
        }
        int idx = _biome % 3;
        return room_tile(painted_room_masks[idx][gy * grid_w + gx]);
    }

    room_tile procedural_room::tile_at_screen(bn::fixed sx, bn::fixed sy) const
    {
        int gx = (sx + map_px / 2).floor_integer() / tile_px;
        int gy = (sy + map_px / 2).floor_integer() / tile_px;
        return grid_at(gx, gy);
    }

    room_tile procedural_room::tile_at_world(bn::fixed_point world) const
    {
        bn::fixed_point s = project(world, 0);
        return tile_at_screen(s.x(), s.y());
    }

    bool procedural_room::can_stand(bn::fixed_point world, bool allow_pit) const
    {
        // Check a compact 4-point footprint around feet so edges feel crisp & generous
        bn::fixed_point s = project(world, 0);
        static constexpr int ox[4] = { -4, 4, -4, 4 };
        static constexpr int oy[4] = { -2, -2, 3, 3 };
        for(int i = 0; i < 4; ++i)
        {
            room_tile t = tile_at_screen(s.x() + ox[i], s.y() + oy[i]);
            if(t == room_tile::floor)
            {
                continue;
            }
            if(t == room_tile::pit && allow_pit)
            {
                continue;
            }
            return false;
        }
        return true;
    }

    bool procedural_room::blocks_projectile(bn::fixed_point world) const
    {
        return tile_at_world(world) == room_tile::wall;
    }

    bn::fixed_point procedural_room::hero_spawn() const
    {
        if(_shape == room_shape::sandstone_bridges)
        {
            // Upper-left sunlit sandstone terrace with sun medallion
            return screen_to_world(-110, -108);
        }
        return screen_to_world(0, 8);
    }

    int procedural_room::fill_prop_spots(bn::fixed_point* out_world, int max_count, unsigned seed) const
    {
        int count = 0;
        bn::fixed_point spawn = hero_spawn();

        // Mix of tactical interior cover (visible right in the clearing/terraces)
        // and outer flank landmarks, guaranteed to be on 3x3 walkable pads.
        static constexpr int candidates[][2] = {
            // Interior tactical cover (near center/mid-ground, like BoF IV forest trees)
            { 19, 13 }, { 12, 18 }, { 21, 19 }, { 10, 12 },
            { 14, 9 },  { 18, 22 }, { 9, 16 },  { 22, 15 },
            // Outer terrace / ring flanks
            { 7, 7 },   { 24, 7 },  { 7, 24 },  { 24, 24 },
            { 15, 5 },  { 16, 26 }, { 5, 15 },  { 26, 16 },
        };
        constexpr int n_cand = int(sizeof(candidates) / sizeof(candidates[0]));

        unsigned rng = seed ^ 0x5A17u;
        // Start within the first 4 interior candidates so every room gets immediate mid-ground cover
        int start = int(next_rng(rng) % 4u);

        for(int step = 0; step < n_cand && count < max_count; ++step)
        {
            int idx = (start + step) % n_cand;
            int gx = candidates[idx][0];
            int gy = candidates[idx][1];

            // Require a 3x3 walkable pad so props never overhang a chasm or lava moat
            bool ok = true;
            for(int dy = -1; dy <= 1 && ok; ++dy)
            {
                for(int dx = -1; dx <= 1; ++dx)
                {
                    if(grid_at(gx + dx, gy + dy) != room_tile::floor)
                    {
                        ok = false;
                        break;
                    }
                }
            }
            if(! ok)
            {
                continue;
            }

            bn::fixed sx = (gx - grid_w / 2) * tile_px + tile_px / 2;
            bn::fixed sy = (gy - grid_h / 2) * tile_px + tile_px / 2;
            bn::fixed_point w = screen_to_world(sx, sy);

            bn::fixed dx = w.x() - spawn.x();
            bn::fixed dy = w.y() - spawn.y();
            if(dx * dx + dy * dy < 36 * 36)
            {
                continue;
            }

            bool too_close = false;
            for(int j = 0; j < count; ++j)
            {
                bn::fixed px = w.x() - out_world[j].x();
                bn::fixed py = w.y() - out_world[j].y();
                if(px * px + py * py < 56 * 56)
                {
                    too_close = true;
                    break;
                }
            }
            if(too_close)
            {
                continue;
            }

            out_world[count++] = w;
        }
        return count;
    }

    bn::string_view procedural_room::shape_name() const
    {
        switch(_shape)
        {
        case room_shape::forest_clearing:   return "Forest Glade";
        case room_shape::sandstone_bridges: return "Twin Bridges";
        case room_shape::sanctum_ring:      return "Sanctum Ring";
        default:                            return "Arena";
        }
    }

    void procedural_room::reset()
    {
        _bg.reset();
    }

    void procedural_room::generate(room_shape shape, int biome_idx, unsigned /*seed*/, const bn::camera_ptr& camera)
    {
        _biome = biome_idx % 3;
        _shape = room_shape(_biome);
        (void)shape;

        // Free previous 940-tile regular BG before allocating the new one to avoid VRAM spikes
        _bg.reset();
        switch(_biome)
        {
        case 1:
            _bg = bn::regular_bg_items::arena_sandstone.create_bg(0, 0);
            break;
        case 2:
            _bg = bn::regular_bg_items::arena_sanctum.create_bg(0, 0);
            break;
        default:
            _bg = bn::regular_bg_items::arena.create_bg(0, 0);
            break;
        }
        _bg->set_priority(3);
        _bg->set_camera(camera);
    }
}
