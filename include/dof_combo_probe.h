#ifndef DOF_COMBO_PROBE_H
#define DOF_COMBO_PROBE_H
namespace dof
{
    struct combo_probe_t
    {
        int stage = 0;
        int normals = 0;
        int finishers = 0;
        int tick = -1;
        int queued = 0;
        int hits = 0;
        int cancels = 0;
        int pose = -1;
        int lift = 0;
        int parts = 0;
        int tiles = 0;
        int peak_tiles = 0;
        int fx_skipped = 0;
        int fx_tiles = 0;
        int fx_tile_ids[4] = {};
        int swing = 0;          // which swing of the chain is playing: 1, 2 (backhand), 3 (heavy)
        int lunges = 0;         // A A Dash: dashes that became a cutting lunge
        int lunge_hits = 0;
        int lunging = 0;
        int rest = 0;           // ticks until the next chain can start
    };
    extern combo_probe_t combo_probe;
}
#endif
