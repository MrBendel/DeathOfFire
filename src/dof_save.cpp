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

int hero_xp_for_level(int level)
{
    if(level <= 1) return 0;
    int lv = bn::clamp(level, 1, max_hero_level);
    int total = 0;
    for(int l = 1; l < lv; ++l)
    {
        total += 40 + (l - 1) * 25 + (l - 1) * (l - 1) * 5;
    }
    return total;
}

int hero_level_from_xp(int xp)
{
    if(xp <= 0) return 1;
    int lv = 1;
    while(lv < max_hero_level && xp >= hero_xp_for_level(lv + 1))
    {
        ++lv;
    }
    return lv;
}

int hero_level_cap(const save_data& save)
{
    int asc = bn::clamp(int(save.hero_ascension), 0, max_hero_ascension);
    return 10 + asc * 10;
}

int hero_level_capped(const save_data& save)
{
    return bn::min(hero_level_from_xp(save.hero_xp), hero_level_cap(save));
}

bool can_ascend_hero(const save_data& save)
{
    return int(save.hero_ascension) < max_hero_ascension &&
           hero_level_capped(save) >= hero_level_cap(save);
}

int ascension_cost(const save_data& save)
{
    static constexpr int costs[max_hero_ascension] = { 30, 60, 100, 150 };
    int asc = int(save.hero_ascension);
    if(asc < 0 || asc >= max_hero_ascension) return 0;
    return costs[asc];
}

bool ascend_hero(save_data& save)
{
    if(! can_ascend_hero(save)) return false;
    int cost = ascension_cost(save);
    if(save.embers < cost) return false;
    save.embers -= cost;
    save.hero_ascension = static_cast<unsigned char>(save.hero_ascension + 1);
    save.hero_level = hero_level_capped(save);
    return true;
}

int hero_max_hp_bonus(int level)
{
    int lv = bn::clamp(level, 1, max_hero_level);
    return (lv - 1) * 8;
}

int hero_atk_bonus(int level)
{
    int lv = bn::clamp(level, 1, max_hero_level);
    return (lv - 1) / 3;
}

int hero_def_bonus(int level)
{
    int lv = bn::clamp(level, 1, max_hero_level);
    return (lv - 1) / 2;
}

int add_hero_xp(save_data& save, int xp)
{
    if(xp <= 0) return 0;
    int before = hero_level_capped(save);
    save.hero_xp = bn::min(999999, bn::max(0, save.hero_xp) + xp);
    save.hero_level = hero_level_capped(save);
    return bn::max(0, save.hero_level - before);
}

int hero_stat_rank(const save_data& save, hero_stat stat)
{
    int idx = int(stat);
    if(idx < 0 || idx >= hero_stat_count) return 0;
    return bn::clamp(int(save.hero_stats[idx]), 0, hero_level_cap(save));
}

int hero_sub_rank(const save_data& save, hero_sub_stat sub)
{
    int idx = int(sub);
    if(idx < 0 || idx >= hero_sub_stat_count) return 0;
    return bn::clamp(int(save.hero_sub[idx]), 0, 60);
}

int spent_stat_points(const save_data& save)
{
    int sum = 0;
    for(int i = 0; i < hero_stat_count; ++i)
    {
        sum += hero_stat_rank(save, hero_stat(i));
    }
    return sum;
}

int unspent_stat_points(const save_data& save)
{
    int lv = hero_level_capped(save);
    int asc_bonus = bn::clamp(int(save.hero_ascension), 0, max_hero_ascension) * 2;
    int total = bn::max(0, (lv - 1) * 2 + asc_bonus);
    return bn::max(0, total - spent_stat_points(save));
}

bool invest_stat_point(save_data& save, hero_stat stat, unsigned seed,
                       hero_sub_stat* rolled_a, hero_sub_stat* rolled_b)
{
    int idx = int(stat);
    if(idx < 0 || idx >= hero_stat_count) return false;
    if(unspent_stat_points(save) <= 0) return false;
    int cap = hero_level_cap(save);
    int cur = hero_stat_rank(save, stat);
    if(cur >= cap) return false;
    save.hero_stats[idx] = static_cast<unsigned char>(cur + 1);

    // Roll 2 random sub-stat upgrades from the chosen core stat's pool!
    int pool_start = 0;
    int pool_len = 4;
    if(stat == hero_stat::attack)       { pool_start = int(hero_sub_stat::atk_power); pool_len = 4; }
    else if(stat == hero_stat::defense) { pool_start = int(hero_sub_stat::def_armor); pool_len = 3; }
    else if(stat == hero_stat::agility) { pool_start = int(hero_sub_stat::agi_move);  pool_len = 4; }
    else                                { pool_start = int(hero_sub_stat::vit_hp);    pool_len = 2; }

    unsigned r1 = seed * 1664525u + 1013904223u;
    unsigned r2 = r1 * 1664525u + 1013904223u;
    int sub_a = pool_start + int((r1 >> 16) % unsigned(pool_len));
    int sub_b = pool_start + int((r2 >> 16) % unsigned(pool_len));
    if(save.hero_sub[sub_a] < 60) ++save.hero_sub[sub_a];
    if(save.hero_sub[sub_b] < 60) ++save.hero_sub[sub_b];
    if(rolled_a) *rolled_a = hero_sub_stat(sub_a);
    if(rolled_b) *rolled_b = hero_sub_stat(sub_b);
    return true;
}

void reset_stat_points(save_data& save)
{
    for(int i = 0; i < hero_stat_storage; ++i)
    {
        save.hero_stats[i] = 0;
    }
    for(int i = 0; i < hero_sub_stat_count; ++i)
    {
        save.hero_sub[i] = 0;
    }
}

int camp_xp_for_rank(int rank)
{
    static constexpr int thresholds[max_camp_rank] = {
        0, 25, 60, 110, 175, 255, 350, 460, 585, 725
    };
    return thresholds[bn::clamp(rank, 1, max_camp_rank) - 1];
}

int camp_rank(const save_data& save)
{
    int by_stoke = 1 + bn::clamp(save.camp_level, 0, max_camp_rank - 1);
    int by_xp = 1;
    int xp = bn::max(0, save.camp_xp);
    while(by_xp < max_camp_rank && xp >= camp_xp_for_rank(by_xp + 1))
    {
        ++by_xp;
    }
    int r = bn::max(by_stoke, by_xp);
    // Preserve milestone floor for veteran saves
    int upgrades = save.up_hp + save.up_damage + save.up_dash;
    if(save.wins > 0 || upgrades >= 4 || save.heat > 0)
    {
        r = bn::max(r, 7);
    }
    else if(upgrades >= 2 || save.runs >= 3)
    {
        r = bn::max(r, 4);
    }
    return bn::clamp(r, 1, max_camp_rank);
}

int camp_tier(const save_data& save)
{
    int r = camp_rank(save);
    if(r >= 7) return 3;
    if(r >= 4) return 2;
    if(r >= 2) return 1;
    return 0;
}

int camp_stoke_cost(int current_rank)
{
    static constexpr int costs[max_camp_rank - 1] = {
        15, 25, 40, 60, 85, 115, 150, 190, 240
    };
    if(current_rank < 1 || current_rank >= max_camp_rank)
    {
        return 0;
    }
    return costs[current_rank - 1];
}

int camp_hp_bonus(const save_data& save)
{
    return (camp_rank(save) - 1) * 5;
}

int camp_xp_pct(const save_data& save)
{
    return (camp_rank(save) - 1) * 5;
}

int camp_ember_pct(const save_data& save)
{
    return (camp_rank(save) - 1) * 5;
}

int add_camp_xp(save_data& save, int xp)
{
    if(xp <= 0) return 0;
    int before = camp_rank(save);
    save.camp_xp = bn::min(999999, bn::max(0, save.camp_xp) + xp);
    int after = camp_rank(save);
    if(after - 1 > save.camp_level)
    {
        save.camp_level = after - 1;
    }
    return bn::max(0, after - before);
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

    save.active_hero = bn::clamp(save.active_hero, 0, 5);
    if(save.active_hero == 1) save.active_hero = 0;  // retired palette-swap slot -> Sky
    if(save.hero_xp < 0 || save.hero_xp > 999999) save.hero_xp = 0;
    if(save.hero_ascension > max_hero_ascension) save.hero_ascension = 0;
    save.hero_level = hero_level_capped(save);
    if(save.camp_xp < 0 || save.camp_xp > 999999) save.camp_xp = 0;
    if(save.camp_level < 0 || save.camp_level >= max_camp_rank) save.camp_level = 0;
    int cap = hero_level_cap(save);
    for(int i = 0; i < hero_stat_storage; ++i)
    {
        if(i >= hero_stat_count || save.hero_stats[i] > cap) save.hero_stats[i] = 0;
    }
    for(int i = 0; i < hero_sub_stat_count; ++i)
    {
        if(save.hero_sub[i] > 60) save.hero_sub[i] = 0;
    }
    return save;
}

void store_save(const save_data& save)
{
    bn::sram::write(save);
}

}
