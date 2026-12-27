#ifndef DOF_CAMP_HEROES_H
#define DOF_CAMP_HEROES_H
namespace dof
{
    struct camp_roster_probe_t
    {
        int active = 0;
        int hovered = -1;
        int seated_mask = 0;
        int seated_count = 0;
        int switches = 0;
        int frames[4] = { -1,-1,-1,-1 };
        int seat_x[4] = {};
        int seat_y[4] = {};
        int wren_frame = -1;
        int wren_x = 0;
        int wren_y = 0;
        int tor_frame = -1;
        int tor_x = 0;
        int tor_y = 0;
    };
    extern camp_roster_probe_t camp_roster_probe;
}
#endif
