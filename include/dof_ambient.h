#ifndef DOF_AMBIENT_H
#define DOF_AMBIENT_H

// Room atmosphere on top of the weather layer: a gentle sway of the weather
// layer and drifting particle sprites. Started per room by procedural_room.
// See "Atmosphere" in docs/DESIGN.md.
//
// No per-line (H-blank) effects here: their interrupt on every screen line
// cost enough CPU to drop the frame that creates the slash sprites.

#include "bn_fixed_point.h"
#include "bn_optional.h"
#include "bn_span.h"
#include "bn_sprite_ptr.h"
#include "bn_vector.h"

namespace dof
{
    enum class ambient_kind : unsigned char
    {
        none = 0,
        forest = 1,
        marsh = 2,
        cavern = 3,
        frost = 4,
        desert = 5,
        sanctum = 6,
    };

    class ambient_fx
    {

    public:
        // Start biome-specific ambient particles and weather-layer sway.
        void start(ambient_kind kind);

        // Frees the sprites.
        void stop();

        // cam_pos: the camera; tick: frames since the room started.
        void update(const bn::fixed_point& cam_pos, int tick);

        // Extra offset for the weather layer this frame (sway / blizzard gusts).
        [[nodiscard]] bn::fixed_point sway(int tick) const;

        static constexpr int max_leaves = 8;
        static constexpr int max_motes = 6;

    private:
        struct particle
        {
            bn::sprite_ptr sprite;
            bn::fixed_point pos;    // screen position, centre origin
            bn::fixed_point vel;
            int phase;
            int period;
            int frame;              // tiles shown now, so they change only when needed
        };

        void _show(particle& p, int frame);

        // The ones shown now: fewer when a fight needs the time (dof_pace.h).
        bn::span<particle> _flying(bn::vector<particle, max_leaves>& all);
        bn::span<particle> _floating(bn::vector<particle, max_motes>& all);
        void _thin_out();

        bn::vector<particle, max_leaves> _leaves;
        bn::vector<particle, max_motes> _motes;
        bn::fixed_point _last_cam;
        int _shown = 0;                 // leaves first, then motes
        int _shown_wait = 0;
        bool _has_cam = false;
        ambient_kind _kind = ambient_kind::none;
        unsigned _seed = 0x2f6b;

        int _rand(int lo, int hi);
    };
}

#endif
