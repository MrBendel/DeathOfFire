#ifndef DOF_ROOM_GEN_H
#define DOF_ROOM_GEN_H

#include "bn_camera_ptr.h"
#include "bn_fixed_point.h"
#include "bn_optional.h"
#include "bn_regular_bg_ptr.h"
#include "bn_string_view.h"

#include "dof_ambient.h"

namespace dof
{
    enum class room_tile : uint8_t
    {
        wall = 0,
        floor = 1,
        pit = 2,
    };

    enum class room_shape : uint8_t
    {
        forest_clearing = 0,
        sandstone_bridges = 1,
        sanctum_ring = 2,
        forest_ravine = 3,
        forest_shrine = 4,
        forest_river = 5,
        count = 6,
    };

    // Painted 512x512 2:1 isometric Hades room controller with pixel-aligned
    // 64x64 (8x8 px) walk / pit-dash / wall collision masks.
    class procedural_room
    {
    public:
        static constexpr int grid_w = 64;
        static constexpr int grid_h = 64;
        static constexpr int tile_px = 8;
        static constexpr int map_px = 512;

        procedural_room() = default;

        void generate(room_shape shape, int biome_idx, unsigned seed, const bn::camera_ptr& camera);
        void update_weather(const bn::fixed_point& cam_pos, int tick);
        void reset();

        room_tile tile_at_screen(bn::fixed sx, bn::fixed sy) const;
        room_tile tile_at_world(bn::fixed_point world) const;

        bool can_stand(bn::fixed_point world, bool allow_pit) const;
        bool blocks_projectile(bn::fixed_point world) const;

        // Moves a circle of the given radius (world units) from one point to
        // another, sliding along the room's walls and pit ledges. Ledges let
        // it through when through_ledges is set (dashing, floating).
        [[nodiscard]] bn::fixed_point move(const bn::fixed_point& from, const bn::fixed_point& to,
                                           int radius, bool through_ledges) const;

        bn::fixed_point hero_spawn() const;
        bn::fixed_point chest_spot() const;
        void fill_door_spots(bn::fixed_point out_doors[2], bool out_hflip[2]) const;
        int fill_prop_spots(bn::fixed_point* out_world, int max_count, unsigned seed) const;
        int fill_destructible_spots(
            bn::fixed_point* out_world, int max_count,
            const bn::fixed_point* avoid_props, int avoid_count, unsigned seed) const;

        bn::string_view shape_name() const;
        static bn::string_view shape_short_name(room_shape shape);
        static bn::string_view biome_short_name(int biome_idx);
        static int biome_for_shape(room_shape shape);
        room_shape current_shape() const { return _shape; }
        int current_biome() const { return _biome; }

        static bn::fixed_point screen_to_world(bn::fixed sx, bn::fixed sy);

    private:
        room_tile grid_at(int gx, int gy) const;

        bn::optional<bn::regular_bg_ptr> _bg;
        bn::optional<bn::regular_bg_ptr> _weather_bg;
        ambient_fx _ambient;
        room_shape _shape = room_shape::forest_clearing;
        int _biome = 0;
    };
}

#endif
