#ifndef DOF_COMBAT_PROBE_H
#define DOF_COMBAT_PROBE_H

namespace dof
{
    // Stable RAM observations for ROM-level animation and damage-window tests.
    struct combat_probe_t
    {
        int tick = -1;
        int slash_frame = -1;
        int active = 0;
        int hits = 0;
        int hp = 0;
        int death_frame = -1;
        int face = 4;
        int parts = 0;
        int scale_x100 = 165;
        int swing_id = 0;
        int body_frame = 0;
    };
    extern combat_probe_t combat_probe;
}
#endif
