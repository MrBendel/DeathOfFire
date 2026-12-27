#ifndef DOF_TOR_ART_H
#define DOF_TOR_ART_H
#include "dof_tor_data.h"
namespace dof::tor_art
{
    constexpr int variant=5;
    constexpr int swipe1_ticks[]={2,2,1,3,2,2};
    constexpr int swipe2_ticks[]={1,2,1,3,2,3};
    constexpr int swipe3_ticks[]={2,2,1,4,3,3};
    constexpr int release_ticks[]={2,2,1,4,2,5};
    constexpr int spin_ticks[]={2,5,5,5,5,6,4,7};
    constexpr int fx_ticks[]={1,1,2,2,2,1};
    constexpr int flight_ticks=28,spin_duration=39;
    constexpr int launch_stage=5,late_stage=6;
    constexpr int normal_duration(int stage) { return stage==3?15:12; }
    struct probe_t
    {
        int variant=0,frame=0,state=0,stage=0,tick=-1,queued=0;
        int normals=0,finishers=0,releases=0,catches=0;
        int normal_hits=0,spin_hits=0,armor_blocks=0,duplicates=0;
        int axe=0,trails=0,fx=0,peak_trails=0;
        int free_tiles=0,min_free_tiles=1024,body_tile_id=-1;
        int early_links=0,late_links=0,cancels=0,fx_skipped=0,wall_blocks=0;
        int last_damage=0,behind=0,x=0,y=0;
    };
    extern probe_t probe;
}
#endif
