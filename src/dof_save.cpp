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

int quarter_plot(const save_data& save, int quarter)
{
    if(quarter < 0 || quarter >= 4)
    {
        return 0;
    }
    if((save.camp_layout & 0x100) == 0)
    {
        return quarter;  // default: 0=NW, 1=NE, 2=SW, 3=SE
    }
    return (save.camp_layout >> (quarter * 2)) & 3;
}

void swap_camp_plots(save_data& save, int plot_a, int plot_b)
{
    if(plot_a == plot_b || plot_a < 0 || plot_a >= 4 || plot_b < 0 || plot_b >= 4)
    {
        return;
    }
    int p[4];
    for(int q = 0; q < 4; ++q)
    {
        p[q] = quarter_plot(save, q);
    }
    for(int q = 0; q < 4; ++q)
    {
        if(p[q] == plot_a) p[q] = plot_b;
        else if(p[q] == plot_b) p[q] = plot_a;
    }
    save.camp_layout = 0x100 | (p[0]) | (p[1] << 2) | (p[2] << 4) | (p[3] << 6);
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

    save.active_hero = bn::clamp(save.active_hero, 0, 3);
    if(save.active_hero == 1) save.active_hero = 0;  // retired palette-swap slot -> Sky
    return save;
}

void store_save(const save_data& save)
{
    bn::sram::write(save);
}

}
