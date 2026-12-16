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
#include "bn_sprite_ptr.h"
#include "bn_vector.h"

namespace dof
{
    class ambient_fx
    {

    public:
        // biome 0 (Forest) gets swaying light, falling leaves and pollen motes.
        void start(int biome);

        // Frees the sprites.
        void stop();

        // cam_pos: the camera; tick: frames since the room started.
        void update(const bn::fixed_point& cam_pos, int tick);

        // Extra offset for the weather layer this frame: Forest light sways in the wind.
        [[nodiscard]] bn::fixed_point sway(int tick) const;

        static constexpr int max_leaves = 5;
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

        static void _show(particle& p, int frame);

        bn::vector<particle, max_leaves> _leaves;
        bn::vector<particle, max_motes> _motes;
        bn::fixed_point _last_cam;
        bool _has_cam = false;
        bool _active = false;
        unsigned _seed = 0x2f6b;

        int _rand(int lo, int hi);
    };
}

#endif
