#include "dof_boons.h"

#include "bn_assert.h"
#include "bn_math.h"
#include "bn_random.h"

namespace dof
{
    flame_probe_t flame_probe;

    namespace
    {
        constexpr boon_def defs[boon_count] = {
            { "Kindled Blade", "+1 slash damage", flame::hearth, boon_slot::passive, 3 },
            { "Quickstep", "Move faster", flame::hearth, boon_slot::passive, 3 },
            { "Hearthstone", "+1 max health, heal 1", flame::hearth, boon_slot::passive, 3 },
            { "Tailwind", "Dash recovers faster", flame::hearth, boon_slot::passive, 3 },
            { "Wide Arc", "Slash: Small > Medium > Large", flame::hearth, boon_slot::passive, 2 },
            { "Second Wind", "Heal to full", flame::hearth, boon_slot::passive, 0 },
            { "Stormcall", "Hits & dashes call lightning", flame::spark, boon_slot::passive, 4 },
            { "Phantom Knives", "Orbiting blades seek foes", flame::hearth, boon_slot::passive, 3 },
            { "Ember Wake", "Dash leaves Burning flames", flame::cinder, boon_slot::dash, 4 },

            { "Searing Strike", "Slash hits add Burn", flame::cinder, boon_slot::strike, 4 },
            { "Kindling", "Burn ticks faster", flame::cinder, boon_slot::passive, 3 },
            { "Flashpoint", "Burning foes spread on death", flame::cinder, boon_slot::passive, 3 },
            { "Deep Coals", "Heavy Burn hits harder", flame::cinder, boon_slot::passive, 3 },

            { "Static Strike", "Slash hits add Charge", flame::spark, boon_slot::strike, 4 },
            { "Thunder Dash", "Dash through foes: Charge", flame::spark, boon_slot::dash, 4 },
            { "Conductor", "Overloads jump further", flame::spark, boon_slot::passive, 3 },
            { "Overvolt", "Overloads hit harder", flame::spark, boon_slot::passive, 3 },

            { "Firestorm", "Burn Charges, bolts Burn", flame::duo, boon_slot::passive, 2 },

            { "Cinder Bomb", "Auto-lobs burning grenades", flame::cinder, boon_slot::passive, 3 },
            { "Volt Boomerang", "Throws stunning boomerangs", flame::spark, boon_slot::passive, 3 },
            { "Ember Flock", "V-flock of birds swoops foes", flame::hearth, boon_slot::passive, 3 },
            { "Spore Ring", "Mushroom aura slows enemies", flame::hearth, boon_slot::passive, 3 },
        };

        bool pool_has(flame source, const boon_def& def)
        {
            return def.source == source;
        }

        void shuffle(bn::random& rng, boon_id* ids, int count)
        {
            for(int i = count - 1; i > 0; --i)
            {
                int j = rng.get_int(i + 1);
                boon_id t = ids[i];
                ids[i] = ids[j];
                ids[j] = t;
            }
        }
    }

    const boon_def& boon_info(boon_id id)
    {
        BN_ASSERT(int(id) < boon_count, "Invalid boon: ", int(id));
        return defs[int(id)];
    }

    const char* boon_level_desc(boon_id id, int next_level)
    {
        BN_ASSERT(int(id) < boon_count, "Invalid boon: ", int(id));
        if(next_level <= 1)
        {
            return defs[int(id)].description;
        }
        switch(id)
        {
        case boon_id::cinder_bomb:
            return next_level == 2 ? "Bigger blast, faster lobs" : "Lobs twin cluster bombs!";
        case boon_id::volt_boomerang:
            return next_level == 2 ? "Throws 2 boomerangs in fan" : "Throws 3 boomerangs, max stun!";
        case boon_id::ember_flock:
            return next_level == 2 ? "5-bird V-flock, faster swoops" : "2 birds swoop at once + Burn!";
        case boon_id::spore_ring:
            return next_level == 2 ? "Wider aura, faster spore ticks" : "Huge aura + 2x toxic damage!";
        case boon_id::phantom_knives:
            return next_level == 2 ? "3 orbiting blades, faster darts" : "4 orbiting blades, heavy hits!";
        case boon_id::wide_arc:
            return "Slash grows to Large!";
        case boon_id::stormcall:
            return "Faster bolts, higher shock dmg";
        case boon_id::ember_wake:
            return "Hotter trail, extra Burn stacks";
        case boon_id::kindled_blade:
            return "+1 more slash damage";
        case boon_id::quickstep:
            return "Even faster movement speed";
        case boon_id::hearthstone:
            return "+1 max health & heal 1";
        case boon_id::tailwind:
            return "Even faster dash recovery";
        case boon_id::searing_strike:
            return "More Burn stacks per slash";
        case boon_id::kindling:
            return "Burn ticks even faster";
        case boon_id::flashpoint:
            return "Wider Burn spread on death";
        case boon_id::deep_coals:
            return "Heavier Burn burst damage";
        case boon_id::static_strike:
            return "More Charge per slash";
        case boon_id::thunder_dash:
            return "Stronger Thunder Dash shock";
        case boon_id::conductor:
            return "Overloads jump even further";
        case boon_id::overvolt:
            return "Overloads hit even harder";
        case boon_id::firestorm:
            return "Stronger Burn & bolt synergy!";
        default:
            return defs[int(id)].description;
        }
    }

    const char* flame_name(flame source)
    {
        switch(source)
        {
        case flame::cinder: return "Cinder";
        case flame::spark: return "Spark";
        case flame::duo: return "Cinder + Spark";
        default: return "Hearth";
        }
    }

    const char* rarity_name(rarity value)
    {
        return value == rarity::epic ? "Epic" : value == rarity::rare ? "Rare" : "Common";
    }

    const char* reward_name(reward_kind kind)
    {
        switch(kind)
        {
        case reward_kind::cinder: return "Cinder";
        case reward_kind::spark: return "Spark";
        case reward_kind::hearth: return "Hearth";
        case reward_kind::stoke: return "Stoke";
        case reward_kind::heal: return "Heal";
        default: return "Embers";
        }
    }

    boon_book::boon_book()
    {
        for(uint8_t& level : _levels)
        {
            level = 0;
        }
    }

    boon_id boon_book::slot_holder(boon_slot slot) const
    {
        if(slot != boon_slot::passive)
        {
            for(int i = 0; i < boon_count; ++i)
            {
                if(_levels[i] && defs[i].slot == slot)
                {
                    return boon_id(i);
                }
            }
        }

        return boon_id::count;
    }

    int boon_book::count_from(flame source) const
    {
        int result = 0;

        for(int i = 0; i < boon_count; ++i)
        {
            result += _levels[i] && defs[i].source == source;
        }

        return result;
    }

    bool boon_book::can_stoke() const
    {
        for(int i = 0; i < boon_count; ++i)
        {
            if(_levels[i] && _levels[i] < defs[i].max_level)
            {
                return true;
            }
        }

        return false;
    }

    bool boon_book::duo_ready(boon_id id) const
    {
        return id == boon_id::firestorm && count_from(flame::cinder) && count_from(flame::spark);
    }

    int boon_book::roll_offers(bn::random& rng, reward_kind kind, int heat, boon_offer* out) const
    {
        flame source = kind == reward_kind::cinder ? flame::cinder :
                       kind == reward_kind::spark ? flame::spark : flame::hearth;
        boon_id main[boon_count];
        boon_id filler[boon_count];
        int main_count = 0;
        int filler_count = 0;
        bool duo = false;

        for(int i = 0; i < boon_count; ++i)
        {
            const boon_def& def = defs[i];
            bool open = def.max_level == 0 || _levels[i] < def.max_level;

            if(! open)
            {
                continue;
            }

            if(pool_has(source, def))
            {
                main[main_count++] = boon_id(i);
            }
            else if(def.source == flame::duo)
            {
                duo |= source != flame::hearth && duo_ready(boon_id(i)) && rng.get_int(2) == 0;
            }
            else if(def.source == flame::hearth)
            {
                filler[filler_count++] = boon_id(i);
            }
        }

        shuffle(rng, main, main_count);
        shuffle(rng, filler, filler_count);
        int count = 0;

        if(duo)
        {
            out[count++].id = boon_id::firestorm;
        }

        for(int i = 0; i < main_count && count < 3; ++i)
        {
            out[count++].id = main[i];
        }

        for(int i = 0; i < filler_count && count < 3; ++i)
        {
            out[count++].id = filler[i];
        }

        (void) heat;
        for(int i = 0; i < count; ++i)
        {
            out[i].grade = rarity::common;
            out[i].levels = 1;
        }

        return count;
    }

    int boon_book::roll_stoke(bn::random& rng, boon_offer* out) const
    {
        boon_id held[boon_count];
        int held_count = 0;

        for(int i = 0; i < boon_count; ++i)
        {
            if(_levels[i] && _levels[i] < defs[i].max_level)
            {
                held[held_count++] = boon_id(i);
            }
        }

        shuffle(rng, held, held_count);
        int count = bn::min(held_count, 3);

        for(int i = 0; i < count; ++i)
        {
            out[i].id = held[i];
            out[i].grade = rarity::common;
            out[i].levels = 1;
        }

        return count;
    }

    void boon_book::roll_doors(bn::random& rng, bool hurt, reward_kind* out) const
    {
        // Door one always builds; door two can be anything else.
        constexpr reward_kind kinds[] = {
            reward_kind::cinder, reward_kind::spark, reward_kind::hearth,
            reward_kind::stoke, reward_kind::heal, reward_kind::embers,
        };
        int weights[6] = { 4, 4, 2, can_stoke() ? 3 : 0, hurt ? 4 : 0, 1 };

        for(int door = 0; door < 2; ++door)
        {
            int total = 0;

            for(int i = 0; i < 6; ++i)
            {
                bool allowed = (door == 1 || i <= 3) && (door == 0 || kinds[i] != out[0]);
                total += allowed ? weights[i] : 0;
            }

            int roll = rng.get_int(total);

            for(int i = 0; i < 6; ++i)
            {
                bool allowed = (door == 1 || i <= 3) && (door == 0 || kinds[i] != out[0]);
                int weight = allowed ? weights[i] : 0;

                if(roll < weight)
                {
                    out[door] = kinds[i];
                    break;
                }

                roll -= weight;
            }
        }
    }

    boon_id boon_book::take(boon_id id, int levels, int& gained)
    {
        const boon_def& def = defs[int(id)];
        boon_id replaced = boon_id::count;
        gained = 0;

        if(def.slot != boon_slot::passive)
        {
            boon_id holder = slot_holder(def.slot);

            if(holder != boon_id::count && holder != id)
            {
                _levels[int(holder)] = 0;
                replaced = holder;
            }
        }

        if(def.max_level == 0)
        {
            gained = 1;
            return replaced;
        }

        // Slash size advances once per reward, including rare offers and Stokes.
        if(id == boon_id::wide_arc) levels = bn::min(levels, 1);
        int target = bn::min(int(_levels[int(id)]) + levels, int(def.max_level));
        gained = target - _levels[int(id)];
        _levels[int(id)] = uint8_t(target);

        for(int i = 0; i < boon_count; ++i)
        {
            flame_probe.levels[i] = _levels[i];
        }

        return replaced;
    }

    int boon_book::burn_period() const
    {
        return 40 - level(boon_id::kindling) * 8;
    }

    int boon_book::burn_damage(int stacks) const
    {
        int coals = level(boon_id::deep_coals);
        return 1 + (coals && stacks >= 4 - coals ? 1 : 0);
    }

    int boon_book::strike_burn() const
    {
        int lvl = level(boon_id::searing_strike);
        return lvl ? 1 + lvl : 0;
    }

    int boon_book::strike_charge() const
    {
        int lvl = level(boon_id::static_strike);
        return lvl ? 1 + lvl / 2 : 0;
    }

    int boon_book::dash_charge() const
    {
        int lvl = level(boon_id::thunder_dash);
        return lvl ? 1 + lvl / 2 : 0;
    }

    int boon_book::overload_damage() const
    {
        return 1 + level(boon_id::overvolt);
    }

    int boon_book::overload_jumps() const
    {
        return 1 + level(boon_id::conductor);
    }

    int boon_book::flashpoint_burn(int stacks) const
    {
        int lvl = level(boon_id::flashpoint);
        return lvl ? bn::min(bn::max(stacks, 2) + lvl - 1, max_burn) : 0;
    }
}
