#include "dof_room_gen.h"
#include "dof_pace.h"

#include "dof_iso.h"
#include "dof_room_shapes.h"

#include "bn_core.h"
#include "bn_math.h"
#include "bn_sprite_items_bridge_rail.h"
#include "bn_sprite_items_causeway_slab.h"
#include "bn_sprite_items_collision_dot.h"
#include "bn_sprites.h"

#include "dof_sprite_guard.h"

#include "bn_regular_bg_items_arena.h"
#include "bn_regular_bg_items_arena_forest_boss.h"
#include "bn_regular_bg_items_arena_forest_boss_fg.h"
#include "bn_regular_bg_items_arena_forest_brook.h"
#include "bn_regular_bg_items_arena_forest_causeway.h"
#include "bn_regular_bg_items_arena_forest_ravine.h"
#include "bn_regular_bg_items_arena_forest_river.h"
#include "bn_regular_bg_items_arena_forest_shrine.h"
#include "bn_regular_bg_items_arena_sandstone.h"
#include "bn_regular_bg_items_arena_sandstone_chasm.h"
#include "bn_regular_bg_items_arena_ember_causeway.h"
#include "bn_regular_bg_items_arena_ember_lava.h"
#include "bn_regular_bg_items_arena_forest_water.h"
#include "bn_regular_bg_items_arena_cavern_gorge.h"
#include "bn_regular_bg_items_arena_cavern_water.h"
#include "bn_regular_bg_items_arena_desert_boss.h"
#include "bn_regular_bg_items_arena_cavern_boss.h"
#include "bn_regular_bg_items_arena_marsh_mist.h"
#include "bn_regular_bg_items_arena_marsh_boss.h"
#include "bn_regular_bg_items_arena_marsh_water.h"
#include "bn_regular_bg_items_arena_frost_span.h"
#include "bn_regular_bg_items_arena_frost_boss.h"
#include "bn_regular_bg_items_arena_frost_chasm.h"
#include "bn_regular_bg_items_arena_sanctum.h"
#include "bn_regular_bg_items_weather_sandstone.h"
#include "bn_regular_bg_items_weather_sanctum.h"
#include "bn_regular_bg_items_weather_frost.h"
#include "bn_regular_bg_items_weather_marsh.h"
#include "bn_regular_bg_items_weather_cavern.h"

namespace dof
{
    room_probe_t room_probe;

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

    namespace
    {
        // The painted mask's class at a cell of the 2-bit packed tile grid.
        room_tile shape_tile(const room_shapes::room& shapes, int cx, int cy)
        {
            int gw = shapes.map_w / room_shapes::cell_px;
            int i = cy * gw + cx;
            return room_tile((shapes.tiles[i >> 2] >> ((i & 3) * 2)) & 3);
        }
    }

    int procedural_room::map_w() const
    {
        if(is_generated(_shape)) return level::map_w;
        return room_shapes::rooms[int(_shape)].map_w;
    }

    int procedural_room::map_h() const
    {
        if(is_generated(_shape)) return level::map_h;
        return room_shapes::rooms[int(_shape)].map_h;
    }

    namespace
    {
        room_tile level_tile(const bn::fixed_point& world)
        {
            level_cell c = level::at(world);
            return c == level_cell::border ? room_tile::wall : c == level_cell::water ? room_tile::pit : room_tile::floor;
        }
    }

    room_tile procedural_room::grid_at(int gx, int gy) const
    {
        if(is_generated(_shape))
        {
            return tile_at_screen(gx * tile_px + tile_px / 2 - level::map_w / 2,
                                  gy * tile_px + tile_px / 2 - level::map_h / 2);
        }
        const room_shapes::room& shapes = room_shapes::rooms[int(_shape)];
        int max_gx = shapes.map_w / tile_px;
        int max_gy = shapes.map_h / tile_px;
        if(gx < 0 || gx >= max_gx || gy < 0 || gy >= max_gy)
        {
            return room_tile::wall;
        }
        // Sample the middle of the 8 px cell on the finer tile grid.
        constexpr int scale = tile_px / room_shapes::cell_px;
        return shape_tile(shapes, gx * scale + scale / 2, gy * scale + scale / 2);
    }

    room_tile procedural_room::tile_at_screen(bn::fixed sx, bn::fixed sy) const
    {
        if(is_generated(_shape))
        {
            return level_tile(screen_to_world(sx, sy));
        }
        const room_shapes::room& shapes = room_shapes::rooms[int(_shape)];
        int px = (sx + shapes.map_w / 2).floor_integer();
        int py = (sy + shapes.map_h / 2).floor_integer();

        if(px < 0 || px >= shapes.map_w || py < 0 || py >= shapes.map_h)
        {
            return room_tile::wall;
        }

        int cell = room_shapes::cell_px;
        return shape_tile(shapes, px / cell, py / cell);
    }

    bool procedural_room::in_active_bridge(const bn::fixed_point& world, int pad) const
    {
        if(! _has_dyn_bridge || ! _dyn_bridge_active)
        {
            return false;
        }
        return world.x() >= _dyn_min_x - pad && world.x() <= _dyn_max_x + pad &&
               world.y() >= _dyn_min_y - pad && world.y() <= _dyn_max_y + pad;
    }

    room_tile procedural_room::tile_at_world(bn::fixed_point world) const
    {
        if(is_generated(_shape))
        {
            return level_tile(world);
        }
        if(in_active_bridge(world))
        {
            return room_tile::floor;
        }
        bn::fixed_point s = project(world, 0);
        return tile_at_screen(s.x(), s.y());
    }

    bool procedural_room::can_stand(bn::fixed_point world, bool allow_pit) const
    {
        // Movers keep their distance from edges through move(); this only asks
        // what is under their feet.
        room_tile t = tile_at_world(world);
        return t == room_tile::floor || (allow_pit && t == room_tile::pit);
    }

    namespace
    {
        bn::fixed raw(int32_t data)
        {
            return bn::fixed::from_data(data);
        }

        // Pushes a circle out of every solid edge near it, along the edge's
        // normal, so it slides along walls at any angle.
        bn::fixed_point push_out(const room_shapes::room& shapes, bn::fixed_point p, int radius, bool through_ledges)
        {
            int col = (p.x().floor_integer() - shapes.bucket_x) / room_shapes::bucket_size;
            int row = (p.y().floor_integer() - shapes.bucket_y) / room_shapes::bucket_size;

            if(p.x().floor_integer() < shapes.bucket_x || p.y().floor_integer() < shapes.bucket_y ||
                    col >= shapes.bucket_cols || row >= shapes.bucket_rows)
            {
                return p;
            }

            int bucket = row * shapes.bucket_cols + col;
            int first = shapes.bucket_start[bucket];
            int last = shapes.bucket_start[bucket + 1];
            bn::fixed r = radius;

            // Two passes settle corners, where two edges push at once.
            for(int pass = 0; pass < 2; ++pass)
            {
                for(int i = first; i < last; ++i)
                {
                    const room_shapes::edge& e = shapes.edges[shapes.bucket_edges[i]];

                    if(e.ledge && through_ledges)
                    {
                        continue;
                    }

                    bn::fixed rx = p.x() - raw(e.ax);
                    bn::fixed ry = p.y() - raw(e.ay);
                    bn::fixed along = rx * raw(e.ux) + ry * raw(e.uy);

                    if(along < 0 || along > raw(e.length))
                    {
                        continue;
                    }

                    // Signed distance: positive on the open side. A mover a little
                    // way through (a corner, the end of a dash) is pushed back too.
                    bn::fixed out = rx * raw(e.nx) + ry * raw(e.ny);

                    if(out < r && out > -r)
                    {
                        bn::fixed push = r - out;
                        p += bn::fixed_point(raw(e.nx) * push, raw(e.ny) * push);
                    }
                }
            }

            return p;
        }
    }

    bn::fixed_point procedural_room::move(const bn::fixed_point& from, const bn::fixed_point& to,
                                          int radius, bool through_ledges) const
    {
        const bool generated = is_generated(_shape);
        const room_shapes::room& shapes = room_shapes::rooms[generated ? 0 : int(_shape)];
        radius = bn::min(radius, room_shapes::max_radius);

        // Small steps, so a fast dash cannot skip clean over an edge.
        bn::fixed_point delta = to - from;
        int span = bn::max(bn::abs(delta.x()), bn::abs(delta.y())).ceil_integer();
        int steps = bn::max(1, (span + 2) / 3);
        bn::fixed_point step = steps == 1 ? delta : bn::fixed_point(delta.x() / steps, delta.y() / steps);
        bn::fixed_point p = from;

        for(int i = 0; i < steps; ++i)
        {
            // Solids first, walls last: a tree beside a wall can't push you into it.
            bn::fixed_point next = push_out_of_solids(p + step, radius, through_ledges);
            if(generated)
            {
                p = level::push_out(next, radius, through_ledges);
                continue;
            }
            bool on_dyn = in_active_bridge(next, 6);
            p = push_out(shapes, next, radius, through_ledges || on_dyn);
            if(on_dyn && ! through_ledges && tile_at_screen(project(p, 0).x(), project(p, 0).y()) == room_tile::pit)
            {
                p.set_y(bn::clamp(p.y(), _dyn_min_y + 4, _dyn_max_y - 4));
            }
        }

        room_tile under = tile_at_world(p);
        if(under == room_tile::wall || under == room_tile::low)
        {
            ++room_probe.inside_solid;
        }

        return p;
    }

    void procedural_room::clear_solids()
    {
        _solids.clear();
    }

    void procedural_room::add_solid(const bn::fixed_point& centre, int radius, bool breakable)
    {
        if(! _solids.full())
        {
            _solids.push_back(solid{ centre, int16_t(radius), breakable });
        }

        room_probe.solids = _solids.size();
        if(tile_at_world(centre) != room_tile::floor)
        {
            ++room_probe.bad_solids;
            room_probe.bad_x = centre.x().round_integer();
            room_probe.bad_y = centre.y().round_integer();
        }
    }

    void procedural_room::remove_solid(const bn::fixed_point& centre)
    {
        for(auto it = _solids.begin(); it != _solids.end(); ++it)
        {
            if(it->centre == centre)
            {
                _solids.erase(it);
                return;
            }
        }
    }

    bn::fixed_point procedural_room::push_out_of_solids(bn::fixed_point p, int radius, bool dashing) const
    {
        for(const solid& s : _solids)
        {
            if(dashing && s.breakable)
            {
                continue;
            }

            bn::fixed reach = s.radius + radius;
            bn::fixed dx = p.x() - s.centre.x();
            bn::fixed dy = p.y() - s.centre.y();

            if(bn::abs(dx) >= reach || bn::abs(dy) >= reach)
            {
                continue;
            }

            bn::fixed d2 = dx * dx + dy * dy;

            if(d2 < reach * reach)
            {
                if(d2 == 0)
                {
                    p.set_y(s.centre.y() + reach);     // dead centre: out the front
                    continue;
                }

                bn::fixed d = bn::sqrt(d2);
                bn::fixed push = (reach - d) / d;
                p += bn::fixed_point(dx * push, dy * push);
            }
        }

        return p;
    }

    void procedural_room::update_overlay(const bn::fixed_point& cam_pos)
    {
        if(! _overlay_on || ! _camera)
        {
            _overlay.clear();
            return;
        }

        const bn::sprite_item& item = bn::sprite_items::collision_dot;
        int used = 0;
        bool full = false;
        // A debug view must never starve the game: keep 32 sprite slots free,
        // dropping dots when the game needs more.
        int cap = bn::max(0, bn::min(int(_overlay.max_size()), _overlay.size() + bn::sprites::available_items_count() - 32));

        // Dots along one edge, given its start, direction and length in world units.
        auto dot_edge = [&](const bn::fixed_point& start, const bn::fixed_point& along, bn::fixed length, bool ledge)
        {
            for(bn::fixed t = 3; t < length; t += 9)
            {
                bn::fixed_point world(start.x() + along.x() * t, start.y() + along.y() * t);
                bn::fixed_point s = project(world, 0);

                if(bn::abs(s.x() - cam_pos.x()) > 124 || bn::abs(s.y() - cam_pos.y()) > 84)
                {
                    continue;
                }

                int frame = ledge ? 1 : 0;

                if(used >= cap)
                {
                    full = true;
                    break;
                }

                if(used < _overlay.size())
                {
                    _overlay[used].set_position(s);
                    _overlay[used].set_tiles(item.tiles_item(), frame);
                }
                else
                {
                    bn::optional<bn::sprite_ptr> dot = _overlay.full() ? bn::nullopt : create_decor(item, s, frame);

                    if(! dot)
                    {
                        full = true;
                        break;
                    }

                    dot->set_camera(*_camera);
                    dot->set_z_order(-32000);
                    _overlay.push_back(bn::move(*dot));
                }

                ++used;
            }
        };

        if(is_generated(_shape))
        {
            // Every side a floor cell shares with trees or water.
            for(int c = 0; c < level::size * level::size && ! full; ++c)
            {
                int u = c % level::size, v = c / level::size;
                if(! level::walkable(u, v)) continue;
                bn::fixed_point corner = level::centre(c) - bn::fixed_point(16, 16);
                if(! level::walkable(u - 1, v)) dot_edge(corner, bn::fixed_point(0, 1), 32, level::at(u - 1, v) == level_cell::water);
                if(! level::walkable(u, v - 1)) dot_edge(corner, bn::fixed_point(1, 0), 32, level::at(u, v - 1) == level_cell::water);
                if(! level::walkable(u + 1, v)) dot_edge(corner + bn::fixed_point(32, 0), bn::fixed_point(0, 1), 32, level::at(u + 1, v) == level_cell::water);
                if(! level::walkable(u, v + 1)) dot_edge(corner + bn::fixed_point(0, 32), bn::fixed_point(1, 0), 32, level::at(u, v + 1) == level_cell::water);
            }
        }
        else
        {
            const room_shapes::room& shapes = room_shapes::rooms[int(_shape)];
            for(int e = 0; e < shapes.edge_count && ! full; ++e)
            {
                const room_shapes::edge& edge = shapes.edges[e];
                dot_edge(bn::fixed_point(raw(edge.ax), raw(edge.ay)), bn::fixed_point(raw(edge.ux), raw(edge.uy)),
                         raw(edge.length), edge.ledge);
            }
        }

        while(_overlay.size() > used)
        {
            _overlay.pop_back();
        }
    }

    bool procedural_room::blocks_projectile(bn::fixed_point world) const
    {
        return tile_at_world(world) == room_tile::wall;
    }

    bn::fixed_point procedural_room::hero_spawn() const
    {
        if(is_generated(_shape)) return level::hero_spot();
        if(_shape == room_shape::sandstone_bridges)
        {
            // Upper-left sunlit sandstone terrace with sun medallion
            return screen_to_world(-110, -108);
        }
        if(_shape == room_shape::forest_ravine || _shape == room_shape::forest_river)
        {
            // Upper-left sunlit riverbank / plateau above the twin bridges
            return screen_to_world(-96, -86);
        }
        if(_shape == room_shape::forest_shrine)
        {
            // Center of the ancient carved leaf-and-sun limestone plaza
            return screen_to_world(0, 12);
        }
        if(_shape == room_shape::forest_boss)
        {
            // South side of the huge octagonal boss coliseum facing the central ring
            return screen_to_world(0, 128);
        }
        if(_shape == room_shape::forest_brook)
        {
            // Far West sunlit trailhead clearing of the 1024x512 scrolling stage
            return screen_to_world(-290, 20);
        }
        if(_shape == room_shape::forest_causeway)
        {
            // West Ruined Courtyard Island of the 1024x512 Sunken Causeway stage
            return screen_to_world(-256, 8);
        }
        if(_shape == room_shape::sandstone_chasm || _shape == room_shape::ember_causeway || _shape == room_shape::cavern_gorge || _shape == room_shape::marsh_mist || _shape == room_shape::frost_span)
        {
            // West Medallion Terrace of the 1024x512 scrolling stages
            return screen_to_world(-224, -12);
        }
        if(_shape == room_shape::desert_boss || _shape == room_shape::cavern_boss || _shape == room_shape::marsh_boss || _shape == room_shape::frost_boss)
        {
            // South rim entrance of the octagonal Boss Ring facing the central medallion
            return screen_to_world(0, 96);
        }
        return screen_to_world(0, 8);
    }

    bn::fixed_point procedural_room::boss_spawn() const
    {
        if(is_generated(_shape)) return level::middle_spot();
        if(_shape == room_shape::forest_boss || _shape == room_shape::desert_boss || _shape == room_shape::cavern_boss || _shape == room_shape::marsh_boss || _shape == room_shape::frost_boss)
        {
            // Dead center of the inlaid boss medallion ring
            return screen_to_world(0, 0);
        }
        return bn::fixed_point(-16, -16);
    }

    bn::fixed_point procedural_room::chest_spot() const
    {
        if(is_generated(_shape)) return level::exit_spot();
        if(_shape == room_shape::forest_boss)
        {
            // North side of the stone ring inside the octagonal arena
            return screen_to_world(0, -110);
        }
        if(_shape == room_shape::desert_boss || _shape == room_shape::cavern_boss || _shape == room_shape::marsh_boss || _shape == room_shape::frost_boss)
        {
            // North terrace of the octagonal boss ring
            return screen_to_world(0, -96);
        }
        if(_shape == room_shape::sandstone_bridges)
        {
            // Carved sun medallion on the upper-left sunlit terrace
            return screen_to_world(-112, -148);
        }
        if(_shape == room_shape::sanctum_ring)
        {
            // North edge of the central obsidian altar
            return screen_to_world(0, -34);
        }
        if(_shape == room_shape::forest_ravine || _shape == room_shape::forest_river)
        {
            // Sunlit lower-right clearing across the twin bridges
            return screen_to_world(104, 118);
        }
        if(_shape == room_shape::forest_shrine)
        {
            // North apex of the carved limestone shrine diamond
            return screen_to_world(0, -78);
        }
        if(_shape == room_shape::forest_brook)
        {
            // Center of the Ruined Carved Limestone Island (between West Fork & East Bend bridges!)
            return screen_to_world(0, 0);
        }
        if(_shape == room_shape::forest_causeway)
        {
            // East Sanctuary Limestone Terrace (unlocked by raising the Sunken Causeway or smashing the north barricade!)
            return screen_to_world(160, 40);
        }
        if(_shape == room_shape::sandstone_chasm || _shape == room_shape::ember_causeway || _shape == room_shape::cavern_gorge || _shape == room_shape::marsh_mist || _shape == room_shape::frost_span)
        {
            // East Medallion Sanctuary Terrace across the chasm / lava / cavern / marsh channel
            return screen_to_world(160, 48);
        }
        // Forest Glade: north-center clearing between the two mossy gateways
        return screen_to_world(0, -76);
    }

    void procedural_room::fill_door_spots(bn::fixed_point out_doors[2], bool out_hflip[2]) const
    {
        if(is_generated(_shape))
        {
            // Either side of the far end; its eight neighbours are all floor.
            out_doors[0] = level::exit_spot() + bn::fixed_point(-28, 28);
            out_doors[1] = level::exit_spot() + bn::fixed_point(28, -28);
            out_hflip[0] = false;
            out_hflip[1] = true;
            return;
        }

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
        else if(_shape == room_shape::forest_ravine || _shape == room_shape::forest_river)
        {
            // Mossy Ravine / Riverbank Crossing: far SE sunlit clearing across the twin bridges
            gx0 = 27; gy0 = 19; hf0 = true;
            gx1 = 19; gy1 = 28; hf1 = false;
        }
        else if(_shape == room_shape::forest_shrine)
        {
            // Overgrown Shrine: NW & NE mossy ruin walls framing the north clearing
            gx0 = 9;  gy0 = 5; hf0 = false;
            gx1 = 22; gy1 = 5; hf1 = true;
        }

        else if(_shape == room_shape::forest_boss)
        {
            // Grove Ring (Act I Boss Zone): NW & NE octagonal stone walls
            gx0 = 9;  gy0 = 6; hf0 = false;
            gx1 = 22; gy1 = 6; hf1 = true;
        }
        else if(_shape == room_shape::desert_boss || _shape == room_shape::cavern_boss || _shape == room_shape::marsh_boss || _shape == room_shape::frost_boss)
        {
            // Octagonal Boss Ring: NW & NE chamfered outer exit doorways
            out_doors[0] = screen_to_world(-88, -80);
            out_doors[1] = screen_to_world(88, -80);
            out_hflip[0] = false;
            out_hflip[1] = true;
            return;
        }
        else if(_shape == room_shape::forest_brook)
        {
            // Brook Trail (1024x512): Twin exits in the far eastern sanctuary clearing (clear of east bridges!)
            out_doors[0] = screen_to_world(312, -56);
            out_doors[1] = screen_to_world(352, 8);
            out_hflip[0] = false;
            out_hflip[1] = true;
            return;
        }
        else if(_shape == room_shape::forest_causeway)
        {
            // Sunken Causeway (1024x512): Twin exits on the far East Sanctuary Island
            out_doors[0] = screen_to_world(288, -32);
            out_doors[1] = screen_to_world(312, 48);
            out_hflip[0] = false;
            out_hflip[1] = true;
            return;
        }
        else if(_shape == room_shape::sandstone_chasm || _shape == room_shape::ember_causeway || _shape == room_shape::cavern_gorge || _shape == room_shape::marsh_mist || _shape == room_shape::frost_span)
        {
            // Scrolling 1024x512 stages: Twin exits on the far East Sanctuary
            out_doors[0] = screen_to_world(288, -24);
            out_doors[1] = screen_to_world(312, 44);
            out_hflip[0] = false;
            out_hflip[1] = true;
            return;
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

    bn::fixed_point procedural_room::rune_switch_spot() const
    {
        if(_shape == room_shape::sandstone_chasm)
        {
            return screen_to_world(-88, -16);
        }
        if(_shape == room_shape::ember_causeway || _shape == room_shape::marsh_mist)
        {
            return screen_to_world(-148, 22);
        }
        if(_shape == room_shape::cavern_gorge || _shape == room_shape::frost_span)
        {
            return screen_to_world(-68, -28);
        }
        return screen_to_world(-116, 4);
    }

    bn::fixed_point procedural_room::barricade_spot() const
    {
        if(_shape == room_shape::sandstone_chasm || _shape == room_shape::cavern_gorge || _shape == room_shape::frost_span)
        {
            return screen_to_world(-112, 68);
        }
        if(_shape == room_shape::ember_causeway || _shape == room_shape::marsh_mist)
        {
            return screen_to_world(48, -56);
        }
        return screen_to_world(16, -42);
    }

    void procedural_room::activate_dynamic_bridge()
    {
        if(! _has_dyn_bridge || _dyn_bridge_active)
        {
            return;
        }
        _dyn_bridge_active = true;
        _dyn_bridge_anim = 24;
        for(bn::sprite_ptr& sp : _dyn_bridge_sprites)
        {
            sp.set_visible(true);
        }
    }

    // The middle of a boss arena is kept clear for the fight.
    bool procedural_room::near_boss(const bn::fixed_point& w, int distance) const
    {
        if(! is_boss_arena(_shape)) return false;
        bn::fixed_point d = w - boss_spawn();
        return bn::abs(d.x()) < distance && bn::abs(d.y()) < distance &&
               d.x() * d.x() + d.y() * d.y() < distance * distance;
    }

    int procedural_room::fill_prop_spots(bn::fixed_point* out_world, int max_count, unsigned seed) const
    {
        // Endless columns only stand where the camera never gets high enough to
        // show where they stop. For each 32 px strip of the room, how far down the
        // screen a base may be, going by the highest place the hero can get to
        // while that strip is in view.
        constexpr int strips = 34;
        int16_t lowest_base[strips];
        const bool endless = has_endless_columns(_shape);
        if(endless)
        {
            int16_t highest[strips];
            for(int16_t& h : highest) h = 1000;
            for(int wy = -320; wy < 320; wy += 16)
            {
                for(int wx = -320; wx < 320; wx += 16)
                {
                    // Water counts: a dash crosses it.
                    if(! can_stand(bn::fixed_point(wx, wy), true)) continue;
                    bn::fixed_point hero = project(bn::fixed_point(wx, wy), hero_lift);
                    int cx = bn::clamp(hero.x().integer(), -cam_max_x(), cam_max_x());
                    int cy = bn::clamp(hero.y().integer() - 16, -cam_max_y(), cam_max_y());
                    int16_t& h = highest[(cx + strips * 16) >> 5];
                    h = int16_t(bn::min(int(h), cy));
                }
            }
            for(int s = 0; s < strips; ++s)
            {
                // Half a screen, half a column and a little for the camera's lead: 5 strips.
                int top = 1000;
                for(int o = bn::max(s - 5, 0); o <= bn::min(s + 5, strips - 1); ++o) top = bn::min(top, int(highest[o]));
                lowest_base[s] = int16_t(top - 80 + endless_column_height - 5);
            }
        }
        auto top_hidden = [&](const bn::fixed_point& w)
        {
            if(! endless) return true;
            bn::fixed_point base = project(w, 0);
            int s = bn::clamp((base.x().integer() + strips * 16) >> 5, 0, strips - 1);
            return base.y() <= lowest_base[s];
        };

        // Unified passage-clearance validator: ensures a tree, column, spire, or
        // monolith stands on solid open floor and NEVER pinches a corridor, bridge
        // mouth, or doorway between walls or pits!
        auto is_passage_clear = [&](const bn::fixed_point& w, int min_spawn_dist) -> bool
        {
            if(! can_stand(w, false) || ! top_hidden(w))
            {
                return false;
            }
            // 1) Require an unobstructed 14px halo around the trunk/pillar base
            static constexpr int halo_dx[8] = { 1, -1, 0, 0, 1, -1, 1, -1 };
            static constexpr int halo_dy[8] = { 0, 0, 1, -1, 1, 1, -1, -1 };
            for(int h = 0; h < 8; ++h)
            {
                if(! can_stand(bn::fixed_point(w.x() + halo_dx[h] * 14, w.y() + halo_dy[h] * 14), false))
                {
                    return false;
                }
            }

            // 2) Reject narrow bottlenecks / bridge approaches on ALL 4 axes:
            //    if BOTH opposite sides along any axis hit a wall or pit within 38px,
            //    placing a solid column here would pinch the walkway!
            static constexpr int ax_x[4] = { 1, 0, 1,  1 };
            static constexpr int ax_y[4] = { 0, 1, 1, -1 };
            for(int a = 0; a < 4; ++a)
            {
                bool blocked_pos = false;
                bool blocked_neg = false;
                const int step_scale = (ax_x[a] != 0 && ax_y[a] != 0) ? 7 : 10;
                for(int s = 2; s <= 4; ++s)
                {
                    int ox = ax_x[a] * s * step_scale;
                    int oy = ax_y[a] * s * step_scale;
                    if(! can_stand(bn::fixed_point(w.x() + ox, w.y() + oy), false))
                    {
                        blocked_pos = true;
                    }
                    if(! can_stand(bn::fixed_point(w.x() - ox, w.y() - oy), false))
                    {
                        blocked_neg = true;
                    }
                }
                if(blocked_pos && blocked_neg)
                {
                    return false;
                }
            }

            // 3) Keep generous clearance around hero spawn AND never stand directly
            //    south of spawn (where a 192px column/tree shaft would block the hero!)
            bn::fixed_point sp = hero_spawn();
            bn::fixed sdx = w.x() - sp.x();
            bn::fixed sdy = w.y() - sp.y();
            if(sdx * sdx + sdy * sdy < min_spawn_dist * min_spawn_dist)
            {
                return false;
            }
            bn::fixed scr_dx = sdx - sdy;
            bn::fixed scr_dy = (sdx + sdy) / 2;
            if(scr_dx > -36 && scr_dx < 36 && scr_dy > 0 && scr_dy < 130)
            {
                return false;
            }

            return true;
        };

        if(_shape == room_shape::forest_boss || _shape == boss_arena(level_biome::forest))
        {
            // Wide open boss arena: zero internal obstacles for clean charge lanes!
            return 0;
        }
        if(is_generated(_shape))
        {
            bn::fixed_point spots[40];
            int count = 0, tried = 0;
            const int wanted = bn::min(max_count, is_boss_arena(_shape) ? 4 : 5);
            while(count < wanted)
            {
                int found = level::open_spots(spots, 40, seed, &tried);
                for(int i = 0; i < found && count < wanted; ++i)
                {
                    // Off the middle of the cell, so trees don't stand in rows.
                    bn::fixed_point w = spots[i] + bn::fixed_point(int((seed >> (i & 7)) % 13) - 6, int((seed >> (i & 3)) % 11) - 5);
                    bool good = is_passage_clear(w, 56) && ! near_boss(w, 100);
                    for(int j = 0; j < count && good; ++j)
                    {
                        bn::fixed_point d = w - out_world[j];
                        good = bn::abs(d.x()) + bn::abs(d.y()) > 110;
                    }
                    if(good) out_world[count++] = w;
                }
                // Few places suit an endless column, so look through the whole room.
                if(found < 40 || ! endless) break;
            }
            return count;
        }
        if(_shape == room_shape::desert_boss || _shape == room_shape::cavern_boss || _shape == room_shape::marsh_boss || _shape == room_shape::frost_boss)
        {
            // 4 colossal 192px corner landmarks framing the wide open central boss colosseum!
            static constexpr int corner_scr[4][2] = {
                { -136, -32 }, { 136, -32 }, { -136, 48 }, { 136, 48 },
            };
            int count = 0;
            for(int i = 0; i < 4 && count < max_count; ++i)
            {
                bn::fixed_point w = screen_to_world(corner_scr[i][0], corner_scr[i][1]);
                if(is_passage_clear(w, 48))
                {
                    out_world[count++] = w;
                }
            }
            return count;
        }
        if(_shape == room_shape::forest_causeway || _shape == room_shape::sandstone_chasm || _shape == room_shape::ember_causeway || _shape == room_shape::cavern_gorge || _shape == room_shape::marsh_mist || _shape == room_shape::frost_span)
        {
            // Terrace-framing landmark candidates kept well clear of spawn (-180,0),
            // the sightline directly south of spawn, bridge approaches, rune switch, and barricade!
            static constexpr int pillar_scr[][2] = {
                { -260, -14 }, { -268,  38 }, { -104, -50 },
                {  144, -44 }, {  228,  34 }, {  256, -16 },
                {  176,  58 },
            };
            constexpr int n_c = int(sizeof(pillar_scr) / sizeof(pillar_scr[0]));
            bn::fixed_point rsw = rune_switch_spot();
            bn::fixed_point bar = barricade_spot();
            int count = 0;
            int target = bn::min(max_count, 5);
            for(int i = 0; i < n_c && count < target; ++i)
            {
                bn::fixed_point w = screen_to_world(pillar_scr[i][0], pillar_scr[i][1]);
                if(! is_passage_clear(w, 58))
                {
                    continue;
                }
                // Keep clear of rune switch & barricade approaches
                bn::fixed rdx = w.x() - rsw.x(), rdy = w.y() - rsw.y();
                bn::fixed bdx = w.x() - bar.x(), bdy = w.y() - bar.y();
                if(rdx * rdx + rdy * rdy < 44 * 44 || bdx * bdx + bdy * bdy < 48 * 48)
                {
                    continue;
                }
                bool too_close = false;
                for(int j = 0; j < count; ++j)
                {
                    bn::fixed px = w.x() - out_world[j].x();
                    bn::fixed py = w.y() - out_world[j].y();
                    if(px * px + py * py < 74 * 74)
                    {
                        too_close = true;
                        break;
                    }
                }
                if(! too_close)
                {
                    out_world[count++] = w;
                }
            }
            return count;
        }
        int count = 0;

        // Biome-specific architectural anchor pools (32x32 grid, 16px per cell):
        // - Forest Glade: organic grove framing the clearing + 2-3 mid-ground cover trees
        //   offset from the central crossroad.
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

        static constexpr int forest_ravine_spots[][2] = {
            // Framing upper-left and lower-right sunlit plateaus (bridges & brook kept wide open!)
            { 6, 7 },   { 16, 6 },  { 5, 16 },  { 12, 13 },
            { 25, 22 }, { 20, 26 }, { 26, 26 }, { 22, 18 },
        };
        static constexpr int forest_shrine_spots[][2] = {
            // Wildflower grass ring flanking the central carved limestone diamond
            { 7, 15 },  { 24, 15 }, { 15, 6 },  { 16, 26 },
            { 9, 9 },   { 22, 9 },  { 9, 23 },  { 22, 23 },
        };
        static constexpr int forest_brook_spots[][2] = {
            // Keep both wooden bridges, the brook, and the carved limestone terrace wide open
            { 7, 17 },  { 11, 21 }, { 19, 22 }, { 12, 11 },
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
        else if(_shape == room_shape::forest_ravine || _shape == room_shape::forest_river)
        {
            candidates = forest_ravine_spots;
            n_cand = int(sizeof(forest_ravine_spots) / sizeof(forest_ravine_spots[0]));
        }
        else if(_shape == room_shape::forest_shrine)
        {
            candidates = forest_shrine_spots;
            n_cand = int(sizeof(forest_shrine_spots) / sizeof(forest_shrine_spots[0]));
        }
        else if(_shape == room_shape::forest_brook)
        {
            candidates = forest_brook_spots;
            n_cand = int(sizeof(forest_brook_spots) / sizeof(forest_brook_spots[0]));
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

            // Guarantee unobstructed passageways (no wall/pit bottlenecks or spawn crowding)
            if(! is_passage_clear(w, 56))
            {
                continue;
            }

            // Keep generous spacing between obstacles so player & Warden never get wedged
            bool too_close = false;
            for(int j = 0; j < count; ++j)
            {
                bn::fixed px = w.x() - out_world[j].x();
                bn::fixed py = w.y() - out_world[j].y();
                if(px * px + py * py < 74 * 74)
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

        static constexpr int forest_boss_dest[][2] = {
            // Four corner barrels tucked cleanly near the outer octagon corners
            { 6, 12 }, { 25, 12 }, { 6, 20 }, { 25, 20 },
        };

        const int (*candidates)[2] = forest_dest;
        int n_cand = int(sizeof(forest_dest) / sizeof(forest_dest[0]));
        if(_shape == room_shape::forest_boss)
        {
            candidates = forest_boss_dest;
            n_cand = int(sizeof(forest_boss_dest) / sizeof(forest_boss_dest[0]));
        }
        else if(_shape == room_shape::sandstone_bridges)
        {
            candidates = sandstone_dest;
            n_cand = int(sizeof(sandstone_dest) / sizeof(sandstone_dest[0]));
        }
        else if(_shape == room_shape::sanctum_ring)
        {
            candidates = sanctum_dest;
            n_cand = int(sizeof(sanctum_dest) / sizeof(sanctum_dest[0]));
        }

        bn::fixed_point level_spots[40];
        const bool generated = is_generated(_shape);
        if(generated)
        {
            n_cand = level::open_spots(level_spots, 40, seed);
            max_count = bn::min(max_count, 5);
        }

        unsigned rng = seed ^ 0xD357u;
        int start = generated || ! n_cand ? 0 : int(next_rng(rng) % 2u);

        for(int step = 0; step < n_cand && count < max_count; ++step)
        {
            int idx = (start + step) % n_cand;
            bn::fixed sx, sy;
            if(generated)
            {
                bn::fixed_point s = project(level_spots[idx], 0);
                sx = s.x() + int((seed >> (idx & 7)) % 17) - 8;
                sy = s.y() + int((seed >> (idx & 3)) % 9) - 4;
            }
            else
            {
                sx = (candidates[idx][0] - 16) * 16 + 8;
                sy = (candidates[idx][1] - 16) * 16 + 8;
            }

            // Require a walkable pad around the spot, sampled where the barrel
            // actually stands. (Sampling grid cells from the map's corner only
            // lines up on 512-wide maps; the 1024-wide stages are centred.)
            bool ok = true;
            for(int dy = -1; dy <= 1 && ok; ++dy)
            {
                for(int dx = -1; dx <= 1; ++dx)
                {
                    if(tile_at_screen(sx + dx * 8, sy + dy * 8) != room_tile::floor)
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

            bn::fixed_point w = screen_to_world(sx, sy);
            if(near_boss(w, 80))
            {
                continue;
            }

            // Clear of hero spawn and treasure chest
            bn::fixed dx = w.x() - spawn.x();
            bn::fixed dy = w.y() - spawn.y();
            if(dx * dx + dy * dy < 28 * 28)
            {
                continue;
            }
            bn::fixed_point ch = chest_spot();
            bn::fixed cdx = w.x() - ch.x();
            bn::fixed cdy = w.y() - ch.y();
            if(cdx * cdx + cdy * cdy < 36 * 36)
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
        if(is_generated(_shape)) return level::name(level_biome_of(_shape), level::layout());
        switch(_shape)
        {
        case room_shape::forest_clearing:   return "Sunlit Glade";
        case room_shape::forest_river:      return "Riverbank Crossing";
        case room_shape::forest_ravine:     return "Mossy Ravine";
        case room_shape::forest_shrine:     return "Overgrown Shrine";
        case room_shape::forest_brook:      return "Brook Trail";
        case room_shape::forest_causeway:   return "Sunken Causeway";
        case room_shape::forest_boss:       return "Grove Ring";
        case room_shape::sandstone_bridges: return "Twin Bridges";
        case room_shape::sandstone_chasm:   return "Sunspire Chasm";
        case room_shape::desert_boss:       return "Sunspire Ring";
        case room_shape::marsh_mist:        return "Mistwood Marsh";
        case room_shape::marsh_boss:        return "Bog Hollow";
        case room_shape::ember_causeway:    return "Ember Causeway";
        case room_shape::cavern_gorge:      return "Echoing Gorge";
        case room_shape::cavern_boss:       return "Crystal Abyss";
        case room_shape::frost_span:        return "Frostpeak Span";
        case room_shape::frost_boss:        return "Glacial Crown";
        case room_shape::sanctum_ring:      return "Sanctum Ring";
        default:                            return "Arena";
        }
    }

    bn::string_view procedural_room::shape_short_name(room_shape shape)
    {
        if(is_generated(shape)) return level::short_name(level_biome_of(shape), layout_of(shape));
        switch(shape)
        {
        case room_shape::forest_clearing:   return "Glade";
        case room_shape::forest_river:      return "River";
        case room_shape::forest_ravine:     return "Ravine";
        case room_shape::forest_shrine:     return "Shrine";
        case room_shape::forest_brook:      return "Brook";
        case room_shape::forest_causeway:   return "Causeway";
        case room_shape::forest_boss:       return "Boss";
        case room_shape::sandstone_bridges: return "Bridges";
        case room_shape::sandstone_chasm:   return "Chasm";
        case room_shape::desert_boss:       return "SunRing";
        case room_shape::marsh_mist:        return "Marsh";
        case room_shape::marsh_boss:        return "Hollow";
        case room_shape::ember_causeway:    return "Ember";
        case room_shape::cavern_gorge:      return "Gorge";
        case room_shape::cavern_boss:       return "Abyss";
        case room_shape::frost_span:        return "Frost";
        case room_shape::frost_boss:        return "Crown";
        case room_shape::sanctum_ring:      return "Sanctum";
        default:                            return "Arena";
        }
    }

    bn::string_view procedural_room::biome_short_name(int biome_idx)
    {
        switch(biome_idx % 3)
        {
        case 1:  return "Bridges";
        case 2:  return "Sanctum";
        default: return "Woods";
        }
    }

    int procedural_room::biome_for_shape(room_shape shape)
    {
        switch(level_biome_of(shape))
        {
        case level_biome::desert:   return 1;
        case level_biome::cavern:
        case level_biome::ember:    return 2;
        default:                    return 0;
        }
    }

    void procedural_room::reset()
    {
        _solids.clear();
        _overlay.clear();
        _fg_rails.clear();
        _dyn_bridge_sprites.clear();
        _has_dyn_bridge = false;
        _dyn_bridge_active = false;
        _dyn_bridge_anim = 0;
        _camera.reset();
        _ambient.stop();
        _weather_bg.reset();
        _fg_bg.reset();
        _under_hbe.reset();
        _under_bg.reset();
        _bg.reset();
    }

    void procedural_room::generate(room_shape shape, int /*biome_idx*/, unsigned seed, const bn::camera_ptr& camera)
    {
        if(is_generated(shape) || (_bg && is_generated(_shape)))
        {
            // A generated room's picture is one of a kind, so its video memory
            // is only given back on the next frame. Free the old room first.
            suspend_visuals();
            bn::core::update();
        }
        _shape = shape;
        _biome = biome_for_shape(shape);
        _solids.clear();
        _overlay.clear();
        _camera = camera;
        _has_dyn_bridge = (shape == room_shape::forest_causeway || shape == room_shape::sandstone_chasm || shape == room_shape::ember_causeway || shape == room_shape::cavern_gorge || shape == room_shape::marsh_mist || shape == room_shape::frost_span);
        _dyn_bridge_active = false;
        _dyn_bridge_anim = 0;
        if(shape == room_shape::forest_causeway)
        {
            _dyn_min_x = -46;
            _dyn_max_x = 30;
            _dyn_min_y = 24;
            _dyn_max_y = 56;
        }
        else if(shape == room_shape::sandstone_chasm)
        {
            _dyn_min_x = -46;
            _dyn_max_x = 30;
            _dyn_min_y = -8;
            _dyn_max_y = 24;
        }
        else if(shape == room_shape::ember_causeway || shape == room_shape::marsh_mist)
        {
            _dyn_min_x = -46;
            _dyn_max_x = 30;
            _dyn_min_y = 64;
            _dyn_max_y = 96;
        }
        else if(shape == room_shape::cavern_gorge || shape == room_shape::frost_span)
        {
            _dyn_min_x = -46;
            _dyn_max_x = 30;
            _dyn_min_y = -32;
            _dyn_max_y = 0;
        }

        if(is_generated(shape))
        {
            level::generate(level_biome_of(shape), layout_of(shape), seed);
        }

        resume_visuals(camera);
        check_spots();
    }

    void procedural_room::suspend_visuals()
    {
        _overlay.clear();
        _fg_rails.clear();
        _dyn_bridge_sprites.clear();
        _ambient.stop();
        _weather_bg.reset();
        _fg_bg.reset();
        _under_hbe.reset();
        _under_bg.reset();
        _bg.reset();
    }

    void procedural_room::resume_visuals(const bn::camera_ptr& camera)
    {
        // Free previous BGs before allocating the new ones to avoid VRAM spikes.
        suspend_visuals();
        switch(_shape)
        {
        case room_shape::sandstone_bridges:
            _bg = bn::regular_bg_items::arena_sandstone.create_bg(0, 0);
            _weather_bg = bn::regular_bg_items::weather_sandstone.create_bg(0, 0);
            break;
        case room_shape::sandstone_chasm:
            _bg = bn::regular_bg_items::arena_sandstone_chasm.create_bg(0, 0);
            _weather_bg = bn::regular_bg_items::weather_sandstone.create_bg(0, 0);
            {
                static constexpr int slab_pos[2][2] = { { -32, 0 }, { 0, 16 } };
                for(const auto& sl : slab_pos)
                {
                    bn::optional<bn::sprite_ptr> sp =
                        bn::sprite_items::causeway_slab.create_sprite_optional(sl[0], sl[1] + (_dyn_bridge_active ? 0 : 12));
                    if(sp)
                    {
                        sp->set_camera(camera);
                        sp->set_bg_priority(3);
                        sp->set_z_order(32000);
                        sp->set_visible(_dyn_bridge_active);
                        _dyn_bridge_sprites.push_back(bn::move(*sp));
                    }
                }
            }
            break;
        case room_shape::ember_causeway:
            _bg = bn::regular_bg_items::arena_ember_causeway.create_bg(0, 0);
            _under_bg = bn::regular_bg_items::arena_ember_lava.create_bg(0, 0);
            _under_bg->set_camera(camera);
            _under_bg->set_priority(3);
            _under_bg->set_z_order(10);
            _under_hbe_deltas.fill(0);
            _under_hbe = bn::regular_bg_position_hbe_ptr::create_horizontal_optional(*_under_bg, _under_hbe_deltas);
            _weather_bg = bn::regular_bg_items::weather_sanctum.create_bg(0, 0);
            {
                static constexpr int slab_pos[2][2] = { { -96, 32 }, { -64, 48 } };
                for(const auto& sl : slab_pos)
                {
                    bn::optional<bn::sprite_ptr> sp =
                        bn::sprite_items::causeway_slab.create_sprite_optional(sl[0], sl[1] + (_dyn_bridge_active ? 0 : 12));
                    if(sp)
                    {
                        sp->set_camera(camera);
                        sp->set_bg_priority(3);
                        sp->set_z_order(32000);
                        sp->set_visible(_dyn_bridge_active);
                        _dyn_bridge_sprites.push_back(bn::move(*sp));
                    }
                }
            }
            break;
        case room_shape::cavern_gorge:
            _bg = bn::regular_bg_items::arena_cavern_gorge.create_bg(0, 0);
            _under_bg = bn::regular_bg_items::arena_cavern_water.create_bg(0, 0);
            _under_bg->set_camera(camera);
            _under_bg->set_priority(3);
            _under_bg->set_z_order(10);
            _under_hbe_deltas.fill(0);
            _under_hbe = bn::regular_bg_position_hbe_ptr::create_horizontal_optional(*_under_bg, _under_hbe_deltas);
            _weather_bg = bn::regular_bg_items::weather_cavern.create_bg(0, 0);
            {
                static constexpr int slab_pos[2][2] = { { 0, -16 }, { 32, 0 } };
                for(const auto& sl : slab_pos)
                {
                    bn::optional<bn::sprite_ptr> sp =
                        bn::sprite_items::causeway_slab.create_sprite_optional(sl[0], sl[1] + (_dyn_bridge_active ? 0 : 12));
                    if(sp)
                    {
                        sp->set_camera(camera);
                        sp->set_bg_priority(3);
                        sp->set_z_order(32000);
                        sp->set_visible(_dyn_bridge_active);
                        _dyn_bridge_sprites.push_back(bn::move(*sp));
                    }
                }
            }
            break;
        case room_shape::desert_boss:
            _bg = bn::regular_bg_items::arena_desert_boss.create_bg(0, 0);
            _weather_bg = bn::regular_bg_items::weather_sandstone.create_bg(0, 0);
            break;
        case room_shape::cavern_boss:
            _bg = bn::regular_bg_items::arena_cavern_boss.create_bg(0, 0);
            _under_bg = bn::regular_bg_items::arena_cavern_water.create_bg(0, 0);
            _under_bg->set_camera(camera);
            _under_bg->set_priority(3);
            _under_bg->set_z_order(10);
            _under_hbe_deltas.fill(0);
            _under_hbe = bn::regular_bg_position_hbe_ptr::create_horizontal_optional(*_under_bg, _under_hbe_deltas);
            _weather_bg = bn::regular_bg_items::weather_cavern.create_bg(0, 0);
            break;
        case room_shape::marsh_mist:
            _bg = bn::regular_bg_items::arena_marsh_mist.create_bg(0, 0);
            _under_bg = bn::regular_bg_items::arena_marsh_water.create_bg(0, 0);
            _under_bg->set_camera(camera);
            _under_bg->set_priority(3);
            _under_bg->set_z_order(10);
            _under_hbe_deltas.fill(0);
            _under_hbe = bn::regular_bg_position_hbe_ptr::create_horizontal_optional(*_under_bg, _under_hbe_deltas);
            _weather_bg = bn::regular_bg_items::weather_marsh.create_bg(0, 0);
            {
                static constexpr int slab_pos[2][2] = { { -96, 32 }, { -64, 48 } };
                for(const auto& sl : slab_pos)
                {
                    bn::optional<bn::sprite_ptr> sp =
                        bn::sprite_items::causeway_slab.create_sprite_optional(sl[0], sl[1] + (_dyn_bridge_active ? 0 : 12));
                    if(sp)
                    {
                        sp->set_camera(camera);
                        sp->set_bg_priority(3);
                        sp->set_z_order(32000);
                        sp->set_visible(_dyn_bridge_active);
                        _dyn_bridge_sprites.push_back(bn::move(*sp));
                    }
                }
            }
            break;
        case room_shape::marsh_boss:
            _bg = bn::regular_bg_items::arena_marsh_boss.create_bg(0, 0);
            _under_bg = bn::regular_bg_items::arena_marsh_water.create_bg(0, 0);
            _under_bg->set_camera(camera);
            _under_bg->set_priority(3);
            _under_bg->set_z_order(10);
            _under_hbe_deltas.fill(0);
            _under_hbe = bn::regular_bg_position_hbe_ptr::create_horizontal_optional(*_under_bg, _under_hbe_deltas);
            _weather_bg = bn::regular_bg_items::weather_marsh.create_bg(0, 0);
            break;
        case room_shape::frost_span:
            _bg = bn::regular_bg_items::arena_frost_span.create_bg(0, 0);
            _under_bg = bn::regular_bg_items::arena_frost_chasm.create_bg(0, 0);
            _under_bg->set_camera(camera);
            _under_bg->set_priority(3);
            _under_bg->set_z_order(10);
            _under_hbe_deltas.fill(0);
            _under_hbe = bn::regular_bg_position_hbe_ptr::create_horizontal_optional(*_under_bg, _under_hbe_deltas);
            _weather_bg = bn::regular_bg_items::weather_frost.create_bg(0, 0);
            {
                static constexpr int slab_pos[2][2] = { { 0, -16 }, { 32, 0 } };
                for(const auto& sl : slab_pos)
                {
                    bn::optional<bn::sprite_ptr> sp =
                        bn::sprite_items::causeway_slab.create_sprite_optional(sl[0], sl[1] + (_dyn_bridge_active ? 0 : 12));
                    if(sp)
                    {
                        sp->set_camera(camera);
                        sp->set_bg_priority(3);
                        sp->set_z_order(32000);
                        sp->set_visible(_dyn_bridge_active);
                        _dyn_bridge_sprites.push_back(bn::move(*sp));
                    }
                }
            }
            break;
        case room_shape::frost_boss:
            _bg = bn::regular_bg_items::arena_frost_boss.create_bg(0, 0);
            _under_bg = bn::regular_bg_items::arena_frost_chasm.create_bg(0, 0);
            _under_bg->set_camera(camera);
            _under_bg->set_priority(3);
            _under_bg->set_z_order(10);
            _under_hbe_deltas.fill(0);
            _under_hbe = bn::regular_bg_position_hbe_ptr::create_horizontal_optional(*_under_bg, _under_hbe_deltas);
            _weather_bg = bn::regular_bg_items::weather_frost.create_bg(0, 0);
            break;
        case room_shape::sanctum_ring:
            _bg = bn::regular_bg_items::arena_sanctum.create_bg(0, 0);
            _weather_bg = bn::regular_bg_items::weather_sanctum.create_bg(0, 0);
            break;
        case room_shape::forest_river:
            _bg = bn::regular_bg_items::arena_forest_river.create_bg(0, 0);
            break;
        case room_shape::forest_ravine:
            _bg = bn::regular_bg_items::arena_forest_ravine.create_bg(0, 0);
            break;
        case room_shape::forest_shrine:
            _bg = bn::regular_bg_items::arena_forest_shrine.create_bg(0, 0);
            break;
        case room_shape::forest_brook:
            _bg = bn::regular_bg_items::arena_forest_brook.create_bg(0, 0);
            _under_bg = bn::regular_bg_items::arena_forest_water.create_bg(0, 0);
            _under_bg->set_camera(camera);
            _under_bg->set_priority(3);
            _under_bg->set_z_order(10);
            _under_hbe_deltas.fill(0);
            _under_hbe = bn::regular_bg_position_hbe_ptr::create_horizontal_optional(*_under_bg, _under_hbe_deltas);
            {
                // Z-sorted foreground wooden bridge handrail sprites for ALL 3 bridges
                // (hflip=false for SW-NE '/' bridges, hflip=true for SE-NW '\' bridges!)
                struct rail_def { int x; int y; bool hflip; };
                static constexpr rail_def rail_pos[6] = {
                    { 203, -19, false }, { 171, -3, false },
                    { -203, 13, true },  { 299, 29, false },
                    { -171, 29, true },  { 267, 45, false },
                };
                for(const auto& rp : rail_pos)
                {
                    bn::optional<bn::sprite_ptr> sp =
                        bn::sprite_items::bridge_rail.create_sprite_optional(rp.x, rp.y);
                    if(sp)
                    {
                        sp->set_camera(camera);
                        sp->set_bg_priority(3);
                        sp->set_horizontal_flip(rp.hflip);
                        sp->set_z_order(depth_z(screen_to_world(rp.x, rp.y + 12)));
                        _fg_rails.push_back(bn::move(*sp));
                    }
                }
            }
            break;
        case room_shape::forest_causeway:
            _bg = bn::regular_bg_items::arena_forest_causeway.create_bg(0, 0);
            _under_bg = bn::regular_bg_items::arena_forest_water.create_bg(0, 0);
            _under_bg->set_camera(camera);
            _under_bg->set_priority(3);
            _under_bg->set_z_order(10);
            _under_hbe_deltas.fill(0);
            _under_hbe = bn::regular_bg_position_hbe_ptr::create_horizontal_optional(*_under_bg, _under_hbe_deltas);
            {
                static constexpr int rail_pos[2][2] = { { 21, -35 }, { 53, -19 } };
                for(const auto& rp : rail_pos)
                {
                    bn::optional<bn::sprite_ptr> sp =
                        bn::sprite_items::bridge_rail.create_sprite_optional(rp[0], rp[1]);
                    if(sp)
                    {
                        sp->set_camera(camera);
                        sp->set_bg_priority(3);
                        sp->set_horizontal_flip(true);
                        sp->set_z_order(depth_z(screen_to_world(rp[0], rp[1] + 12)));
                        _fg_rails.push_back(bn::move(*sp));
                    }
                }
                static constexpr int slab_pos[2][2] = { { -64, 16 }, { -32, 32 } };
                for(const auto& sl : slab_pos)
                {
                    bn::optional<bn::sprite_ptr> sp =
                        bn::sprite_items::causeway_slab.create_sprite_optional(sl[0], sl[1] + (_dyn_bridge_active ? 0 : 12));
                    if(sp)
                    {
                        sp->set_camera(camera);
                        sp->set_bg_priority(3);
                        sp->set_z_order(32000);
                        sp->set_visible(_dyn_bridge_active);
                        _dyn_bridge_sprites.push_back(bn::move(*sp));
                    }
                }
            }
            break;
        case room_shape::forest_boss:
            _bg = bn::regular_bg_items::arena_forest_boss.create_bg(0, 0);
            _fg_bg = bn::regular_bg_items::arena_forest_boss_fg.create_bg_optional(0, 128);
            if(_fg_bg)
            {
                _fg_bg->set_priority(2);
                _fg_bg->set_camera(camera);
            }
            break;
        default:
            if(is_generated(_shape))
            {
                _bg = level::create_bg();
                level_biome biome = level_biome_of(_shape);
                if(biome != level_biome::desert)        // its chasms are part of the picture
                {
                    const bn::regular_bg_item& water =
                        biome == level_biome::marsh  ? bn::regular_bg_items::arena_marsh_water :
                        biome == level_biome::cavern ? bn::regular_bg_items::arena_cavern_water :
                        biome == level_biome::frost  ? bn::regular_bg_items::arena_frost_chasm :
                        biome == level_biome::ember  ? bn::regular_bg_items::arena_ember_lava :
                                                       bn::regular_bg_items::arena_forest_water;
                    _under_bg = water.create_bg(0, 0);
                    _under_bg->set_camera(camera);
                    _under_bg->set_priority(3);
                    _under_bg->set_z_order(10);
                    _under_hbe_deltas.fill(0);
                    _under_hbe = bn::regular_bg_position_hbe_ptr::create_horizontal_optional(*_under_bg, _under_hbe_deltas);
                }
                if(biome != level_biome::forest)
                {
                    const bn::regular_bg_item& weather =
                        biome == level_biome::marsh  ? bn::regular_bg_items::weather_marsh :
                        biome == level_biome::desert ? bn::regular_bg_items::weather_sandstone :
                        biome == level_biome::cavern ? bn::regular_bg_items::weather_cavern :
                        biome == level_biome::frost  ? bn::regular_bg_items::weather_frost :
                                                       bn::regular_bg_items::weather_sanctum;
                    _weather_bg = weather.create_bg(0, 0);
                }
                // The near handrail of each bridge is a sprite, so the hero walks behind it.
                for(int c = 0; level::wooden_bridges() && c < level::size * level::size && ! _fg_rails.full(); ++c)
                {
                    int u = c % level::size, v = c / level::size;
                    level_cell cell = level::at(u, v);
                    if(cell != level_cell::bridge_u && cell != level_cell::bridge_v) continue;
                    bool along_u = cell == level_cell::bridge_u;
                    int x = (u - v) * 32 + (along_u ? -11 : 11);
                    int y = (u + v - level::size) * 16 + 13;
                    bn::optional<bn::sprite_ptr> rail = bn::sprite_items::bridge_rail.create_sprite_optional(x, y);
                    if(! rail) break;
                    rail->set_camera(camera);
                    rail->set_bg_priority(3);
                    rail->set_horizontal_flip(along_u);
                    rail->set_z_order(depth_z(screen_to_world(x, y + 12)));
                    _fg_rails.push_back(bn::move(*rail));
                }
                break;
            }
            _bg = bn::regular_bg_items::arena.create_bg(0, 0);
            break;
        }
        _bg->set_priority(3);
        _bg->set_camera(camera);
        if(_under_bg)
        {
            _under_bg->put_below();
        }

        // Overhead hardware-blended atmospheric weather haze on BG priority 2
        // (floats OVER world sprites/arena at priority 3, while staying BEHIND HUD/text at priority 1!)
        if(_weather_bg)
        {
            _weather_bg->set_priority(2);
            _weather_bg->set_blending_enabled(true);
        }

        static constexpr ambient_kind kinds[int(level_biome::count)] = {
            ambient_kind::forest, ambient_kind::marsh, ambient_kind::desert,
            ambient_kind::cavern, ambient_kind::frost, ambient_kind::sanctum,
        };
        _ambient.start(kinds[int(level_biome_of(_shape))]);
    }

    void procedural_room::check_spots() const
    {
        room_probe.shape = int(_shape);
        ++room_probe.rooms_checked;
        room_probe.bad_spots = 0;
        room_probe.bad_solids = 0;
        room_probe.solids = 0;

        bn::fixed_point spots[4] = { hero_spawn(), chest_spot() };
        bool hflip[2];
        fill_door_spots(spots + 2, hflip);

        for(int s = 0; s < 4; ++s)
        {
            const bn::fixed_point& p = spots[s];
            bool ok = false;

            if(s < 2)
            {
                // Spawn and chest: the spot and a hero's width around it are floor.
                constexpr int r = 4;
                ok = can_stand(p, false) && can_stand(p + bn::fixed_point(r, 0), false) &&
                     can_stand(p - bn::fixed_point(r, 0), false) && can_stand(p + bn::fixed_point(0, r), false) &&
                     can_stand(p - bn::fixed_point(0, r), false);
            }
            else
            {
                // Doors stand in walls; the hero must get within reach (46) of them.
                for(int d = 0; d <= 32 && ! ok; d += 8)
                {
                    for(int dir = 0; dir < 8 && ! ok; ++dir)
                    {
                        constexpr int dx[] = { 1, 1, 0, -1, -1, -1, 0, 1 };
                        constexpr int dy[] = { 0, 1, 1, 1, 0, -1, -1, -1 };
                        ok = can_stand(p + bn::fixed_point(dx[dir] * d, dy[dir] * d), false);
                    }
                }
            }

            if(! ok)
            {
                ++room_probe.bad_spots;
                room_probe.bad_x = p.x().round_integer();
                room_probe.bad_y = p.y().round_integer();
            }
        }
    }

    void procedural_room::update_weather(const bn::fixed_point& cam_pos, int tick)
    {
        level::update();
        update_overlay(cam_pos);
        if(_dyn_bridge_anim > 0 && _dyn_bridge_sprites.size() == 2)
        {
            --_dyn_bridge_anim;
            int dy = _dyn_bridge_anim / 2;
            int jitter = (_dyn_bridge_anim > 0) ? ((_dyn_bridge_anim & 2) ? 1 : -1) : 0;
            int bx0 = (_shape == room_shape::sandstone_chasm) ? -32 : ((_shape == room_shape::ember_causeway || _shape == room_shape::marsh_mist) ? -96 : ((_shape == room_shape::cavern_gorge || _shape == room_shape::frost_span) ? 0   : -64));
            int by0 = (_shape == room_shape::sandstone_chasm) ? 0   : ((_shape == room_shape::ember_causeway || _shape == room_shape::marsh_mist) ? 32  : ((_shape == room_shape::cavern_gorge || _shape == room_shape::frost_span) ? -16 : 16));
            int bx1 = (_shape == room_shape::sandstone_chasm) ? 0   : ((_shape == room_shape::ember_causeway || _shape == room_shape::marsh_mist) ? -64 : ((_shape == room_shape::cavern_gorge || _shape == room_shape::frost_span) ? 32  : -32));
            int by1 = (_shape == room_shape::sandstone_chasm) ? 16  : ((_shape == room_shape::ember_causeway || _shape == room_shape::marsh_mist) ? 48  : ((_shape == room_shape::cavern_gorge || _shape == room_shape::frost_span) ? 0   : 32));
            _dyn_bridge_sprites[0].set_position(bx0 + jitter, by0 + dy);
            _dyn_bridge_sprites[1].set_position(bx1 - jitter, by1 + dy);
        }
        if(_under_bg)
        {
            // Diagonal liquid current drift along the NE -> SW river / lava channel
            const bool is_lava = level_biome_of(_shape) == level_biome::ember;
            bn::fixed lx = -bn::fixed(tick) * (is_lava ? bn::fixed(0.16) : bn::fixed(0.24));
            bn::fixed ly =  bn::fixed(tick) * (is_lava ? bn::fixed(0.08) : bn::fixed(0.12));
            _under_bg->set_position(lx, ly);
            const int ripple_every = pace::ripple_every();
            if(_under_hbe && ripple_every && tick % ripple_every == 0)
            {
                // Per-scanline GBA HBlank sine-wave displacement (gentle stream ripple vs heavier molten wave)
                const bn::fixed amp = is_lava ? bn::fixed(2.25) : bn::fixed(1.6);
                const int freq = is_lava ? 7 : 9;
                static BN_DATA_EWRAM_BSS bn::fixed wave[360];   // one turn, worked out once per liquid
                static bn::fixed wave_amp = 0;
                if(wave_amp != amp)
                {
                    wave_amp = amp;
                    for(int i = 0; i < 360; ++i) wave[i] = bn::degrees_lut_sin(i) * amp;
                }
                int a = (tick * (is_lava ? 3 : 4)) % 360;
                for(bn::fixed& delta : _under_hbe_deltas)
                {
                    delta = wave[a];
                    a += freq;
                    if(a >= 360) a -= 360;
                }
                _under_hbe->reload_deltas_ref();
            }
        }
        if(_fg_bg)
        {
            // Keep 512x256 southern-wall foreground BG from wrapping into the north half
            _fg_bg->set_visible(cam_pos.y() > 16);
        }

        if(! _weather_bg)
        {
            // Forest rooms have no haze layer, but their leaves and motes still move.
            _ambient.update(cam_pos, tick);
            return;
        }
        // 1.15x foreground parallax + biome-specific wind / blizzard / rolling mist drift
        bn::fixed wx = -cam_pos.x() * bn::fixed(1.15);
        bn::fixed wy = -cam_pos.y() * bn::fixed(1.15);
        const level_biome act = level_biome_of(_shape);
        if(act == level_biome::frost)
        {
            // Frostpeak: driving diagonal alpine snow blizzard
            wx -= bn::fixed(tick) * bn::fixed(1.65);
            wy += bn::fixed(tick) * bn::fixed(0.78);
        }
        else if(act == level_biome::marsh)
        {
            // Sunken Marsh: slow, eerie rolling bog mist drifting across the water
            wx += bn::fixed(tick) * bn::fixed(0.24);
            wy -= bn::fixed(tick) * bn::fixed(0.05);
        }
        else if(act == level_biome::cavern)
        {
            // Subterranean Cavern: faint slow subterranean damp mist drift
            wx += bn::fixed(tick) * bn::fixed(0.11);
            wy += bn::fixed(tick) * bn::fixed(0.04);
        }
        else if(_biome == 1)
        {
            // Sandstone: brisk diagonal golden sand-haze wind
            wx -= bn::fixed(tick) * bn::fixed(0.45);
            wy += bn::fixed(tick) * bn::fixed(0.22);
        }
        else if(_biome == 2)
        {
            // Sanctum: slow rising volcanic smoke & ember drift
            wx += bn::fixed(tick) * bn::fixed(0.14);
            wy -= bn::fixed(tick) * bn::fixed(0.32);
        }
        else
        {
            // Whispering Woods: gentle sunlit canopy & woodland mist drift
            wx -= bn::fixed(tick) * bn::fixed(0.16);
            wy -= bn::fixed(tick) * bn::fixed(0.08);
        }
        bn::fixed_point sway = _ambient.sway(tick);
        _weather_bg->set_position((wx + sway.x()).round_integer(), (wy + sway.y()).round_integer());
        _ambient.update(cam_pos, tick);
    }
}
