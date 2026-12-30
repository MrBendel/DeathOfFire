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

    using cs = card_stat;

    // The first set: ten basic stat cards, Common to Epic, and the first
    // fusion card (docs/CARD_PROGRESSION.md). The main stat grows with level
    // whatever the rarity; Uncommon, Rare and Epic each add an attribute;
    // levels 5 and 9 add one each once awakened with gems. Each kind's icon
    // is its frame in graphics/card_icons.bmp, so new kinds go at the end of
    // this list (docs/art/CARD_ART.md). Numbers are placeholders.
    constexpr card_kind_def kinds[] = {
        { "Swift Feet",   cs::move,          common, epic, 30, 15,
          { { cs::dash_recharge, 5 }, { cs::dash_length, 5 }, { cs::move, 5 } },
          { { cs::dash_recharge, 5 }, { cs::move, 5 } }, false },
        { "Quick Dash",   cs::dash_speed,    common, epic, 50, 20,
          { { cs::dash_length, 5 }, { cs::dash_recharge, 5 }, { cs::dash_speed, 5 } },
          { { cs::dash_length, 5 }, { cs::block, 3 } }, false },
        { "Long Dash",    cs::dash_length,   common, epic, 80, 20,
          { { cs::dash_speed, 5 }, { cs::damage, 5 }, { cs::dash_recharge, 8 } },
          { { cs::dash_speed, 5 }, { cs::dash_recharge, 5 } }, false },
        { "Quick Breath", cs::dash_recharge, common, epic, 80, 20,
          { { cs::move, 3 }, { cs::dash_speed, 5 }, { cs::dash_recharge, 8 } },
          { { cs::move, 3 }, { cs::dash_recharge, 8 } }, false },
        { "Sharp Edge",   cs::damage,        common, epic, 50, 20,
          { { cs::crit, 2 }, { cs::crit, 3 }, { cs::damage, 5 } },
          { { cs::crit, 3 }, { cs::damage, 5 } }, false },
        { "Keen Eye",     cs::crit,          common, epic, 30, 15,
          { { cs::damage, 3 }, { cs::damage, 5 }, { cs::crit, 3 } },
          { { cs::crit, 2 }, { cs::damage, 5 } }, false },
        { "Thick Hide",   cs::max_hp,        common, epic, 10, 2,
          { { cs::block, 2 }, { cs::block, 3 }, { cs::max_hp, 1 } },
          { { cs::block, 3 }, { cs::max_hp, 1 } }, false },
        { "Iron Skin",    cs::block,         common, epic, 40, 15,
          { { cs::block, 2 }, { cs::max_hp, 1 }, { cs::block, 3 } },
          { { cs::block, 3 }, { cs::block, 3 } }, false },
        { "Sure Throw",   cs::knife,         common, epic, 250, 50,
          { { cs::damage, 3 }, { cs::knife, 10 }, { cs::crit, 3 } },
          { { cs::projectile, 1 }, { cs::projectile, 1 } }, false },
        { "Ember Sense",  cs::embers,        common, epic, 50, 20,
          { { cs::move, 3 }, { cs::embers, 5 }, { cs::max_hp, 1 } },
          { { cs::embers, 5 }, { cs::block, 3 } }, false },
        // Fusion only: Sharp Edge + Keen Eye, both level 5 or more.
        { "Bladesong",    cs::damage,        ultra, ultra, 50, 20,
          { { cs::crit, 5 }, { cs::knife, 10 }, { cs::damage, 5 } },
          { { cs::crit, 3 }, { cs::damage, 5 } }, true },
    };

    constexpr fusion_recipe recipes[] = {
        { 4, 5, 10, ultra, 5 },     // Sharp Edge + Keen Eye -> Bladesong
    };

    // Growth one spare copy gives, by rarity, and Embers for scrapping one.
    constexpr int copy_growth[card_tier_count] = { 20, 40, 75, 120, 200 };
    constexpr int scrap_embers[card_tier_count] = { 1, 3, 8, 20, 50 };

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

    BN_DATA_EWRAM_BSS card_collection collection;
    BN_DATA_EWRAM_BSS card_training train;

    constexpr char training_tag[8] = "DOFTRN1";

    // After the collection in SRAM, with room for it to grow.
    constexpr int training_offset = 4096;
    static_assert(cards_offset + int(sizeof(card_collection)) <= training_offset);
    static_assert(training_offset + int(sizeof(card_training)) <= 32 * 1024);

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

    bool training_tag_ok()
    {
        for(int i = 0; i < 8; ++i)
        {
            if(train.tag[i] != training_tag[i])
            {
                return false;
            }
        }

        return true;
    }

    // Fresh training for a collection: every card at level 1, no gems, and
    // the hand's cards at their best rarity (the hand used to be by kind).
    void reset_training()
    {
        for(int i = 0; i < 8; ++i)
        {
            train.tag[i] = training_tag[i];
        }
        for(int k = 0; k < max_card_kinds; ++k)
        {
            for(int t = 0; t < card_tier_count; ++t)
            {
                train.level[k][t] = 1;
                train.growth[k][t] = 0;
                train.awakened[k][t] = 0;
            }
        }
        train.gems = 0;
        for(int i = 0; i < max_hand_slots; ++i)
        {
            int kind = collection.hand_kinds[i];
            train.hand_tiers[i] = kind < kinds_count && card_best_tier(kind) >= 0 ? uint8_t(card_best_tier(kind)) : 255;
        }
        train.version = 1;
        train.reserved = 0;
    }

    void store_training()
    {
        bn::sram::write_offset(train, training_offset);
        card_probe.gems = train.gems;
    }

    // A card's training goes back to the start (its last trained copy left).
    void reset_card(card_id card)
    {
        train.level[card.kind][card.tier] = 1;
        train.growth[card.kind][card.tier] = 0;
        train.awakened[card.kind][card.tier] = 0;
    }

    int stat_sum(card_id card, card_stat stat, int level)
    {
        // Main stat in whole units, then attributes of the same stat.
        int total = kinds[card.kind].stat == stat ? card_main_value(card, level) : 0;
        card_attribute attributes[5];
        int count = card_attributes(card, attributes);
        for(int i = 0; i < count; ++i)
        {
            if(! attributes[i].locked && attributes[i].trait.stat == stat)
            {
                total += attributes[i].trait.value;
            }
        }
        return total;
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

    bn::sram::read_offset(train, training_offset);
    if(! training_tag_ok())
    {
        reset_training();
        store_training();
    }
    for(int k = 0; k < kinds_count; ++k)
    {
        for(int t = 0; t < card_tier_count; ++t)
        {
            train.level[k][t] = uint8_t(bn::clamp(int(train.level[k][t]), 1, card_max_level));
            int a = train.awakened[k][t];
            train.awakened[k][t] = uint8_t(a >= 9 ? 9 : a >= 5 ? 5 : 0);
        }
    }
    train.gems = bn::max(train.gems, int32_t(0));
    card_probe.gems = train.gems;
}

void store_cards()
{
    bn::sram::write_offset(collection, cards_offset);
}

const card_collection& cards()
{
    return collection;
}

const card_training& training()
{
    return train;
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

int owned_card_list(card_id (&out)[max_owned_cards])
{
    int count = 0;

    for(int tier = card_tier_count - 1; tier >= 0; --tier)
    {
        for(int kind = 0; kind < kinds_count && count < max_owned_cards; ++kind)
        {
            if(collection.counts[kind][tier])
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

        // The rarity chosen at camp while it's owned (it can be fused away),
        // otherwise the best one owned.
        int tier = train.hand_tiers[i];
        if(tier >= card_tier_count || ! collection.counts[kind][tier])
        {
            tier = card_best_tier(kind);
        }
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
        train.hand_tiers[i] = i < hand.size ? hand.cards[i].tier : 255;
    }
    collection.hand_chosen = 1;
    store_cards();
    store_training();
    probe_hand(hand);
}

card_totals hand_totals(const card_hand& hand)
{
    card_totals totals;

    for(int i = 0; i < hand.size; ++i)
    {
        card_id card = hand.cards[i];
        int level = card_level(card);
        auto add = [&](card_stat stat, int value)
        {
            switch(stat)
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
            case card_stat::projectile: totals.projectiles = bn::min(totals.projectiles + value, max_extra_projectiles); break;
            case card_stat::embers: totals.gear.values[int(gear_stat::embers)] += value; break;
            default: break;
            }
        };

        for(int stat = 0; stat < int(card_stat::count); ++stat)
        {
            int value = stat_sum(card, card_stat(stat), level);
            if(value)
            {
                add(card_stat(stat), value);
            }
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
            any = ! kinds[k].fusion_only && kinds[k].lowest_tier <= tier && tier <= kinds[k].highest_tier;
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
        if(! kinds[k].fusion_only && kinds[k].lowest_tier <= tier && tier <= kinds[k].highest_tier)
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

bn::string<24> card_trait_text(card_trait trait)
{
    bn::string<24> line = "+";
    line += bn::to_string<4>(trait.value);

    switch(trait.stat)
    {
    case card_stat::move: line += "% run speed"; break;
    case card_stat::dash_speed: line += "% dash speed"; break;
    case card_stat::dash_length: line += "% dash length"; break;
    case card_stat::dash_recharge: line += "% recharge"; break;
    case card_stat::damage: line += "% damage"; break;
    case card_stat::crit: line += "% critical"; break;
    case card_stat::max_hp: line += trait.value == 1 ? " heart" : " hearts"; break;
    case card_stat::block: line += "% dodge"; break;
    case card_stat::knife: line += "% shot damage"; break;
    case card_stat::projectile: line += trait.value == 1 ? " projectile" : " projectiles"; break;
    case card_stat::embers: line += "% Embers"; break;
    default: break;
    }

    return line;
}

bn::string<32> card_effect_at(card_id card, int level)
{
    bn::string<32> line;
    line += card_trait_text(card_trait{ kinds[card.kind].stat, uint8_t(card_main_value(card, level)) });
    return line;
}

bn::string<32> card_effect(card_id card)
{
    return card_effect_at(card, card_level(card));
}

bn::string<32> card_progress(card_id card)
{
    bn::string<32> line = "Lv ";
    line += bn::to_string<4>(card_level(card));
    int spares = card_spares(card);
    if(spares > 0)
    {
        line += "  ";
        line += bn::to_string<4>(spares);
        line += " spare";
    }
    return line;
}

// ---- Training ----

int card_level(card_id card)
{
    return card.valid() ? train.level[card.kind][card.tier] : 1;
}

int card_growth(card_id card)
{
    return card.valid() ? train.growth[card.kind][card.tier] : 0;
}

int card_awakened(card_id card)
{
    return card.valid() ? train.awakened[card.kind][card.tier] : 0;
}

int card_spares(card_id card)
{
    return bn::max(card_count(card) - 1, 0);
}

int card_growth_needed(int level)
{
    return 20 + 10 * level;
}

int card_copy_growth(int tier)
{
    return copy_growth[bn::clamp(tier, 0, card_tier_count - 1)];
}

int card_main_value(card_id card, int level)
{
    const card_kind_def& def = kinds[card.kind];
    return (def.base_x10 + def.per_level_x10 * (bn::clamp(level, 1, card_max_level) - 1)) / 10;
}

int card_attributes(card_id card, card_attribute (&out)[5])
{
    const card_kind_def& def = kinds[card.kind];
    int count = 0;
    int extra = bn::min(int(card.tier), 3);
    for(int i = 0; i < extra; ++i)
    {
        out[count++] = card_attribute{ def.rarity[i], 0, false };
    }
    for(int i = 0; i < 2; ++i)
    {
        int at = card_milestone_levels[i];
        out[count++] = card_attribute{ def.milestones[i], uint8_t(at), card_awakened(card) < at };
    }
    return count;
}

int card_next_milestone(card_id card)
{
    int awakened = card_awakened(card);
    return awakened < 5 ? 5 : awakened < 9 ? 9 : 0;
}

int card_awaken_cost(card_id card, int milestone)
{
    return (card.tier + 1) * (milestone >= 9 ? 2 : 1);
}

enhance_result enhance_card(card_id card)
{
    enhance_result result;
    if(! card.valid() || card_spares(card) <= 0 || card_level(card) >= card_max_level)
    {
        return result;
    }

    uint8_t& level = train.level[card.kind][card.tier];
    uint16_t& growth = train.growth[card.kind][card.tier];
    int before = level;
    int total = growth + card_copy_growth(card.tier);
    while(level < card_max_level && total >= card_growth_needed(level))
    {
        total -= card_growth_needed(level);
        ++level;
    }
    if(level >= card_max_level)
    {
        total = 0;      // growth past the top is lost (the copy is still used)
    }
    growth = uint16_t(total);
    --collection.counts[card.kind][card.tier];

    result.ok = true;
    result.levelled = level > before;
    result.capped = level >= card_max_level;
    result.growth_added = card_copy_growth(card.tier);
    for(int at : card_milestone_levels)
    {
        if(before < at && level >= at && card_awakened(card) < at)
        {
            result.milestone = true;
        }
    }

    ++card_probe.enhanced;
    store_cards();
    store_training();
    return result;
}

bool awaken_card(card_id card)
{
    int next = card_next_milestone(card);
    if(! card.valid() || ! card_count(card) || next == 0 || card_level(card) < next)
    {
        return false;
    }

    int cost = card_awaken_cost(card, next);
    if(train.gems < cost)
    {
        return false;
    }

    train.gems -= cost;
    train.awakened[card.kind][card.tier] = uint8_t(next);
    ++card_probe.awakened;
    store_training();
    return true;
}

bool spend_spare(card_id card)
{
    if(! card.valid() || card_spares(card) <= 0)
    {
        return false;
    }

    --collection.counts[card.kind][card.tier];
    ++card_probe.scrapped;
    store_cards();
    return true;
}

int card_scrap_value(int tier)
{
    return scrap_embers[bn::clamp(tier, 0, card_tier_count - 1)];
}

int card_gems()
{
    return train.gems;
}

void add_gems(int gems)
{
    train.gems = bn::min(train.gems + gems, int32_t(9999));
    store_training();
}

const fusion_recipe* card_recipe(int kind)
{
    for(const fusion_recipe& recipe : recipes)
    {
        if(recipe.first_kind == kind || recipe.second_kind == kind)
        {
            return &recipe;
        }
    }

    return nullptr;
}

bool can_fuse(card_id first, card_id second)
{
    if(! first.valid() || ! second.valid() || ! card_count(first) || ! card_count(second))
    {
        return false;
    }

    const fusion_recipe* recipe = card_recipe(first.kind);
    if(! recipe)
    {
        return false;
    }

    bool pair = (recipe->first_kind == first.kind && recipe->second_kind == second.kind) ||
                (recipe->second_kind == first.kind && recipe->first_kind == second.kind);
    return pair && card_level(first) >= recipe->min_level && card_level(second) >= recipe->min_level;
}

card_id fuse_cards(card_id first, card_id second)
{
    if(! can_fuse(first, second))
    {
        return card_id();
    }

    const fusion_recipe& recipe = *card_recipe(first.kind);
    card_id made{ recipe.result_kind, recipe.result_tier };

    // The stronger source passes on its training: higher level, then growth.
    card_id strong = first;
    if(card_level(second) > card_level(first) ||
       (card_level(second) == card_level(first) && card_growth(second) > card_growth(first)))
    {
        strong = second;
    }
    int level = card_level(strong);
    int growth = card_growth(strong);
    int awakened = card_awakened(strong);

    for(card_id used : { first, second })
    {
        --collection.counts[used.kind][used.tier];
        reset_card(used);
    }

    uint8_t& have = collection.counts[made.kind][made.tier];
    if(have == 0)
    {
        train.level[made.kind][made.tier] = uint8_t(level);
        train.growth[made.kind][made.tier] = uint16_t(growth);
        train.awakened[made.kind][made.tier] = uint8_t(awakened);
    }
    if(have < 255)
    {
        ++have;     // a second one is a spare copy to Enhance it
    }

    ++card_probe.fused;
    store_cards();
    store_training();
    return made;
}

}
