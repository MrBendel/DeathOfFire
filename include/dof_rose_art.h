#ifndef DOF_ROSE_ART_H
#define DOF_ROSE_ART_H
namespace dof::rose_art
{
    constexpr int variant = 3;
    constexpr int forehand_ticks[] = { 2,2,1,1,3,3,2,1 };
    constexpr int backhand_ticks[] = { 1,2,1,1,2,3,2,3 };
    constexpr int heavy_ticks[] = { 2,3,2,3,3,4,3,1 };
    constexpr int spin_ticks[] = { 2,3,2,2,2,2,2,4 };
    constexpr int travel[] = { 0,0,0,0,1,2,3,4,5,6,6,6,6,6,6,6,6,6,6 };
    constexpr int attack_duration(int stage) { return stage == 3 ? 21 : 15; }
    constexpr int link_tick(int stage) { return stage == 3 ? 17 : 12; }
    constexpr int spin_duration = 19;
    constexpr int landing_tick = 15;
}
#endif
