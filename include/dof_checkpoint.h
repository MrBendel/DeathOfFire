#ifndef DOF_CHECKPOINT_H
#define DOF_CHECKPOINT_H

// A run is kept at the start of every level, so it can be picked up again
// after switching off, and beating a biome's boss opens a start at the next
// one. In SRAM after the cards; older saves simply have none yet.

#include "dof_boons.h"
#include "dof_cards.h"
#include "dof_gear.h"
#include "dof_motor.h"

#include <cstdint>

namespace dof
{
    struct checkpoint
    {
        char tag[8];
        int32_t reached_act;    // starts open: 0 only the first biome, 5 all six
        int32_t size;           // of this struct: a run saved by another version is dropped
        int32_t room;           // the level's first room, 0 when no run is kept
        int32_t next_shape;
        int32_t active_hero;
        int32_t heat;
        int32_t hp;
        int32_t max_hp;
        int32_t damage;
        int32_t gear_hp;
        int32_t embers;
        int32_t gems;
        int32_t lightning_lvl;
        int32_t knife_lvl;
        int32_t flame_lvl;
        motor_tuning tuning;
        gear_item worn[gear_slot_count];
        gear_stats gear;
        boon_book book;
        card_hand hand;
        int32_t found_count;
        card_id found[32];
    };

    [[nodiscard]] checkpoint load_checkpoint();
    void store_checkpoint(const checkpoint& kept);

    // Forgets the run, not the biomes reached.
    void drop_checkpoint_run();

    // Read by scripts/tests/test_checkpoint_rom.mjs.
    struct checkpoint_probe_t
    {
        int menu = 0;           // rows on the start menu while it's up, else 0
        int row = 0;
        int room = 0;           // the run kept
        int reached = 0;
        int catch_up = 0;       // boons still to pick after a later start
        int stored = 0;
        int restored = 0;
        int pips = 0;           // level pips lit on screen
    };
    extern checkpoint_probe_t checkpoint_probe;
}

#endif
