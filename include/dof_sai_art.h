#ifndef DOF_SAI_ART_H
#define DOF_SAI_ART_H

namespace dof::sai_art
{
    constexpr int variant = 2;
    constexpr int first_ticks[] = { 2, 2, 3, 2 };
    constexpr int second_ticks[] = { 1, 3, 2, 2 };
    constexpr int spin_ticks[] = { 2, 2, 2, 2, 2, 2, 2, 3 };
    constexpr int hop[] = { 0, 0, 2, 4, 4, 3, 1, 0 };
    constexpr int travel[] = { 0,0,0,0,2,4,5,6,7,8,8,8,8,8,8,8,8 };
    constexpr int spin_duration = 17;
    constexpr int landing_tick = 12;
    constexpr int attack_duration(int stage) { return stage == 2 ? 8 : 9; }
    constexpr int link_tick(int stage) { return stage == 2 ? 6 : 7; }
    constexpr int active_start(int stage) { return stage == 2 ? 1 : 4; }
    constexpr int active_end(int stage) { return stage == 2 ? 5 : 7; }

    struct probe_t
    {
        int variant = 0;
        int frame = 0;
        int state = 0; // idle, run, attack, spin, throw, death, fall, dash
        int ring_parts = 0;
        int lift = 0;
        int free_tiles = 0;
        int ground_x = 0;
        int ground_y = 0;
    };
    extern probe_t probe;
}
#endif
