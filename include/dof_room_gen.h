#ifndef DOF_ROOM_GEN_H
#define DOF_ROOM_GEN_H

// Procedural 512x512 (32x32 metatile = 64x64 GBA cell) Hades-style room generator.
// Uses a single compact 16x16 metatile set (1.5 KB VRAM) + 3-biome palette swaps.

#include <cstdint>

#include "bn_camera_ptr.h"
#include "bn_fixed_point.h"
#include "bn_optional.h"
#include "bn_regular_bg_map_cell.h"
#include "bn_regular_bg_map_item.h"
#include "bn_regular_bg_map_ptr.h"
#include "bn_regular_bg_ptr.h"
#include "bn_unique_ptr.h"
#include "bn_vector.h"

namespace dof
{
    enum class room_tile : uint8_t
    {
        void_tile = 0,
        wall = 1,
        pit = 2,
        floor = 3,
        bridge = 4,
    };

    enum class room_shape : uint8_t
    {
        courtyard = 0,
        twin_bridges = 1,
        cruciform = 2,
        ring_sanctum = 3,
        l_terrace = 4,
        count = 5,
    };

    class procedural_room
    {
    public:
        static constexpr int meta_w = 32;   // 32 * 16px = 512px
        static constexpr int meta_h = 32;
        static constexpr int cells_w = 64;  // 64 * 8px = 512px
        static constexpr int cells_h = 64;

        procedural_room();

        // Generate a new 512x512 room shape with biome palette (0=Forest, 1=Sandstone, 2=Sanctum)
        void generate(room_shape shape, int biome_idx, unsigned seed, const bn::camera_ptr& camera);

        [[nodiscard]] room_tile tile_at_screen(int sx, int sy) const;
        [[nodiscard]] room_tile tile_at_world(const bn::fixed_point& world) const;
        [[nodiscard]] bool can_stand(const bn::fixed_point& world, bool allow_pit) const;
        [[nodiscard]] bool blocks_projectile(const bn::fixed_point& world) const;

        [[nodiscard]] bn::fixed_point hero_spawn() const;
        [[nodiscard]] bn::fixed_point screen_to_world(int sx, int sy) const;
        [[nodiscard]] room_shape shape() const { return _shape; }
        [[nodiscard]] int biome() const { return _biome; }
        [[nodiscard]] const char* shape_name() const;

        // Returns up to 6 valid walkable prop positions in world coordinates for this room shape
        void fill_prop_spots(bn::vector<bn::fixed_point, 6>& out_pillars, bn::vector<bn::fixed_point, 4>& out_braziers) const;

    private:
        struct map_storage
        {
            alignas(int) bn::regular_bg_map_cell cells[cells_w * cells_h];
            uint8_t tiles[meta_h][meta_w];
        };

        bn::unique_ptr<map_storage> _storage;
        bn::regular_bg_map_item _map_item;
        bn::optional<bn::regular_bg_ptr> _bg;
        bn::optional<bn::regular_bg_map_ptr> _bg_map;
        room_shape _shape = room_shape::courtyard;
        int _biome = 0;

        void _clear_tiles(room_tile t);
        void _fill_rect(int x0, int y0, int x1, int y1, room_tile t);
        void _add_border_walls();
        void _bake_cells(unsigned seed);
        void _stamp_metatile(int mx, int my, int metatile_idx, int palette_id);
    };
}

#endif // DOF_ROOM_GEN_H
