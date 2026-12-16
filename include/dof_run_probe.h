#ifndef DOF_RUN_PROBE_H
#define DOF_RUN_PROBE_H

// Where a run is, for the play harness (scripts/playbot.mjs): which room,
// whether its doors are open and where they and the chest are. World
// positions are bn::fixed raw data (value * 4096).

namespace dof
{
    struct run_probe_t
    {
        int room = 0;           // 1..rooms_per_run, 0 in the camp
        int rooms_entered = 0;  // counts every room started, across runs
        int doors_open = 0;     // number of open doors, 0 while locked
        int door_x[2] = {};
        int door_y[2] = {};
        int chest_state = -1;   // -1 none, 0 locked, 1 ready, 2 open
        int chest_x = 0;
        int chest_y = 0;
    };

    extern run_probe_t run_probe;
}

#endif
