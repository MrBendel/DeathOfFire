#ifndef DOF_FX_H
#define DOF_FX_H

// One-shot sprite effects on the floor: enemy spawn bursts, dash dust, sparks.
// Sheets come from scripts/fx_sheets.py (original stand-ins, or the purchased
// BURST_VFX pack when it is next to the repo).

#include "bn_vector.h"
#include "bn_camera_ptr.h"
#include "bn_sprite_ptr.h"
#include "bn_fixed_point.h"

namespace bn
{
    class sprite_item;
}

namespace dof
{
    enum class fx_kind
    {
        burst,       // flame eruption: an enemy appears
        dash_dust,   // kicked up behind a dash (sheet faces "moving right")
        step_dust,   // small puff at the feet: setting off, skidding, landing
        sparks,      // a chained (second) dash
    };

    class fx_layer
    {

    public:
        explicit fx_layer(const bn::camera_ptr& camera);

        // world: ground point the effect stands on. ticks: frames per animation frame.
        void spawn(fx_kind kind, const bn::fixed_point& world, bool flip = false, int ticks = 3);

        void update();

        void clear()
        {
            _effects.clear();
        }

    private:
        struct effect
        {
            bn::sprite_ptr sprite;
            const bn::sprite_item* item;
            int frame;
            int frames;
            int ticks;
            int timer;
        };

        bn::camera_ptr _camera;
        bn::vector<effect, 12> _effects;
    };
}

#endif
