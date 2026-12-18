#ifndef DOF_PRESSURE_PROBE_H
#define DOF_PRESSURE_PROBE_H

namespace dof
{
    // Room pressure, read by scripts/tests/test_pressure_rom.mjs and the play bots.
    struct pressure_probe_t
    {
        int room = 0;
        int waves = 0;            // waves this room
        int waves_spawned = 0;
        int overlapped = 0;       // waves that came in while enemies were still up
        int alive = 0;
        int peak_alive = 0;
        int room_enemies = 0;     // enemies spawned this room (bosses not counted)
        int elites = 0;           // elites spawned this run
        int elite_kills = 0;
        int pauses = 0;           // impact pauses started
        int paused_frames = 0;
        int fodder_hp = 0;        // health of the last small enemy spawned
        int pickups = 0;          // embers on the ground (doors wait for them)
        int pickup_x = 0;         // nearest one, world 20.12 fixed point
        int pickup_y = 0;
    };

    extern pressure_probe_t pressure_probe;
}

#endif
