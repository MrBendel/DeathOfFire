#ifndef DOF_BOONS_H
#define DOF_BOONS_H

// Upgrades ("boons") for one descent: which Flame each comes from, which move
// slot it takes, the run's held levels, and the rolls for choices and doors.
// Pure logic: dof_run.cpp owns the sprites and applies the effects.
// See docs/DESIGN.md.

#include "bn_common.h"

namespace bn
{
    class random;
}

namespace dof
{
    enum class flame : uint8_t
    {
        hearth,     // neutral: stats and safety picks
        cinder,     // Burn
        spark,      // Charge and overloads
        duo,        // needs two Flames
    };

    enum class boon_slot : uint8_t
    {
        passive,
        strike,
        dash,
    };

    // The first nine keep the order of the boons icon sheet.
    enum class boon_id : uint8_t
    {
        kindled_blade,
        quickstep,
        hearthstone,
        tailwind,
        wide_arc,
        second_wind,
        stormcall,
        phantom_knives,
        ember_wake,

        searing_strike,
        kindling,
        flashpoint,
        deep_coals,

        static_strike,
        thunder_dash,
        conductor,
        overvolt,

        firestorm,

        cinder_bomb,
        volt_boomerang,
        ember_flock,
        spore_ring,

        count
    };

    constexpr int boon_count = int(boon_id::count);

    struct boon_def
    {
        const char* name;
        const char* description;
        flame source;
        boon_slot slot;
        uint8_t max_level;  // 0: applied once and not kept (Second Wind)
    };

    [[nodiscard]] const boon_def& boon_info(boon_id id);
    [[nodiscard]] const char* boon_level_desc(boon_id id, int next_level);
    [[nodiscard]] const char* flame_name(flame source);

    enum class rarity : uint8_t
    {
        common,
        rare,
        epic,
    };

    [[nodiscard]] const char* rarity_name(rarity value);

    struct boon_offer
    {
        boon_id id = boon_id::kindled_blade;
        rarity grade = rarity::common;
        int levels = 1;     // levels taking it adds
    };

    enum class reward_kind : uint8_t
    {
        cinder,
        spark,
        hearth,
        stoke,
        heal,
        embers,
    };

    [[nodiscard]] const char* reward_name(reward_kind kind);

    // Per-enemy Flame effects.
    struct enemy_status
    {
        uint8_t burn = 0;           // stacks; one is used up each tick
        uint8_t burn_timer = 0;
        uint8_t charge = 0;         // overloads at overload_charge
        uint8_t overload_cool = 0;  // frames before it can gain Charge again
        uint8_t dash_mark = 0;      // last dash that charged it
        uint8_t stun_timer = 0;     // frames enemy is shocked/stunned in place
        uint8_t slow_timer = 0;     // frames enemy is slowed by Spore Ring
        int boom_pass = 0;          // newest Volt Boomerang pass that hit this enemy
        unsigned boom_hits = 0;     // bit n: pass boom_pass - n has hit it
        bool dead = false;          // death already handled
    };

    constexpr int max_burn = 6;
    constexpr int first_burn_tick = 10;
    constexpr int overload_charge = 3;

    // Counters the harness reads (scripts/flames.mjs).
    struct flame_probe_t
    {
        int burn_ticks = 0;
        int overloads = 0;
        int jumps = 0;
        int flashpoints = 0;
        int dash_charges = 0;
        int dash_frames = 0;
        uint8_t levels[boon_count] = {};
    };

    extern flame_probe_t flame_probe;

    class boon_book
    {

    public:
        boon_book();

        [[nodiscard]] int level(boon_id id) const
        {
            return _levels[int(id)];
        }

        [[nodiscard]] bool has(boon_id id) const
        {
            return _levels[int(id)] > 0;
        }

        // Boon in a move slot, or boon_id::count when empty.
        [[nodiscard]] boon_id slot_holder(boon_slot slot) const;

        [[nodiscard]] int count_from(flame source) const;
        [[nodiscard]] bool can_stoke() const;
        [[nodiscard]] bool duo_ready(boon_id id) const;

        // Up to 3 choices for a reward door; returns how many.
        int roll_offers(bn::random& rng, reward_kind kind, int heat, boon_offer* out) const;

        // Up to 3 held boons that can level up; returns how many.
        int roll_stoke(bn::random& rng, boon_offer* out) const;

        // Two different rewards for a room's exit doors.
        void roll_doors(bn::random& rng, bool hurt, reward_kind* out) const;

        // Adds levels (capped). Returns the boon it pushed out of a slot,
        // or boon_id::count. Returns the levels actually gained in gained.
        boon_id take(boon_id id, int levels, int& gained);

        // Gameplay numbers derived from held levels.
        [[nodiscard]] int burn_period() const;
        [[nodiscard]] int burn_damage(int stacks) const;
        [[nodiscard]] int strike_burn() const;
        [[nodiscard]] int strike_charge() const;
        [[nodiscard]] int dash_charge() const;
        [[nodiscard]] int overload_damage() const;
        [[nodiscard]] int overload_jumps() const;
        [[nodiscard]] int flashpoint_burn(int stacks) const;

    private:
        uint8_t _levels[boon_count];
    };
}

#endif
