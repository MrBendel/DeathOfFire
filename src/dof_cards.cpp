#include "dof_cards.h"

#include "bn_common.h"
#include "bn_sram.h"
#include "bn_algorithm.h"
#include "bn_string.h"

namespace dof
{

card_probe_t card_probe;

namespace
{
    constexpr char cards_tag[8] = "DOFCRD1";

    // The card collection lives after save_data in SRAM, so adding cards
    // didn't reset anyone's Embers or Heat.
    constexpr int cards_offset = 512;

    enum : uint8_t { common, uncommon, rare, epic, ultra };
    enum : uint8_t { boons_sheet, relics_sheet };

    // The first set: ten basic stat cards, Common to Epic (docs/CARDS.md).
    // Icons are stand-ins from the boon and relic sheets until card art.
    constexpr card_kind_def kinds[] = {
        { "Swift Feet",   card_stat::move,          common, epic, { 3, 6, 10, 15, 0 },    boons_sheet, 1 },
        { "Quick Dash",   card_stat::dash_speed,    common, epic, { 5, 10, 15, 20, 0 },   boons_sheet, 3 },
        { "Long Dash",    card_stat::dash_length,   common, epic, { 8, 15, 22, 30, 0 },   boons_sheet, 4 },
        { "Quick Breath", card_stat::dash_recharge, common, epic, { 8, 15, 22, 30, 0 },   boons_sheet, 5 },
        { "Sharp Edge",   card_stat::damage,        common, epic, { 5, 10, 15, 25, 0 },   boons_sheet, 0 },
        { "Keen Eye",     card_stat::crit,          common, epic, { 3, 6, 10, 15, 0 },    boons_sheet, 6 },
        { "Thick Hide",   card_stat::max_hp,        common, epic, { 1, 1, 2, 3, 0 },      boons_sheet, 2 },
        { "Iron Skin",    card_stat::block,         common, epic, { 4, 8, 12, 16, 0 },    relics_sheet, 5 },
        { "Sure Throw",   card_stat::knife,         common, epic, { 25, 50, 75, 100, 0 }, boons_sheet, 7 },
        { "Ember Sense",  card_stat::embers,        common, epic, { 5, 10, 15, 25, 0 },   boons_sheet, 8 },
    };

    constexpr int kinds_count = int(sizeof(kinds) / sizeof(kinds[0]));

    constexpr const char* tier_names[card_tier_count] = { "Common", "Uncommon", "Rare", "Epic", "Ultra-rare" };

    // Chance of each tier, in tenths of a percent, by depth band: rooms 1-4,
    // 5-8, 9-12, 13-16, 17+ (Teamfight Tactics style shop odds).
    constexpr int tier_odds[5][card_tier_count] = {
        { 800, 180, 20, 0, 0 },
        { 700, 240, 50, 10, 0 },
        { 620, 280, 80, 18, 2 },
        { 560, 300, 110, 27, 3 },
        { 500, 320, 130, 45, 5 },
    };

    // Luck protection (Slay the Spire style), tenths of a point: starts at
    // -3, +1 for every Common or Uncommon, up to +25, reset by Rare or better.
    constexpr int luck_start = -30;
    constexpr int luck_step = 10;
    constexpr int luck_cap = 250;

    constexpr int copies_to_combine[card_tier_count] = { 3, 4, 5, 0, 0 };

    BN_DATA_EWRAM_BSS card_collection collection;

    bool tag_ok()
    {
        for(int i = 0; i < 8; ++i)
        {
            if(collection.tag[i] != cards_tag[i])
            {
                return false;
            }
        }

        return true;
    }

    void reset_collection()
    {
        for(int k = 0; k < max_card_kinds; ++k)
        {
            for(int t = 0; t < card_tier_count; ++t)
            {
                collection.counts[k][t] = 0;
            }
        }
        collection.found_total = 0;
        for(int i = 0; i < 8; ++i)
        {
            collection.tag[i] = cards_tag[i];
        }
        collection.luck = luck_start;
        collection.slots = start_hand_slots;
        for(int i = 0; i < max_hand_slots; ++i)
        {
            collection.hand_kinds[i] = 255;
        }
        collection.hand_chosen = 0;
        collection.unlocked = uint8_t(kinds_count);
    }

    int card_value(card_id card)
    {
        return kinds[card.kind].values[card.tier];
    }
}

int card_kind_count()
{
    return kinds_count;
}

const card_kind_def& card_kind(int kind)
{
    return kinds[bn::clamp(kind, 0, kinds_count - 1)];
}

const char* card_tier_name(int tier)
{
    return tier_names[bn::clamp(tier, 0, card_tier_count - 1)];
}

void load_cards()
{
    bn::sram::read_offset(collection, cards_offset);

    if(! tag_ok())
    {
        reset_collection();
        store_cards();
    }

    collection.slots = uint8_t(bn::clamp(int(collection.slots), start_hand_slots, max_hand_slots));
    collection.unlocked = uint8_t(bn::clamp(int(collection.unlocked), 1, kinds_count));
    card_probe.found_total = collection.found_total;
}

void store_cards()
{
    bn::sram::write_offset(collection, cards_offset);
}

const card_collection& cards()
{
    return collection;
}

int card_best_tier(int kind)
{
    for(int tier = card_tier_count - 1; tier >= 0; --tier)
    {
        if(collection.counts[kind][tier])
        {
            return tier;
        }
    }

    return -1;
}

int card_count(card_id card)
{
    return card.valid() ? collection.counts[card.kind][card.tier] : 0;
}

namespace
{
    void probe_hand(const card_hand& hand)
    {
        card_probe.hand_size = hand.size;
        for(int i = 0; i < max_hand_slots; ++i)
        {
            card_probe.hand_kinds[i] = i < hand.size ? hand.cards[i].kind : -1;
            card_probe.hand_tiers[i] = i < hand.size ? hand.cards[i].tier : -1;
        }
    }
}

int owned_cards(card_id (&out)[max_card_kinds])
{
    int count = 0;

    // Best tier first; ties keep the card list's order.
    for(int tier = card_tier_count - 1; tier >= 0; --tier)
    {
        for(int kind = 0; kind < kinds_count; ++kind)
        {
            if(card_best_tier(kind) == tier)
            {
                out[count++] = card_id{ uint8_t(kind), uint8_t(tier) };
            }
        }
    }

    return count;
}

card_hand best_hand()
{
    card_hand hand;
    int slots = bn::min(int(collection.slots), max_hand_slots);
    card_id owned[max_card_kinds];
    int count = owned_cards(owned);

    for(int i = 0; i < count && hand.size < slots; ++i)
    {
        hand.cards[hand.size++] = owned[i];
    }

    probe_hand(hand);
    return hand;
}

card_hand chosen_hand()
{
    if(collection.hand_chosen != 1)
    {
        return best_hand();
    }

    card_hand hand;
    int slots = bn::min(int(collection.slots), max_hand_slots);

    for(int i = 0; i < max_hand_slots && hand.size < slots; ++i)
    {
        int kind = collection.hand_kinds[i];
        if(kind >= kinds_count)
        {
            continue;
        }

        int tier = card_best_tier(kind);
        bool repeat = false;
        for(int j = 0; j < hand.size; ++j)
        {
            repeat = repeat || hand.cards[j].kind == kind;
        }
        if(tier >= 0 && ! repeat)
        {
            hand.cards[hand.size++] = card_id{ uint8_t(kind), uint8_t(tier) };
        }
    }

    probe_hand(hand);
    return hand;
}

void choose_hand(const card_hand& hand)
{
    for(int i = 0; i < max_hand_slots; ++i)
    {
        collection.hand_kinds[i] = i < hand.size ? hand.cards[i].kind : 255;
    }
    collection.hand_chosen = 1;
    store_cards();
    probe_hand(hand);
}

card_totals hand_totals(const card_hand& hand)
{
    card_totals totals;

    for(int i = 0; i < hand.size; ++i)
    {
        card_id card = hand.cards[i];
        int value = card_value(card);

        switch(kinds[card.kind].stat)
        {
        case card_stat::move: totals.gear.values[int(gear_stat::move)] += value; break;
        case card_stat::dash_speed: totals.dash_speed += value; break;
        case card_stat::dash_length: totals.dash_length += value; break;
        case card_stat::dash_recharge: totals.gear.values[int(gear_stat::dash_recharge)] += value; break;
        case card_stat::damage: totals.gear.values[int(gear_stat::damage)] += value; break;
        case card_stat::crit: totals.gear.values[int(gear_stat::crit)] += value; break;
        case card_stat::max_hp: totals.gear.values[int(gear_stat::max_hp)] += value; break;
        case card_stat::block: totals.gear.values[int(gear_stat::defence)] += value; break;
        case card_stat::knife: totals.gear.values[int(gear_stat::knife)] += value; break;
        case card_stat::embers: totals.gear.values[int(gear_stat::embers)] += value; break;
        default: break;
        }
    }

    return totals;
}

card_id roll_card(bn::random& rng, int room, const card_hand& hand, int at_least)
{
    // Tier: the depth band's odds with the luck bonus moved from Common and
    // Uncommon onto Rare and better, in proportion.
    int odds[card_tier_count];
    const int* band = tier_odds[bn::clamp((room - 1) / 4, 0, 4)];
    int high = 0;
    int low = band[common] + band[uncommon];
    for(int t = 0; t < card_tier_count; ++t)
    {
        odds[t] = band[t] * 100;    // hundredths of a tenth, so shares stay whole
        if(t >= rare) high += band[t];
    }

    int bonus = bn::max(int(collection.luck), -high + 1);   // tenths of a percent
    if(high > 0)
    {
        for(int t = rare; t < card_tier_count; ++t)
        {
            odds[t] += bonus * 100 * band[t] / high;
        }
        for(int t = common; t <= uncommon; ++t)
        {
            odds[t] -= bonus * 100 * band[t] / low;
        }
    }

    for(int t = 0; t < at_least && t < card_tier_count; ++t)
    {
        odds[t] = 0;
    }

    int total = 0;
    for(int t = 0; t < card_tier_count; ++t)
    {
        odds[t] = bn::max(odds[t], 0);
        total += odds[t];
    }

    int tier = card_tier_count - 1;
    if(total > 0)
    {
        int r = rng.get_int(total);
        for(int t = 0; t < card_tier_count; ++t)
        {
            if(r < odds[t])
            {
                tier = t;
                break;
            }
            r -= odds[t];
        }
    }

    // Only kinds that exist at this tier; if none does, the best that does.
    int pool = collection.unlocked;
    bool any = false;
    while(! any)
    {
        for(int k = 0; k < pool && ! any; ++k)
        {
            any = kinds[k].lowest_tier <= tier && tier <= kinds[k].highest_tier;
        }
        if(! any)
        {
            --tier;
            if(tier < 0)
            {
                return card_id();
            }
        }
    }

    if(tier >= rare)
    {
        collection.luck = luck_start;
    }
    else
    {
        collection.luck = int16_t(bn::min(collection.luck + luck_step, luck_cap));
    }

    // Kind: hand x2.5, already at its top tier x0.15 (weights in tenths).
    int weights[kinds_count];
    int weight_total = 0;
    for(int k = 0; k < pool; ++k)
    {
        int w = 0;
        if(kinds[k].lowest_tier <= tier && tier <= kinds[k].highest_tier)
        {
            w = 10;
            for(int i = 0; i < hand.size; ++i)
            {
                if(hand.cards[i].kind == k)
                {
                    w = 25;
                }
            }
            if(card_best_tier(k) >= kinds[k].highest_tier)
            {
                w = bn::max(w * 15 / 100, 1);
            }
        }
        weights[k] = w;
        weight_total += w;
    }

    int r = rng.get_int(weight_total);
    for(int k = 0; k < pool; ++k)
    {
        if(r < weights[k])
        {
            card_probe.luck = collection.luck;
            return card_id{ uint8_t(k), uint8_t(tier) };
        }
        r -= weights[k];
    }

    return card_id();
}

void add_card(card_id card)
{
    if(! card.valid())
    {
        return;
    }

    uint8_t& count = collection.counts[card.kind][card.tier];
    if(count < 255)
    {
        ++count;
    }
    ++collection.found_total;
    store_cards();

    ++card_probe.found_run;
    ++card_probe.tier_counts[card.tier];
    card_probe.last_kind = card.kind;
    card_probe.last_tier = card.tier;
    card_probe.found_total = collection.found_total;
}

bn::string<32> card_title(card_id card)
{
    bn::string<32> title = card_tier_name(card.tier);
    title += " ";
    title += kinds[card.kind].name;
    return title;
}

bn::string<32> card_effect(card_id card)
{
    int value = card_value(card);
    bn::string<32> line = "+";
    line += bn::to_string<4>(value);

    switch(kinds[card.kind].stat)
    {
    case card_stat::move: line += "% run speed"; break;
    case card_stat::dash_speed: line += "% dash speed"; break;
    case card_stat::dash_length: line += "% dash distance"; break;
    case card_stat::dash_recharge: line += "% dash recharge"; break;
    case card_stat::damage: line += "% damage"; break;
    case card_stat::crit: line += "% critical"; break;
    case card_stat::max_hp: line += " max health"; break;
    case card_stat::block: line += "% block"; break;
    case card_stat::knife: line += "% knife damage"; break;
    case card_stat::embers: line += "% Embers"; break;
    default: break;
    }

    return line;
}

int card_copies_to_combine(int tier)
{
    return copies_to_combine[bn::clamp(tier, 0, card_tier_count - 1)];
}

bn::string<32> card_progress(card_id card)
{
    const card_kind_def& def = kinds[card.kind];
    int need = card_copies_to_combine(card.tier);
    if(card.tier >= def.highest_tier || need == 0)
    {
        return "Top tier";
    }

    bn::string<32> line = bn::to_string<4>(bn::min(card_count(card), need));
    line += "/";
    line += bn::to_string<4>(need);
    line += " to ";
    line += card_tier_name(card.tier + 1);
    return line;
}

}
