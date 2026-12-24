#include "dof_save.h"

#include "bn_sram.h"
#include "bn_algorithm.h"

namespace dof
{

namespace
{
    constexpr char save_tag[8] = "DOFSAV1";

    bool tag_ok(const save_data& save)
    {
        for(int i = 0; i < 8; ++i)
        {
            if(save.tag[i] != save_tag[i])
            {
                return false;
            }
        }

        return true;
    }
}

int& upgrade_level(save_data& save, int index)
{
    switch(index)
    {
    case 0:
        return save.up_hp;

    case 1:
        return save.up_damage;

    default:
        return save.up_dash;
    }
}

int upgrade_cost(const save_data& save, int index)
{
    save_data copy = save;
    return hearth_upgrades[index].base_cost * (upgrade_level(copy, index) + 1);
}

int camp_tier(const save_data& save)
{
    int tier = bn::clamp(save.camp_level, 0, 3);
    int upgrades = save.up_hp + save.up_damage + save.up_dash;
    if(save.wins > 0 || upgrades >= 4 || save.heat > 0)
    {
        tier = bn::max(tier, 3);
    }
    else if(upgrades >= 2 || save.runs >= 3)
    {
        tier = bn::max(tier, 2);
    }
    return tier;
}

int camp_stoke_cost(int current_tier)
{
    static constexpr int costs[3] = { 15, 35, 65 };
    if(current_tier < 0 || current_tier >= 3)
    {
        return 0;
    }
    return costs[current_tier];
}

int hearth_cap_for_tier(int tier, int index)
{
    int hard_max = hearth_upgrades[index].max_level;
    // Camp Lv 1 -> cap 1, Lv 2 -> cap 2, Lv 3 -> cap 3, Lv 4 -> full max (4)
    return bn::min(hard_max, bn::clamp(tier, 0, 3) + 1);
}

save_data load_save()
{
    save_data save;
    bn::sram::read(save);

    if(! tag_ok(save))
    {
        save = save_data();

        for(int i = 0; i < 8; ++i)
        {
            save.tag[i] = save_tag[i];
        }

        bn::sram::write(save);
    }

    return save;
}

void store_save(const save_data& save)
{
    bn::sram::write(save);
}

}
