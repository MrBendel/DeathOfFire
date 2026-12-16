#include "dof_gear.h"

#include "bn_math.h"
#include "bn_string.h"

namespace dof
{

gear_probe_t gear_probe;

namespace
{
    struct stat_def
    {
        const char* text;   // after the value: "+9% damage"
        uint8_t lo;
        uint8_t hi;
        bool percent;
        uint8_t slots;      // bit per gear_slot
    };

    constexpr uint8_t weapon = 1 << int(gear_slot::weapon);
    constexpr uint8_t armour = 1 << int(gear_slot::armour);
    constexpr uint8_t charm = 1 << int(gear_slot::charm);
    constexpr uint8_t ring = 1 << int(gear_slot::ring);

    constexpr stat_def stat_defs[int(gear_stat::count)] = {
        { "damage", 5, 15, true, weapon | ring },
        { "critical", 3, 8, true, weapon | charm | ring },
        { "max health", 1, 1, false, armour },
        { "block", 4, 8, true, armour },
        { "move speed", 3, 8, true, armour | ring },
        { "dash recharge", 5, 15, true, ring },
        { "knife damage", 10, 30, true, charm },
        { "Embers found", 5, 15, true, charm | ring },
        { "kills", 15, 25, false, weapon | armour | ring },   // "Heal 1 per 20 kills"
    };

    constexpr const char* base_names[gear_slot_count][3] = {
        { "Ember Brand", "Ash Saber", "Pyre Cleaver" },
        { "Soot Jerkin", "Cinder Mail", "Ash Cloak" },
        { "Spark Idol", "Kindle Charm", "Coal Amulet" },
        { "Ember Band", "Ash Loop", "Flint Signet" },
    };

    bool better_is_lower(gear_stat stat)
    {
        return stat == gear_stat::heal_kills;
    }
}

int gear_item::value(gear_stat stat) const
{
    for(int i = 0; i < affix_count; ++i)
    {
        if(affixes[i].stat == stat)
        {
            return affixes[i].value;
        }
    }

    return 0;
}

gear_rarity roll_gear_rarity(bn::random& rng, bool from_chest)
{
    int r = rng.get_int(100);

    if(from_chest)
    {
        return r < 40 ? gear_rarity::rare : gear_rarity::magic;
    }

    return r < 30 ? gear_rarity::magic : gear_rarity::common;
}

gear_item roll_gear(bn::random& rng, gear_rarity rarity, gear_slot slot)
{
    gear_item item;
    item.slot = slot == gear_slot::count ? gear_slot(rng.get_int(gear_slot_count)) : slot;
    item.rarity = rarity;
    item.base = uint8_t(rng.get_int(3));

    gear_stat pool[int(gear_stat::count)];
    int pool_count = 0;
    uint8_t bit = uint8_t(1 << int(item.slot));

    for(int i = 0; i < int(gear_stat::count); ++i)
    {
        if(stat_defs[i].slots & bit)
        {
            pool[pool_count++] = gear_stat(i);
        }
    }

    int wanted = bn::min(int(rarity) + 1, pool_count);

    for(int i = 0; i < wanted; ++i)
    {
        int pick = rng.get_int(pool_count);
        gear_stat stat = pool[pick];
        pool[pick] = pool[--pool_count];
        const stat_def& def = stat_defs[int(stat)];
        int value = def.lo + rng.get_int(def.hi - def.lo + 1);
        item.affixes[item.affix_count++] = gear_affix{ stat, uint8_t(value) };
    }

    return item;
}

const char* gear_rarity_name(gear_rarity rarity)
{
    switch(rarity)
    {
    case gear_rarity::magic: return "Magic";
    case gear_rarity::rare: return "Rare";
    default: return "Common";
    }
}

const char* gear_slot_name(gear_slot slot)
{
    switch(slot)
    {
    case gear_slot::weapon: return "Weapon";
    case gear_slot::armour: return "Armour";
    case gear_slot::charm: return "Charm";
    case gear_slot::ring: return "Ring";
    default: return "";
    }
}

bn::string<40> gear_name(const gear_item& item)
{
    bn::string<40> name = gear_rarity_name(item.rarity);
    name += " ";
    name += base_names[int(item.slot)][item.base % 3];
    return name;
}

bn::string<40> gear_affix_line(const gear_affix& affix, const gear_item* compare)
{
    const stat_def& def = stat_defs[int(affix.stat)];
    bn::string<40> line;

    if(affix.stat == gear_stat::heal_kills)
    {
        line = "Heal 1 per ";
        line += bn::to_string<4>(affix.value);
        line += " ";
        line += def.text;
    }
    else
    {
        line = "+";
        line += bn::to_string<4>(affix.value);
        if(def.percent)
        {
            line += "%";
        }
        line += " ";
        line += def.text;
    }

    if(compare && compare->valid())
    {
        int old = compare->value(affix.stat);

        if(old == 0)
        {
            line += " (new)";
        }
        else
        {
            int delta = int(affix.value) - old;
            if(better_is_lower(affix.stat))
            {
                delta = -delta;
            }
            if(delta != 0)
            {
                line += delta > 0 ? " (+" : " (-";
                line += bn::to_string<4>(bn::abs(delta));
                line += ")";
            }
            else
            {
                line += " (=)";
            }
        }
    }

    return line;
}

int gear_salvage_embers(const gear_item& item)
{
    switch(item.rarity)
    {
    case gear_rarity::magic: return 4;
    case gear_rarity::rare: return 8;
    default: return 2;
    }
}

gear_stats gear_totals(const gear_item* worn, int count)
{
    gear_stats totals;

    for(int i = 0; i < count; ++i)
    {
        const gear_item& item = worn[i];

        if(! item.valid())
        {
            continue;
        }

        for(int a = 0; a < item.affix_count; ++a)
        {
            int& total = totals.values[int(item.affixes[a].stat)];
            int value = item.affixes[a].value;

            if(item.affixes[a].stat == gear_stat::heal_kills)
            {
                total = total == 0 ? value : bn::min(total, value);
            }
            else
            {
                total += value;
            }
        }
    }

    return totals;
}

}
