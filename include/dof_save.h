#ifndef DOF_SAVE_H
#define DOF_SAVE_H

// Persistent meta-progression, stored in cartridge SRAM.

namespace dof
{
    constexpr int max_heat = 9;
    constexpr int max_hero_level = 30;
    constexpr int max_camp_rank = 10;
    constexpr int max_stat_rank = 5;

    // Core physical Hero Stats improvable via Level-Up Stat Points (2 SP per level).
    // Exotic/magical attributes come from equipped Cards.
    enum class hero_stat
    {
        // Attack (0..3)
        atk_power = 0,     // +1 base attack damage
        atk_speed,         // faster swing duration
        atk_link,          // shorter recovery between combo hits
        combo_rest,        // shorter cooldown after a combo finisher
        // Defense (4..6)
        def_armor,         // +2 flat damage reduction
        def_vitality,      // +12 Max HP
        def_grace,         // +8 hit i-frames & extra dash i-frames
        // Speed (7..10)
        spd_move,          // +8 run speed
        spd_dash,          // +3 dash distance & exit momentum
        spd_recover,       // -3 frames dash recharge
        spd_pivot,         // faster turn grip & acceleration
        count
    };

    constexpr int hero_stat_count = int(hero_stat::count);

    struct hero_stat_info
    {
        const char* name;
        const char* desc;
        int category;      // 0 = Attack, 1 = Defense, 2 = Speed
    };

    constexpr hero_stat_info hero_stat_defs[hero_stat_count] = {
        { "Atk Power",   "+1 attack damage",         0 },
        { "Atk Speed",   "Faster swing speed",       0 },
        { "Combo Link",  "Faster combo linking",     0 },
        { "Combo Rest",  "Shorter post-combo rest",  0 },
        { "Raw Defense", "-2 incoming damage",       1 },
        { "Vitality",    "+12 Max HP per rank",      1 },
        { "Grace",       "Longer hit & dash grace",  1 },
        { "Move Speed",  "Faster run speed",         2 },
        { "Dash Speed",  "Longer, faster dashes",    2 },
        { "Dash Recov",  "Faster dash recovery",     2 },
        { "Pivot Speed", "Sharper pivot & grip",     2 },
    };

    // Rescuable Camp residents (bitmask stored in save_data::rescued_mask)
    constexpr int rescue_sage  = 1 << 0;   // Vesper, the Ember Sage (Skill Tree / Hearth)
    constexpr int rescue_smith = 1 << 1;   // Bram, the Card Smith (Card Workshop)
    constexpr int rescue_shop  = 1 << 2;   // Pip, the Gem Peddler (Embers -> Gems Trade)
    constexpr int rescue_ash   = 1 << 3;   // Ash, the Companion (Playable Hero Swap)

    struct save_data
    {
        char tag[8];
        int heat;          // New Game Plus level: rises each time the Warden falls
        int embers;        // currency spent at the Hearth
        int runs;
        int wins;
        int best_room;
        int up_hp;         // Hearth upgrades
        int up_damage;
        int up_dash;
        int rescued_mask;  // bitmask of rescue_* camp residents
        int active_hero;   // 0 = Sky, 1 = retired Kael, 2 = Sai, 3 = Rose, 4 = Wren, 5 = Tor
        int camp_level;    // 0..9 (Camp Lv 1..10), raised by stoking the central Campfire or Camp XP
        int run_blessing;  // 0 = none, 1 = +20 Max HP bought at Pip's Bazaar for next run
        int camp_layout;   // packed plot assignment for the 4 quarters (0 = default NW/NE/SW/SE)
        int camp_skin;     // 0 = Woodland, 1 = Autumn (Lv2), 2 = Winter (Lv3), 3 = Volcanic (Lv4)
        int hero_xp;       // persistent Hero XP earned across runs (kept on death)
        int hero_level;    // 1..30 derived from hero_xp
        int camp_xp;       // persistent Camp XP earned from runs, rescues, bosses, and stoking
        unsigned char hero_stats[hero_stat_count];  // 0..5 invested SP per core physical stat
    };

    struct hearth_upgrade
    {
        const char* name;
        const char* description;
        int base_cost;
        int max_level;
    };

    constexpr hearth_upgrade hearth_upgrades[] = {
        { "Ember Heart", "+15 max HP", 10, 4 },
        { "Forged Edge", "+1 slash damage", 15, 3 },
        { "Ashen Step", "Faster dash recovery", 8, 4 },
    };

    constexpr int hearth_upgrades_count = 3;

    int& upgrade_level(save_data& save, int index);
    int upgrade_cost(const save_data& save, int index);

    // Persistent Hero Leveling (Lv 1..30)
    int hero_xp_for_level(int level);
    int hero_level_from_xp(int xp);
    int hero_max_hp_bonus(int level);
    int hero_atk_bonus(int level);
    int hero_def_bonus(int level);
    int add_hero_xp(save_data& save, int xp);
    int hero_stat_rank(const save_data& save, hero_stat stat);
    int spent_stat_points(const save_data& save);
    int unspent_stat_points(const save_data& save);
    bool invest_stat_point(save_data& save, hero_stat stat);
    void reset_stat_points(save_data& save);

    // Persistent Camp Leveling (Lv 1..10, mapped to 4 visual expansion tiers 0..3)
    int camp_xp_for_rank(int rank);
    int camp_rank(const save_data& save);
    int camp_tier(const save_data& save);
    int camp_stoke_cost(int current_rank);
    int camp_hp_bonus(const save_data& save);
    int camp_xp_pct(const save_data& save);
    int camp_ember_pct(const save_data& save);
    int add_camp_xp(save_data& save, int xp);

    int hearth_cap_for_tier(int tier, int index);
    int quarter_plot(const save_data& save, int quarter);
    void swap_camp_plots(save_data& save, int plot_a, int plot_b);

    save_data load_save();
    void store_save(const save_data& save);
}

#endif
