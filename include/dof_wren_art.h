#ifndef DOF_WREN_ART_H
#define DOF_WREN_ART_H
namespace dof::wren_art
{
    constexpr int variant=4;
    constexpr int single_ticks[]={2,2,3,1,2,2};
    constexpr int fan_ticks[]={2,3,3,1,3,4};
    constexpr int jump[]={0,0,1,3,5,7,8,8,8,7,5,3,1,0,0,0};
    constexpr int single_fx_ticks[]={1,1,2,1,1,1};
    constexpr int fan_fx_ticks[]={1,2,3,2,2,1};
    constexpr int arrow_capacity=16;
    constexpr int duration(bool fan) { return fan ? 16 : 12; }
    constexpr int release(bool fan) { return fan ? 8 : 7; }
    struct probe_t
    {
        int variant=0,frame=0,state=0,lift=0;
        int shot_tick=-1,stage=0,arrows=0,peak_arrows=0;
        int singles=0,fans=0,launched=0,hits=0,duplicate_blocks=0;
        int wall_hits=0,armor_blocks=0,fx_parts=0,fx_skipped=0;
        int free_tiles=0,min_free_tiles=1024,cancels=0,last_damage=0;
    };
    extern probe_t probe;
}
#endif
