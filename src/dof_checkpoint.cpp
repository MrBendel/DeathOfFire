#include "dof_checkpoint.h"

#include "dof_scenes.h"

#include "bn_algorithm.h"
#include "bn_sram.h"

namespace dof
{

checkpoint_probe_t checkpoint_probe;

namespace
{
    constexpr char run_tag[8] = "DOFRUN1";
    constexpr int run_offset = 16 * 1024;
    static_assert(run_offset + int(sizeof(checkpoint)) <= 32 * 1024);

    void note(const checkpoint& kept)
    {
        checkpoint_probe.room = kept.room;
        checkpoint_probe.reached = kept.reached_act;
    }
}

checkpoint load_checkpoint()
{
    checkpoint kept;
    bn::sram::read_offset(kept, run_offset);
    bool ok = true;
    for(int i = 0; i < 8; ++i) ok = ok && kept.tag[i] == run_tag[i];

    if(! ok)
    {
        kept = checkpoint();
        for(int i = 0; i < 8; ++i) kept.tag[i] = run_tag[i];
        kept.reached_act = 0;
        kept.room = 0;
    }

    kept.reached_act = bn::clamp(int(kept.reached_act), 0, run_acts - 1);
    if(kept.size != int(sizeof(checkpoint)) || kept.room < 0 || kept.room > rooms_per_run) kept.room = 0;
    kept.found_count = bn::clamp(int(kept.found_count), 0, 32);
    kept.hand.size = bn::clamp(kept.hand.size, 0, max_hand_slots);
    note(kept);
    return kept;
}

void store_checkpoint(const checkpoint& kept)
{
    checkpoint sized = kept;
    sized.size = sizeof(checkpoint);
    bn::sram::write_offset(sized, run_offset);
    note(sized);
}

void drop_checkpoint_run()
{
    checkpoint kept = load_checkpoint();
    if(kept.room)
    {
        kept.room = 0;
        store_checkpoint(kept);
    }
}

}
