#ifndef DOF_KILL_STREAK_H
#define DOF_KILL_STREAK_H

namespace dof
{
    // Cosmetic only. Read by the ROM harness; clocks advance during gameplay,
    // including hitstop, but not while a menu is open.
    struct kill_streak_t
    {
        int count = 0;
        int remaining = 0;
        int age = 38;
        int glyphs = 0;

        void tick()
        {
            if(remaining > 0 && --remaining == 0) count = 0;
            if(age < 38) ++age;
        }

        void kill()
        {
            if(count < 999) ++count;
            remaining = 180;
            age = 0;
        }

        bool visible() const { return count >= 2 && age < 38; }
    };

    extern kill_streak_t kill_streak;
}
#endif
