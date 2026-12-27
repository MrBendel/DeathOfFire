#ifndef DOF_PACE_H
#define DOF_PACE_H

// Keeps fights at full speed. The game takes one step per drawn frame, so a
// frame that costs too much is slow motion. pace watches what frames cost and
// gives up the least important things first, a level at a time:
//
//   level 0  everything
//   level 1  half the leaves, snow and embers in the air; water ripples at half rate
//   level 2  none of them, no dust puffs; water ripples at a quarter rate
//   level 3  the water only drifts, no sparks, foes rethink their route less often
//
// Never given up: foes, the hero, shots, landing marks and the flames a foe
// arrives in. Things come back once there has been time to spare for a while.
// Nothing here touches the run's dice.

namespace dof
{
    enum class fx_kind;

    // Read by scripts/tests/test_pace_rom.mjs.
    struct pace_probe_t
    {
        int level = 0;
        int load = 0;           // smoothed cost of a frame, percent
        int dropped = 0;        // screen refreshes missed since the room started
        int particles = 0;      // leaves, snow, embers... in the air
        int raised = 0;         // times the level went up
        int skipped = 0;        // effects given up
        int waiting = 0;        // foes held back until there is room in the fight
        int force = -1;         // tests: hold this level
    };

    extern pace_probe_t pace_probe;

    namespace pace
    {
        constexpr int max_level = 3;

        // Start of a room, or leaving the run.
        void reset();

        // Once a frame during a fight.
        void update();

        [[nodiscard]] inline int level()
        {
            return pace_probe.level;
        }

        [[nodiscard]] bool allows(fx_kind kind);

        // How many of so many drifting particles to show.
        [[nodiscard]] inline int particles(int all)
        {
            return level() == 0 ? all : level() == 1 ? (all + 1) / 2 : 0;
        }

        // Frames between two updates of the water's ripple; 0 leaves it still.
        [[nodiscard]] inline int ripple_every()
        {
            return level() == 0 ? 1 : level() == 1 ? 2 : level() == 2 ? 4 : 0;
        }

        // Frames a foe follows a route before looking again.
        [[nodiscard]] inline int route_every()
        {
            return level() == max_level ? 8 : 4;
        }
    }
}

#endif
