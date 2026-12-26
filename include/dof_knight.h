#ifndef DOF_KNIGHT_H
#define DOF_KNIGHT_H
#include "dof_knight_art.h"
namespace dof
{
    struct knight_probe_t
    {
        int spawned = 0, blocks = 0, damage_hits = 0, slams = 0, deaths = 0;
        int active = 0, state = 0, tick = -1, hp = 0, max_hp = 0;
        int x = 0, y = 0, target_x = 0, target_y = 0, frame = 0;
        int move_mask = 0, attack_mask = 0, death_mask = 0;
        int blocked_hero_mask = 0, hurt_hero_mask = 0, push_frames = 0;
        int min_free_tiles = 1024, spawn_skipped = 0, hero_damage_tick = -1;
        int tile_id0 = -1, tile_id1 = -1, ranged_blocks = 0;
        int last_slam_tick = -1;
        int quake_y = 0; // the slam's camera jolt this frame, in pixels
    };
    extern knight_probe_t knight_probe;
}
#endif
