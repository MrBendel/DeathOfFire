#ifndef DOF_ENEMY_PROBE_H
#define DOF_ENEMY_PROBE_H
namespace dof
{
    struct enemy_probe_t
    {
        int hound_move = 0;
        int hound_attack = 0;
        int hound_death = 0;
        int wisp_move = 0;
        int wisp_attack = 0;
        int wisp_death = 0;
        int casts = 0;
        int deaths_started = 0;
        int deaths_finished = 0;
        int spawned = 0;
        int wisp_spawned = 0;
        int hound_damage_tick = -1;
        int target_x = 0;
        int target_y = 0;
        int target_kind = -1;
        int glob_move = 0;
        int glob_attack = 0;
        int glob_death = 0;
        int glob_spawned = 0;
        int glob_damage_tick = -1;
        int glob_landings = 0;
    };
    extern enemy_probe_t enemy_probe;
}
#endif
