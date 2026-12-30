#ifndef DOF_GEAR_H
#define DOF_GEAR_H

// Gear (docs/GEAR.md): four slots, items with a rarity and 1-3 random stats.
// Pure logic, no sprites: rolls, names, stat lines and the combined totals.
// First slice: Common, Magic and Rare. Legendaries, Flame-touched items and
// heirlooms come later.

#include "bn_random.h"
#include "bn_string.h"

namespace dof
{
    enum class gear_slot : uint8_t
    {
        weapon,
        armour,
        charm,
        ring,
        count
    };

    enum class gear_rarity : uint8_t
    {
        common,
        magic,
        rare,
        count
    };

    enum class gear_stat : uint8_t
    {
        damage,         // +% damage from slash and dash hits
        crit,           // % chance a hit deals double
        max_hp,         // + max health
        defence,        // % chance to shrug off a hit
        move,           // +% run speed
        dash_recharge,  // % faster dash recharge
        knife,          // +% projectile damage
        embers,         // +% Embers picked up
        heal_kills,     // heal 1 every N kills (lower is better)
        count
    };

    struct gear_affix
    {
        gear_stat stat = gear_stat::count;
        uint8_t value = 0;
    };

    struct gear_item
    {
        gear_slot slot = gear_slot::count;
        gear_rarity rarity = gear_rarity::common;
        uint8_t base = 0;           // which base name for the slot
        uint8_t affix_count = 0;
        gear_affix affixes[3];

        [[nodiscard]] bool valid() const
        {
            return slot != gear_slot::count;
        }

        // The item's value for a stat, 0 if it doesn't have it.
        [[nodiscard]] int value(gear_stat stat) const;
    };

    // Everything worn, added up. heal_kills is the best (lowest) N, 0 for none.
    struct gear_stats
    {
        int values[int(gear_stat::count)] = {};

        [[nodiscard]] int operator[](gear_stat stat) const
        {
            return values[int(stat)];
        }
    };

    constexpr int gear_slot_count = int(gear_slot::count);

    // Rolls rarity: chest drops are Magic or better, enemy drops Common or Magic.
    [[nodiscard]] gear_rarity roll_gear_rarity(bn::random& rng, bool from_chest);

    // Rolls a whole item: a random slot (or the given one), stats by rarity.
    [[nodiscard]] gear_item roll_gear(bn::random& rng, gear_rarity rarity, gear_slot slot = gear_slot::count);

    // "Rare Ring: Ember Band"
    [[nodiscard]] bn::string<40> gear_name(const gear_item& item);

    [[nodiscard]] const char* gear_rarity_name(gear_rarity rarity);
    [[nodiscard]] const char* gear_slot_name(gear_slot slot);

    // "+9% damage". With compare (the item worn in that slot), adds "(+4)",
    // "(-2)" or "(new)" against it.
    [[nodiscard]] bn::string<40> gear_affix_line(const gear_affix& affix, const gear_item* compare = nullptr);

    // Embers for salvaging an item.
    [[nodiscard]] int gear_salvage_embers(const gear_item& item);

    // Combined stats of the worn items.
    [[nodiscard]] gear_stats gear_totals(const gear_item* worn, int count);

    // Read by the test harness.
    struct gear_probe_t
    {
        int equipped[gear_slot_count];  // rarity + 1 per slot, 0 when empty
        int stats[int(gear_stat::count)];
        int drops;
        int popups;
        int salvaged;
        int crits;
        int blocks;
    };

    extern gear_probe_t gear_probe;
}

#endif
