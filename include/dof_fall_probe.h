#ifndef DOF_FALL_PROBE_H
#define DOF_FALL_PROBE_H
namespace dof
{
    struct fall_anim_probe_t
    {
        int tick = -1;
        int view = 0;
        int pose = 0;
        int frame = 0;
        int visible = 1;
        int shadow = 1;
    };
    extern fall_anim_probe_t fall_anim_probe;
}
#endif
