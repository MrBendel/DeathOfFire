#ifndef DOF_GAIT_H
#define DOF_GAIT_H

#include "bn_fixed.h"

namespace dof
{
    namespace gait
    {
        // Counter the source poses' deep compression and high passing pose.
        // Positive values lift the sprite; the ground/shadow never move.
        constexpr int run_lift[] = { 0, 1, -2, 0, 1, -2 };
        constexpr bn::fixed distance_per_pose = bn::fixed(4.5);
    }

    struct gait_probe_t
    {
        int pose = -1;
        int lift = 0;
        int sprite_y = 0;
        int ground_y = 0;
        int view = 0;       // 0 side/diagonal, 1 down, 2 up
        int frame = 0;      // actual frame in the selected body atlas
    };
    extern gait_probe_t gait_probe;
}
#endif
