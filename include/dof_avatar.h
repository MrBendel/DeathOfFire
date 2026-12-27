#ifndef DOF_AVATAR_H
#define DOF_AVATAR_H

// How the hero looks while moving: sprite and animation, shadow, dash
// afterimages, dust puffs, squash and stretch, and the dash-charge pips.

#include "bn_vector.h"
#include "bn_optional.h"
#include "bn_camera_ptr.h"
#include "bn_sprite_ptr.h"
#include "bn_sprite_palette_ptr.h"

#include "dof_motor.h"
#include "dof_sprite_guard.h"
#include "dof_fx.h"
#include "dof_combat_art.h"

namespace dof
{
    class hero_avatar
    {

    public:
        explicit hero_avatar(const bn::camera_ptr& camera);

        // flash: draw the hit-flash frame. blink: hide this frame (hurt flicker).
        void update(const hero_motor& motor, int max_charges, bool flash = false, bool blink = false,
                    int attack_tick = -1, int attack_face_x = 1, int attack_face_y = 1,
                    int throw_tick = -1, int throw_face_x = 0, int throw_face_y = -1,
                    int spin_tick = -1, int swing_stage = 1, int slash_level = 0);

        [[nodiscard]] int frame_index() const { return _shown_frame; }
        [[nodiscard]] bn::sprite_palette_ptr palette() const { return _sprite.palette(); }

        // Override the frame (e.g. the death animation). -1 returns to normal.
        void set_forced_frame(int frame)
        {
            _forced_frame = frame;
        }

        void set_occluded(bool occluded)
        {
            _sprite.set_blending_enabled(occluded);
        }

        // 0 = Sky, 1 = retired Kael, 2 = Sai, 3 = Rose, 4 = Wren, 5 = Tor.
        void set_hero_variant(int variant);

        void clear_effects();

        // Dedicated stumble/reach poses drop below the pit rim over fall_frames.
        // tick counts up from 0; -1 ends the fall and restores the sprite.
        void set_fall(int tick);

        static constexpr int fall_frames = 30;

        static constexpr int flash_frame = combat_art::flash_frame;

    private:
        struct ghost
        {
            bn::sprite_ptr sprite;
            int life;
        };

        bn::camera_ptr _camera;
        bn::sprite_ptr _sprite;
        bn::sprite_ptr _shadow;
        bn::optional<bn::sprite_ptr> _spin_sprite;
        bn::sprite_palette_ptr _ghost_palette;
        bn::vector<ghost, 8> _ghosts;
        fx_layer _fx;
        bn::vector<bn::sprite_ptr, 4> _pips;
        bn::fixed _anim;
        int _shown_charges = -1;
        int _shown_max = -1;
        int _squash = 0;
        bool _squash_wide = true;
        int _forced_frame = -1;
        int _fall_tick = -1;
        bn::fixed_point _last_pos;
        bool _has_last_pos = false;
        int _shown_frame = 0;
        int _tick = 0;
        int _dash_tick = 0;
        int _variant = 0;
        int _tor_shown = -1;
        bn::vector<bn::sprite_ptr, 4> _sai_rings;
        int _sai_ring_age[2] = { -1000, -1000 };
        bool _sai_ring_spin[2] = { false, false };

        void _update_sai(const hero_motor& motor, int max_charges, bool flash, bool blink,
                         int attack_tick, int face_x, int face_y, int throw_tick,
                         int spin_tick, int swing_stage, int slash_level);
        void _update_wren(const hero_motor& motor, int max_charges, bool flash, bool blink,
                          int attack_tick, int face_x, int face_y, int stage);
        void _update_tor(const hero_motor& motor,int max_charges,bool flash,bool blink,
                         int attack_tick,int face_x,int face_y,int stage);

        void _update_pips(int charges, int max_charges);
    };
}

#endif
