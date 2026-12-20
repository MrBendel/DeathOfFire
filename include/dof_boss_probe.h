#ifndef DOF_BOSS_PROBE_H
#define DOF_BOSS_PROBE_H
namespace dof
{
    struct boss_probe_t
    {
        int active = 0;
        int state = 0;
        int timer = 0;
        int phase = 1;
        int hp = 0;
        int max_hp = 0;
        int x = 0;
        int y = 0;
        int angle = 0;
        int charges = 0;
        int wall_staggers = 0;
        int sweeps = 0;
        int damage_state = -1;
        int move_poses = 0;
        int charge_poses = 0;
        int sweep_poses = 0;
        int stagger_poses = 0;
        int death_poses = 0;
        int back_move = 0;
        int back_charge = 0;
        int back_sweep = 0;
        int body_parts = 0;
        int defeats = 0;
        int reward_drops = 0;
        int double_charges = 0;
        int combo = 0;
        int debris_bursts = 0;
        int phase_one_debris = 0;
        int phase_two_debris = 0;
        int debris_active = 0;
        int debris_hits = 0;
        int stomps = 0;         // stomp rings thrown (two per stomp in phase two)
        int roars = 0;          // half-health roars
        int thorns_active = 0;  // grown thorn patches in the arena
        int adds_spawned = 0;   // Bramblebeaks summoned by the roar
        int roar_guard = 0;     // damage the roar shrugged off
    };
    extern boss_probe_t boss_probe;
}
#endif
