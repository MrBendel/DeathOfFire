#include "dof_room_gen.h"

#include "bn_memory.h"
#include "bn_regular_bg_item.h"
#include "bn_regular_bg_map_cell_info.h"

#include "bn_bg_palette_items_room_palettes.h"
#include "bn_regular_bg_tiles_items_room_tiles.h"

#include "dof_iso.h"

namespace dof
{

namespace
{
    // Metatile indices matching tools/make_room_tileset.py
    constexpr int mt_void = 0;
    constexpr int mt_floor_clean = 1;
    constexpr int mt_floor_cracked = 2;
    constexpr int mt_floor_mossy = 3;
    constexpr int mt_floor_rune = 4;
    constexpr int mt_wall_top = 5;
    constexpr int mt_wall_front = 6;
    constexpr int mt_pit_a = 7;
    constexpr int mt_pit_b = 8;
    constexpr int mt_pit_ledge = 9;
    constexpr int mt_bridge = 10;
    constexpr int mt_floor_shadow = 11;

    inline bool is_walkable_tile(room_tile t)
    {
        return t == room_tile::floor || t == room_tile::bridge;
    }
}

procedural_room::procedural_room() :
    _storage(bn::make_unique<map_storage>()),
    _map_item(_storage->cells[0], bn::size(cells_w, cells_h))
{
    bn::memory::clear(_storage->cells);
    _clear_tiles(room_tile::void_tile);
}

void procedural_room::_clear_tiles(room_tile t)
{
    for(int y = 0; y < meta_h; ++y)
    {
        for(int x = 0; x < meta_w; ++x)
        {
            _storage->tiles[y][x] = static_cast<uint8_t>(t);
        }
    }
}

void procedural_room::_fill_rect(int x0, int y0, int x1, int y1, room_tile t)
{
    if(x0 < 0) x0 = 0;
    if(y0 < 0) y0 = 0;
    if(x1 >= meta_w) x1 = meta_w - 1;
    if(y1 >= meta_h) y1 = meta_h - 1;
    for(int y = y0; y <= y1; ++y)
    {
        for(int x = x0; x <= x1; ++x)
        {
            _storage->tiles[y][x] = static_cast<uint8_t>(t);
        }
    }
}

void procedural_room::_add_border_walls()
{
    // Any void tile adjacent (8-way) to floor/bridge/pit becomes a solid masonry wall
    for(int y = 0; y < meta_h; ++y)
    {
        for(int x = 0; x < meta_w; ++x)
        {
            if(_storage->tiles[y][x] != static_cast<uint8_t>(room_tile::void_tile))
            {
                continue;
            }
            bool touches = false;
            for(int dy = -1; dy <= 1 && !touches; ++dy)
            {
                for(int dx = -1; dx <= 1 && !touches; ++dx)
                {
                    int nx = x + dx;
                    int ny = y + dy;
                    if(nx >= 0 && nx < meta_w && ny >= 0 && ny < meta_h)
                    {
                        uint8_t nt = _storage->tiles[ny][nx];
                        if(nt == static_cast<uint8_t>(room_tile::floor) ||
                           nt == static_cast<uint8_t>(room_tile::bridge) ||
                           nt == static_cast<uint8_t>(room_tile::pit))
                        {
                            touches = true;
                        }
                    }
                }
            }
            if(touches)
            {
                _storage->tiles[y][x] = static_cast<uint8_t>(room_tile::wall);
            }
        }
    }
}

void procedural_room::_stamp_metatile(int mx, int my, int metatile_idx, int palette_id)
{
    int base_tile = metatile_idx * 4;
    int cx = mx * 2;
    int cy = my * 2;

    for(int sy = 0; sy < 2; ++sy)
    {
        for(int sx = 0; sx < 2; ++sx)
        {
            bn::regular_bg_map_cell& cell = _storage->cells[_map_item.cell_index(cx + sx, cy + sy)];
            bn::regular_bg_map_cell_info info(cell);
            info.set_tile_index(base_tile + sy * 2 + sx);
            info.set_palette_id(palette_id);
            info.set_horizontal_flip(false);
            info.set_vertical_flip(false);
            cell = info.cell();
        }
    }
}

void procedural_room::_bake_cells(unsigned seed)
{
    int pal = _biome % 3;
    for(int my = 0; my < meta_h; ++my)
    {
        for(int mx = 0; mx < meta_w; ++mx)
        {
            room_tile cur = static_cast<room_tile>(_storage->tiles[my][mx]);
            room_tile north = (my > 0) ? static_cast<room_tile>(_storage->tiles[my - 1][mx]) : room_tile::void_tile;
            room_tile south = (my + 1 < meta_h) ? static_cast<room_tile>(_storage->tiles[my + 1][mx]) : room_tile::void_tile;

            int mt = mt_void;
            if(cur == room_tile::wall)
            {
                mt = (is_walkable_tile(south) || south == room_tile::pit) ? mt_wall_front : mt_wall_top;
            }
            else if(cur == room_tile::pit)
            {
                if(is_walkable_tile(north) || north == room_tile::wall)
                {
                    mt = mt_pit_ledge;
                }
                else
                {
                    mt = (((mx + my) & 1) == 0) ? mt_pit_a : mt_pit_b;
                }
            }
            else if(cur == room_tile::bridge)
            {
                mt = mt_bridge;
            }
            else if(cur == room_tile::floor)
            {
                if(north == room_tile::wall)
                {
                    mt = mt_floor_shadow;
                }
                else if(mx >= 15 && mx <= 16 && my >= 15 && my <= 16)
                {
                    mt = mt_floor_rune;
                }
                else
                {
                    unsigned h = (unsigned(mx * 73 + my * 151) ^ (unsigned(mx * my * 19) + seed)) % 11;
                    if(h == 0 || h == 1)
                    {
                        mt = mt_floor_mossy;
                    }
                    else if(h == 2 || h == 3)
                    {
                        mt = mt_floor_cracked;
                    }
                    else
                    {
                        mt = mt_floor_clean;
                    }
                }
            }

            _stamp_metatile(mx, my, mt, pal);
        }
    }
}

void procedural_room::generate(room_shape shape, int biome_idx, unsigned seed, const bn::camera_ptr& camera)
{
    _shape = shape;
    _biome = biome_idx % 3;
    _clear_tiles(room_tile::void_tile);

    switch(_shape)
    {
    case room_shape::courtyard:
        // Massive wide octagonal courtyard spanning almost the entire 512x512 map!
        _fill_rect(3, 5, 28, 26, room_tile::floor);
        _fill_rect(6, 3, 25, 28, room_tile::floor);
        // Subtle corner pits for visual drama & dash shortcuts
        _fill_rect(3, 5, 5, 7, room_tile::pit);
        _fill_rect(26, 5, 28, 7, room_tile::pit);
        _fill_rect(3, 24, 5, 26, room_tile::pit);
        _fill_rect(26, 24, 28, 26, room_tile::pit);
        break;

    case room_shape::twin_bridges:
        // Two huge east & west arenas separated by a glowing 4-tile chasm + 2 wide stone bridges!
        _fill_rect(2, 4, 13, 27, room_tile::floor);
        _fill_rect(18, 4, 29, 27, room_tile::floor);
        _fill_rect(14, 4, 17, 27, room_tile::pit);
        // Wide north & south bridges (walkable) — and players can dash across the pit anywhere!
        _fill_rect(14, 9, 17, 11, room_tile::bridge);
        _fill_rect(14, 20, 17, 22, room_tile::bridge);
        break;

    case room_shape::cruciform:
        // Classic Hades cross-shaped temple with 4 deep flanking wings
        _fill_rect(9, 3, 22, 28, room_tile::floor);
        _fill_rect(2, 9, 29, 22, room_tile::floor);
        // Small glowing corner moats tucked in the cross notches
        _fill_rect(5, 5, 8, 8, room_tile::pit);
        _fill_rect(23, 5, 26, 8, room_tile::pit);
        _fill_rect(5, 23, 8, 26, room_tile::pit);
        _fill_rect(23, 23, 26, 26, room_tile::pit);
        break;

    case room_shape::ring_sanctum:
        // Wide kiting ring around a dramatic central chasm + rune island + 4 cardinal bridges!
        _fill_rect(3, 4, 28, 27, room_tile::floor);
        _fill_rect(10, 10, 21, 21, room_tile::pit);
        _fill_rect(14, 14, 17, 17, room_tile::floor);  // central island
        _fill_rect(15, 10, 16, 13, room_tile::bridge);
        _fill_rect(15, 18, 16, 21, room_tile::bridge);
        _fill_rect(10, 15, 13, 16, room_tile::bridge);
        _fill_rect(18, 15, 21, 16, room_tile::bridge);
        break;

    case room_shape::l_terrace:
    default:
        // Asymmetric grand L-terrace with sunken NE magma/river cove + flanking bridge!
        _fill_rect(2, 3, 17, 27, room_tile::floor);
        _fill_rect(2, 15, 29, 27, room_tile::floor);
        _fill_rect(18, 4, 28, 14, room_tile::pit);
        _fill_rect(21, 6, 26, 11, room_tile::floor);   // flanking island in the chasm!
        _fill_rect(18, 8, 20, 9, room_tile::bridge);
        _fill_rect(23, 12, 24, 14, room_tile::bridge);
        break;
    }

    _add_border_walls();
    _bake_cells(seed);

    if(!_bg)
    {
        bn::regular_bg_item item(
            bn::regular_bg_tiles_items::room_tiles,
            bn::bg_palette_items::room_palettes,
            _map_item);
        _bg = item.create_bg(0, 0);
        _bg->set_camera(camera);
        _bg->set_priority(3);
        _bg_map = _bg->map();
    }
    else
    {
        _bg->set_camera(camera);
        _bg_map->reload_cells_ref();
    }
}

room_tile procedural_room::tile_at_screen(int sx, int sy) const
{
    int mx = (sx + 256) / 16;
    int my = (sy + 256) / 16;
    if(mx < 0 || mx >= meta_w || my < 0 || my >= meta_h)
    {
        return room_tile::void_tile;
    }
    return static_cast<room_tile>(_storage->tiles[my][mx]);
}

room_tile procedural_room::tile_at_world(const bn::fixed_point& world) const
{
    bn::fixed_point sc = project(world, 0);
    return tile_at_screen(sc.x().round_integer(), sc.y().round_integer());
}

bool procedural_room::can_stand(const bn::fixed_point& world, bool allow_pit) const
{
    room_tile t = tile_at_world(world);
    if(is_walkable_tile(t))
    {
        return true;
    }
    return allow_pit && t == room_tile::pit;
}

bool procedural_room::blocks_projectile(const bn::fixed_point& world) const
{
    room_tile t = tile_at_world(world);
    return t == room_tile::wall || t == room_tile::void_tile;
}

bn::fixed_point procedural_room::screen_to_world(int sx, int sy) const
{
    // Inverse of project(wx, wy, 0): sx = wx - wy, sy = (wx + wy)/2 + arena_screen_y
    int sum = (sy - arena_screen_y) * 2;
    int wx = (sum + sx) / 2;
    int wy = (sum - sx) / 2;
    return bn::fixed_point(wx, wy);
}

bn::fixed_point procedural_room::hero_spawn() const
{
    if(_shape == room_shape::twin_bridges)
    {
        return screen_to_world(-104, 8);
    }
    if(_shape == room_shape::l_terrace)
    {
        return screen_to_world(-80, 64);
    }
    return screen_to_world(0, 8);
}

const char* procedural_room::shape_name() const
{
    switch(_shape)
    {
    case room_shape::courtyard:    return "Courtyard";
    case room_shape::twin_bridges: return "Twin Bridges";
    case room_shape::cruciform:    return "Cross Hall";
    case room_shape::ring_sanctum: return "Ring Sanctum";
    case room_shape::l_terrace:    return "L-Terrace";
    default:                       return "Chamber";
    }
}

void procedural_room::fill_prop_spots(
    bn::vector<bn::fixed_point, 6>& out_pillars,
    bn::vector<bn::fixed_point, 4>& out_braziers) const
{
    out_pillars.clear();
    out_braziers.clear();

    auto try_add = [&](int sx, int sy, bool brazier) {
        if(tile_at_screen(sx, sy) == room_tile::floor)
        {
            bn::fixed_point w = screen_to_world(sx, sy);
            if(brazier)
            {
                if(!out_braziers.full()) out_braziers.push_back(w);
            }
            else
            {
                if(!out_pillars.full()) out_pillars.push_back(w);
            }
        }
    };

    // Place well-spaced pillars & braziers across the spacious 512x512 chamber
    try_add(-120, -72, false);
    try_add( 120, -72, false);
    try_add(-120,  88, false);
    try_add( 120,  88, false);
    try_add( -56, -120, true);
    try_add(  56, -120, true);
}

}
