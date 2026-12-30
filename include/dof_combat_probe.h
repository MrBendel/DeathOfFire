#ifndef DOF_COMBAT_PROBE_H
#define DOF_COMBAT_PROBE_H

namespace dof
{
    // Stable RAM observations for ROM-level animation and damage-window tests.
    struct combat_probe_t
    {
        int tick = -1;
        int slash_frame = -1;
        int active = 0;
        int hits = 0;
        int hp = 0;
        int death_frame = -1;
        int face = 4;
        int parts = 0;
        int scale_x100 = 80;
        int swing_id = 0;
        int body_frame = 0;
        int slash_tier = 0;
        int reach = 38;
        int half_width = 26;
        int reward_count = 0;
        int reward_ids[3] = { -1, -1, -1 };
    };
    extern combat_probe_t combat_probe;

    struct throw_probe_t
    {
        int stage = 0; // idle, wind-up, outbound, returning, catch
        int tick = -1;
        int body_pose = -1;
        int launches = 0;
        int catches = 0;
        int outward_hits = 0;
        int return_hits = 0;
        int x = 0;
        int y = 0;
        int face_x = 0;
        int face_y = -1;
        int max_distance = 0;
        int obstacle_returns = 0;
        int cancels = 0;
        int chain_segments = 0;
        int chain_length = 0;
        int chain_bend = 0;
        int chain_peak_length = 0;
        int aimed = 0;              // launches that locked onto an enemy
        int aim_facing_error = 0;   // last aimed launch: screen degrees off the hero's facing
        int aim_target_error = 0;   // last aimed launch: screen degrees off the enemy
    };
    extern throw_probe_t throw_probe;

    // Sure Throw's extra projectiles (scripts/tests/test_extra_shots_rom.mjs).
    struct extra_probe_t
    {
        int throws = 0;
        int arrows = 0;
        int axes = 0;
        int hits = 0;
        int last_damage = 0;
        int knives = 0;         // orbiting now, extras included
        int peak_bombs = 0;
        int peak_boomerangs = 0;
        int bonus = 0;          // extra projectiles from the hand
        int damage_pct = 0;     // projectile damage from the hand
    };
    extern extra_probe_t extra_probe;
}
#endif
