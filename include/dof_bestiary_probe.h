#ifndef DOF_BESTIARY_PROBE_H
#define DOF_BESTIARY_PROBE_H
namespace dof
{
    struct bestiary_probe_t
    {
        int active = 0;
        int entry = 0;
        int motion = 0;
        int view = 0;
        int frame = 0;
        int parts = 0;
        int count = 8;
    };
    extern bestiary_probe_t bestiary_probe;
}
#endif
