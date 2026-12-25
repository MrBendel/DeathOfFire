#ifndef DOF_ROOM_GEN_H
#define DOF_ROOM_GEN_H

#include "bn_array.h"
#include "bn_camera_ptr.h"
#include "bn_display.h"
#include "bn_fixed_point.h"
#include "bn_optional.h"
#include "bn_regular_bg_position_hbe_ptr.h"
#include "bn_regular_bg_ptr.h"
#include "bn_sprite_ptr.h"
#include "bn_string_view.h"
#include "bn_vector.h"

#include "dof_ambient.h"
#include "dof_level_gen.h"

namespace dof
{
    enum class room_tile : uint8_t
    {
        wall = 0,
        floor = 1,
        pit = 2,
        low = 3,    // railings, fences: blocks walking and dashing, not thrown knives
    };

    enum class room_shape : uint8_t
    {
        forest_clearing = 0,
        sandstone_bridges = 1,
        sanctum_ring = 2,
        forest_ravine = 3,
        forest_shrine = 4,
        forest_river = 5,
        forest_boss = 6,
        forest_brook = 7,
        forest_causeway = 8,
        sandstone_chasm = 9,
        ember_causeway = 10,
        cavern_gorge = 11,
        desert_boss = 12,
        cavern_boss = 13,
        marsh_mist = 14,
        marsh_boss = 15,
        frost_span = 16,
        frost_boss = 17,
        painted_count = 18,
        // Laid out while the game runs: one value per template of each biome, in order (dof_level_gen.h).
        generated = painted_count,
        boss_arenas = generated + int(level_biome::count) * int(level_layout::count),   // one per biome
        count = boss_arenas + int(level_biome::count),
    };

    constexpr room_shape generated_shape(level_biome biome, level_layout layout)
    {
        return room_shape(int(room_shape::generated) + int(biome) * int(level_layout::count) + int(layout));
    }

    constexpr room_shape boss_arena(level_biome biome)
    {
        return room_shape(int(room_shape::boss_arenas) + int(biome));
    }

    constexpr bool is_boss_arena(room_shape shape)          // generated ones only
    {
        return shape >= room_shape::boss_arenas;
    }

    constexpr bool is_generated(room_shape shape)
    {
        return shape >= room_shape::generated;
    }

    constexpr level_layout layout_of(room_shape shape)      // generated rooms only
    {
        if(is_boss_arena(shape)) return level_layout::arena;
        return level_layout((int(shape) - int(room_shape::generated)) % int(level_layout::count));
    }

    constexpr level_biome level_biome_of(room_shape shape)
    {
        if(is_boss_arena(shape))
        {
            return level_biome(int(shape) - int(room_shape::boss_arenas));
        }
        if(is_generated(shape))
        {
            return level_biome((int(shape) - int(room_shape::generated)) / int(level_layout::count));
        }
        switch(shape)
        {
        case room_shape::marsh_mist:
        case room_shape::marsh_boss:        return level_biome::marsh;
        case room_shape::sandstone_bridges:
        case room_shape::sandstone_chasm:
        case room_shape::desert_boss:       return level_biome::desert;
        case room_shape::cavern_gorge:
        case room_shape::cavern_boss:       return level_biome::cavern;
        case room_shape::frost_span:
        case room_shape::frost_boss:        return level_biome::frost;
        case room_shape::ember_causeway:
        case room_shape::sanctum_ring:      return level_biome::ember;
        default:                            return level_biome::forest;
        }
    }

    // Self-check of a room's spots against its collision mask, read by
    // scripts/tests/test_room_masks_rom.mjs: every spot must be standable.
    struct room_probe_t
    {
        int shape = -1;
        int rooms_checked = 0;
        int bad_spots = 0;      // spawn or chest off clear floor, or a door out of reach
        int bad_solids = 0;     // props or barrels not standing on floor
        int solids = 0;
        int bad_x = 0, bad_y = 0;   // world position of the last bad one
        int inside_solid = 0;   // moves that ended inside a wall or low solid (must stay 0)
        int tops_shown = 0;     // frames with the cut-off top of an endless column on screen (must stay 0)
        int columns = 0;        // endless columns in this room
    };

    extern room_probe_t room_probe;

    // The stalagmites and ice spires are drawn without a top: they go on up out
    // of the picture. Their middle is repeated for height, which costs no sprite
    // memory. This is how far above its base the art stops.
    constexpr int endless_column_middles = 2;
    constexpr int endless_column_height = 111 + 64 * endless_column_middles;

    [[nodiscard]] inline bool has_endless_columns(room_shape shape)
    {
        level_biome b = level_biome_of(shape);
        return b == level_biome::cavern || b == level_biome::frost;
    }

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
        // Release background VRAM for a full-screen menu; collision stays intact.
        void suspend_visuals();
        void resume_visuals(const bn::camera_ptr& camera);

        room_tile tile_at_screen(bn::fixed sx, bn::fixed sy) const;
        room_tile tile_at_world(bn::fixed_point world) const;

        bool can_stand(bn::fixed_point world, bool allow_pit) const;
        bool blocks_projectile(bn::fixed_point world) const;

        // Moves a circle of the given radius (world units) from one point to
        // another, sliding along the room's walls and pit ledges. Ledges let
        // it through when through_ledges is set (dashing, floating).
        [[nodiscard]] bn::fixed_point move(const bn::fixed_point& from, const bn::fixed_point& to,
                                           int radius, bool through_ledges) const;

        // Round solids standing in the room (tree trunks, pillars, braziers,
        // barrels), resolved by move() together with the walls so nothing can
        // be pushed through a wall. Breakable ones (barrels) let dashes through.
        static constexpr int max_solids = 24;
        void clear_solids();
        void add_solid(const bn::fixed_point& centre, int radius, bool breakable);
        void remove_solid(const bn::fixed_point& centre);
        // Pushes a point out of the solids only (bouncing loot).
        [[nodiscard]] bn::fixed_point push_out_of_solids(bn::fixed_point p, int radius, bool dashing) const;

        // Dynamic rising bridge / causeway support (flips PIT -> FLOOR at runtime when triggered!)
        void activate_dynamic_bridge();
        [[nodiscard]] bool has_dynamic_bridge() const { return _has_dyn_bridge; }
        [[nodiscard]] bool dynamic_bridge_active() const { return _dyn_bridge_active; }
        [[nodiscard]] bn::fixed_point rune_switch_spot() const;
        [[nodiscard]] bn::fixed_point barricade_spot() const;

        // Debug: dots along the collision edges near the camera, cyan for
        // walls and low solids, orange for pit ledges (B+SELECT in a run).
        void set_collision_overlay(bool on) { _overlay_on = on; }
        [[nodiscard]] bool collision_overlay() const { return _overlay_on; }

        bn::fixed_point hero_spawn() const;
        bn::fixed_point boss_spawn() const;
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

        // Where an enemy should walk to get at the hero (round corners and
        // over bridges in generated rooms, straight at them in painted ones).
        [[nodiscard]] bn::fixed_point steer(const bn::fixed_point& from, const bn::fixed_point& hero) const
        {
            return is_generated(_shape) ? level::steer(from, hero) : hero;
        }
        int current_biome() const { return _biome; }
        int map_w() const;
        int map_h() const;
        int cam_max_x() const { return map_w() / 2 - 120; }
        int cam_max_y() const { return map_h() / 2 - 80; }

        static bn::fixed_point screen_to_world(bn::fixed sx, bn::fixed sy);

    private:
        room_tile grid_at(int gx, int gy) const;
        bool near_boss(const bn::fixed_point& w, int distance) const;

        struct solid
        {
            bn::fixed_point centre;
            int16_t radius;
            bool breakable;
        };

        void update_overlay(const bn::fixed_point& cam_pos);
        void check_spots() const;

        bn::vector<solid, max_solids> _solids;
        bn::optional<bn::camera_ptr> _camera;
        bn::vector<bn::sprite_ptr, 64> _overlay;
        bn::vector<bn::sprite_ptr, 8> _fg_rails;
        bn::vector<bn::sprite_ptr, 4> _dyn_bridge_sprites;
        bool _overlay_on = false;
        bool _has_dyn_bridge = false;
        bool _dyn_bridge_active = false;
        int _dyn_bridge_anim = 0; // 0..24 frames rising out of water
        bn::fixed _dyn_min_x = 0, _dyn_max_x = 0, _dyn_min_y = 0, _dyn_max_y = 0;
        bool in_active_bridge(const bn::fixed_point& world, int pad = 0) const;
        bn::optional<bn::regular_bg_ptr> _bg;
        bn::optional<bn::regular_bg_ptr> _under_bg;
        bn::array<bn::fixed, bn::display::height()> _under_hbe_deltas;
        bn::optional<bn::regular_bg_position_hbe_ptr> _under_hbe;
        bn::optional<bn::regular_bg_ptr> _fg_bg;
        bn::optional<bn::regular_bg_ptr> _weather_bg;
        ambient_fx _ambient;
        room_shape _shape = room_shape::forest_clearing;
        int _biome = 0;
    };
}

#endif
