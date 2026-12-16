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
        int bramble_move = 0;
        int bramble_attack = 0;
        int bramble_death = 0;
        int bramble_spawned = 0;
        int bramble_damage_tick = -1;
        int bramble_rushes = 0;
        int mauler_move = 0;
        int mauler_attack = 0;
        int mauler_death = 0;
        int mauler_spawned = 0;
        int mauler_damage_tick = -1;
        int mauler_slams = 0;
        int bramble_back_move = 0;
        int bramble_back_attack = 0;
        int mauler_back_move = 0;
        int mauler_back_attack = 0;
        int mauler_warning_frames = 0;
        int mauler_target_x = 0;
        int mauler_target_y = 0;
        int mauler_marker = 0;
        int mauler_attack_tick = -1;
        int bramble_attack_tick = -1;
        int bramble_attack_angle = 0;
        int mauler_attack_angle = 0;
        int hurler_move = 0;
        int hurler_attack = 0;
        int hurler_death = 0;
        int hurler_spawned = 0;
        int hurler_back_move = 0;
        int hurler_back_attack = 0;
        int stones_thrown = 0;
        int stones_landed = 0;
        int stone_damage_age = -1;
        int hurler_attack_tick = -1;
        int hurler_target_x = 0;
        int hurler_target_y = 0;
        int stone_age = -1;
        int stone_lift = 0;
        int stone_target_x = 0;
        int stone_target_y = 0;
        int stones_active = 0;
    };
    extern enemy_probe_t enemy_probe;
}
#endif
