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

    void procedural_room::fill_door_spots(bn::fixed_point out_doors[2], bool out_hflip[2]) const
    {
        // Two built-in 64x64 angle-matched architectural gateways per arena (visually verified flush on walls)
        int gx0 = 6, gy0 = 5, gx1 = 25, gy1 = 5;
        bool hf0 = false, hf1 = true;  // Forest Glade: NW & NE mossy corner walls

        if(_shape == room_shape::sandstone_bridges)
        {
            // Twin Bridges: far SE terrace wings across the twin bridges
            gx0 = 28; gy0 = 17; hf0 = false;
            gx1 = 18; gy1 = 28; hf1 = true;
        }
        else if(_shape == room_shape::sanctum_ring)
        {
            // Sanctum Ring: NW & NE octagonal parapet walls flanking north stairs
            gx0 = 9;  gy0 = 4; hf0 = true;
            gx1 = 22; gy1 = 4; hf1 = false;
        }

        auto cell_to_world = [](int gx, int gy) -> bn::fixed_point
        {
            // Door spots are in 32x32 (16px) room coordinates
            bn::fixed sx = (gx - 16) * 16 + 8;
            bn::fixed sy = (gy - 16) * 16 + 8;
            return screen_to_world(sx, sy);
        };
        out_doors[0] = cell_to_world(gx0, gy0);
        out_doors[1] = cell_to_world(gx1, gy1);
        out_hflip[0] = hf0;
        out_hflip[1] = hf1;
    }

    int procedural_room::fill_prop_spots(bn::fixed_point* out_world, int max_count, unsigned seed) const
    {
        int count = 0;
        bn::fixed_point spawn = hero_spawn();

        // Biome-specific architectural anchor pools (32x32 grid, 16px per cell):
        // - Forest Glade: organic grove framing the clearing + 2-3 mid-ground cover trees
        //   offset from the central crossroad (like BoF IV forest clearings).
        // - Twin Bridges: pillars framing the two sunlit terraces & corners, keeping BOTH
        //   carved sun medallions (upper-left ~7..10,5..8 and lower-right ~22..25,24..27)
        //   and BOTH arched bridges completely clear!
        // - Sanctum Ring: ceremonial obsidian monoliths around the outer octagonal walkway
        //   ring (N/S/E/W landings & corners), keeping the central rune altar & all 4
        //   diagonal bridges wide open for boss combat!
        static constexpr int forest_spots[][2] = {
            // Mid-ground tactical cover trees (offset from center spawn 16,16)
            { 11, 12 }, { 21, 13 }, { 12, 21 }, { 20, 21 },
            // Outer grove trees framing the clearing edges
            { 6, 15 },  { 25, 16 }, { 15, 6 },  { 16, 26 },
            { 8, 8 },   { 23, 8 },  { 8, 23 },  { 23, 23 },
        };
        static constexpr int sandstone_spots[][2] = {
            // West/upper-left terrace cleanly framing the upper sun medallion (never on steps/railings)
            { 4, 4 },   { 13, 4 },  { 4, 13 },  { 17, 5 },
            { 2, 10 },  { 10, 1 },
            // East/lower-right terrace cleanly framing the lower sun medallion
            { 27, 19 }, { 19, 27 }, { 27, 27 }, { 29, 23 },
            { 22, 29 },
        };
        static constexpr int sanctum_spots[][2] = {
            // Central altar island flanks (clear of all 4 diagonal bridge ramps & center spawn)
            { 11, 16 }, { 20, 16 },
            // Outer octagonal ring diagonal landings & N/S flat stone pads (zero parapet/step overlap)
            { 8, 7 },   { 23, 7 },  { 7, 25 },  { 24, 25 },
            { 15, 5 },  { 16, 29 },
        };

        const int (*candidates)[2] = forest_spots;
        int n_cand = int(sizeof(forest_spots) / sizeof(forest_spots[0]));
        if(_shape == room_shape::sandstone_bridges)
        {
            candidates = sandstone_spots;
            n_cand = int(sizeof(sandstone_spots) / sizeof(sandstone_spots[0]));
        }
        else if(_shape == room_shape::sanctum_ring)
        {
            candidates = sanctum_spots;
            n_cand = int(sizeof(sanctum_spots) / sizeof(sanctum_spots[0]));
        }

        // Helper: ensure (gx, gy) (in 32x32 16px anchor coords -> 64x64 8px mask) sits on solid ground
        auto is_good_spot = [&](int gx32, int gy32) -> bool
        {
            int gx = gx32 * 2 + 1;
            int gy = gy32 * 2 + 1;
            // 1) Require a walkable 5x5 pad (40x40 px) around the obstacle base
            for(int dy = -2; dy <= 2; ++dy)
            {
                for(int dx = -2; dx <= 2; ++dx)
                {
                    if(grid_at(gx + dx, gy + dy) != room_tile::floor)
                    {
                        return false;
                    }
                }
            }

            // 2) Reject narrow bridge / causeway bottlenecks
            bool pit_w = false, pit_e = false, pit_n = false, pit_s = false;
            for(int d = 2; d <= 6; ++d)
            {
                if(grid_at(gx - d, gy) == room_tile::pit) pit_w = true;
                if(grid_at(gx + d, gy) == room_tile::pit) pit_e = true;
                if(grid_at(gx, gy - d) == room_tile::pit) pit_n = true;
                if(grid_at(gx, gy + d) == room_tile::pit) pit_s = true;
            }
            if((pit_w && pit_e) || (pit_n && pit_s))
            {
                return false;
            }

            // 3) Avoid overhanging a south pit drop-off
            if(grid_at(gx, gy + 4) == room_tile::pit)
            {
                return false;
            }

            return true;
        };

        // Pick a seeded subset so each room has clean variation while preserving
        // balanced coverage (start offset within first 4 primary spots).
        unsigned rng = seed ^ 0x5A17u;
        int start = int(next_rng(rng) % 4u);

        for(int step = 0; step < n_cand && count < max_count; ++step)
        {
            int idx = (start + step) % n_cand;
            int gx = candidates[idx][0];
            int gy = candidates[idx][1];

            if(! is_good_spot(gx, gy))
            {
                continue;
            }

            bn::fixed sx = (gx - 16) * 16 + 8;
            bn::fixed sy = (gy - 16) * 16 + 8;
            bn::fixed_point w = screen_to_world(sx, sy);

            // Keep generous clearance around hero spawn so combat starts cleanly
            bn::fixed dx = w.x() - spawn.x();
            bn::fixed dy = w.y() - spawn.y();
            if(dx * dx + dy * dy < 52 * 52)
            {
                continue;
            }

            // Keep generous spacing between obstacles so player & Warden never get wedged
            bool too_close = false;
            for(int j = 0; j < count; ++j)
            {
                bn::fixed px = w.x() - out_world[j].x();
                bn::fixed py = w.y() - out_world[j].y();
                if(px * px + py * py < 70 * 70)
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

    int procedural_room::fill_destructible_spots(
        bn::fixed_point* out_world, int max_count,
        const bn::fixed_point* avoid_props, int avoid_count, unsigned seed) const
    {
        int count = 0;
        bn::fixed_point spawn = hero_spawn();

        // Smashable barrels/urns placed in inviting Hades-style side pockets & flanks
        // (verified clear of steps, bridge railings, sun medallions, and spawn).
        static constexpr int forest_dest[][2] = {
            { 18, 15 }, { 13, 15 }, { 15, 19 }, { 16, 11 },
            { 9, 14 },  { 22, 18 }, { 10, 19 }, { 21, 10 },
        };
        static constexpr int sandstone_dest[][2] = {
            { 6, 11 },  { 11, 6 },  { 5, 6 },   { 14, 7 },
            { 25, 20 }, { 20, 25 }, { 26, 25 }, { 18, 25 },
        };
        static constexpr int sanctum_dest[][2] = {
            // Flanking the central altar (great for luring enemies into Ember Urn blasts!)
            // plus outer ring pockets clear of bridge ramps
            { 12, 14 }, { 19, 14 }, { 12, 18 }, { 19, 18 },
            { 10, 6 },  { 21, 6 },  { 10, 26 }, { 21, 26 },
        };

        const int (*candidates)[2] = forest_dest;
        int n_cand = int(sizeof(forest_dest) / sizeof(forest_dest[0]));
        if(_shape == room_shape::sandstone_bridges)
        {
            candidates = sandstone_dest;
            n_cand = int(sizeof(sandstone_dest) / sizeof(sandstone_dest[0]));
        }
        else if(_shape == room_shape::sanctum_ring)
        {
            candidates = sanctum_dest;
            n_cand = int(sizeof(sanctum_dest) / sizeof(sanctum_dest[0]));
        }

        unsigned rng = seed ^ 0xD357u;
        int start = int(next_rng(rng) % 2u);

        for(int step = 0; step < n_cand && count < max_count; ++step)
        {
            int idx = (start + step) % n_cand;
            int gx = candidates[idx][0];
            int gy = candidates[idx][1];

            // Require walkable 4x4 (32x32 px) pad in 64x64 mask
            bool ok = true;
            int gx64 = gx * 2 + 1;
            int gy64 = gy * 2 + 1;
            for(int dy = -1; dy <= 1 && ok; ++dy)
            {
                for(int dx = -1; dx <= 1; ++dx)
                {
                    if(grid_at(gx64 + dx, gy64 + dy) != room_tile::floor)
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

            bn::fixed sx = (gx - 16) * 16 + 8;
            bn::fixed sy = (gy - 16) * 16 + 8;
            bn::fixed_point w = screen_to_world(sx, sy);

            // Clear of hero spawn
            bn::fixed dx = w.x() - spawn.x();
            bn::fixed dy = w.y() - spawn.y();
            if(dx * dx + dy * dy < 28 * 28)
            {
                continue;
            }

            // Clear of solid obstacles
            bool overlap = false;
            for(int j = 0; j < avoid_count; ++j)
            {
                bn::fixed px = w.x() - avoid_props[j].x();
                bn::fixed py = w.y() - avoid_props[j].y();
                if(px * px + py * py < 30 * 30)
                {
                    overlap = true;
                    break;
                }
            }
            if(overlap)
            {
                continue;
            }

            // Clear of other destructibles
            for(int j = 0; j < count; ++j)
            {
                bn::fixed px = w.x() - out_world[j].x();
                bn::fixed py = w.y() - out_world[j].y();
                if(px * px + py * py < 32 * 32)
                {
                    overlap = true;
                    break;
                }
            }
            if(overlap)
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

    bn::string_view procedural_room::biome_short_name(int biome_idx)
    {
        switch(biome_idx % 3)
        {
        case 1:  return "Bridges";
        case 2:  return "Sanctum";
        default: return "Glade";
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
