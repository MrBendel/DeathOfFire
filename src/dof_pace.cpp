#include "dof_pace.h"

#include "bn_core.h"
#include "bn_timers.h"

#include "dof_fx.h"

namespace dof
{

pace_probe_t pace_probe;

namespace pace
{

namespace
{
    constexpr int busy = 86;            // percent of a frame: time to give something up
    constexpr int spare = 62;           // and to take it back (a level saves less than the gap)
    constexpr int settle_frames = 16;   // after a change, before the next one up
    constexpr int calm_frames = 75;     // with time to spare, before one down

    int smooth = 0;     // percent * 16
    int settle = 0;
    int calm = 0;
}

void reset()
{
    int force = pace_probe.force;
    pace_probe = pace_probe_t();
    pace_probe.force = force;
    smooth = 0;
    settle = settle_frames;
    calm = 0;
}

void update()
{
    // Building a room or a menu is one very long frame: it says nothing about the fight.
    int cost = bn::core::last_cpu_ticks() * 100 / bn::timers::ticks_per_frame();
    int missed = bn::core::last_missed_frames();
    if(cost > 400) return;

    pace_probe.dropped += missed;
    smooth += cost * 2 - smooth / 8;
    pace_probe.load = smooth / 16;

    if(pace_probe.force >= 0)
    {
        pace_probe.level = pace_probe.force;
        return;
    }

    if(settle > 0) --settle;
    calm = pace_probe.load < spare ? calm + 1 : 0;

    if(pace_probe.load > busy && settle == 0 && pace_probe.level < max_level)
    {
        ++pace_probe.level;
        ++pace_probe.raised;
        settle = settle_frames;
    }
    else if(calm >= calm_frames && pace_probe.level > 0)
    {
        --pace_probe.level;
        calm = 0;
    }
}

bool allows(fx_kind kind)
{
    bool allowed = true;
    if(kind == fx_kind::step_dust || kind == fx_kind::dash_dust) allowed = level() < 2;
    if(kind == fx_kind::sparks) allowed = level() < 3;
    if(! allowed) ++pace_probe.skipped;
    return allowed;
}

}

}
