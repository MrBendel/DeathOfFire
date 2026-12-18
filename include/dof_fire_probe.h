#ifndef DOF_FIRE_PROBE_H
#define DOF_FIRE_PROBE_H

namespace dof
{
    // Spreading fire in the current room, read by scripts/tests/test_fire_rom.mjs.
    struct fire_probe_t
    {
        int fuel = 0;            // cells that can burn in this room
        int burning = 0;         // cells burning now
        int peak_burning = 0;
        int ignited = 0;         // cells that caught, from any source
        int burnt = 0;           // cells that burned out
        int enemy_burns = 0;     // Burn stacks put on enemies standing in fire
        int sprites = 0;         // flame sprites drawn this frame
        int by_knife = 0;        // ignitions by source
        int by_dash = 0;
        int by_death = 0;
        int by_spread = 0;
        int by_walker = 0;       // burning enemies setting grass alight
        int by_prop = 0;
        int refused = 0;         // ignitions dropped because too much was burning
        int shape = -1;
        int missed_frames = 0;   // frames the game ran late while anything burned
    };

    extern fire_probe_t fire_probe;
}

#endif
