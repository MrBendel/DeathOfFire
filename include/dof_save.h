#ifndef DOF_SAVE_H
#define DOF_SAVE_H

// Persistent meta-progression, stored in cartridge SRAM.

namespace dof
{
    constexpr int max_heat = 9;
    constexpr int max_hero_level = 50;
    constexpr int max_hero_ascension = 4;  // Level Cap: 10 -> 20 -> 30 -> 40 -> 50
    constexpr int max_camp_rank = 10;
    constexpr int max_stat_rank = 50;      // hard ceiling; live cap is hero_level_cap(save)
    constexpr int hero_stat_storage = 11;  // fixed SRAM byte count for backward compatibility

    // Four simple core Hero Stats improvable via Level-Up Stat Points (2 SP per level).
    // Each upgrade rolls random bonuses into that stat's underlying sub-stats!
    // Exotic/magical attributes come from equipped Cards.
    enum class hero_stat
    {
        attack = 0,     // Rolls: Power, Swing Speed, Combo Link, Combo Rest
        defense,        // Rolls: Raw Defense, Grace i-frames, Guard %
        agility,        // Rolls: Move Speed, Dash Speed, Dash Recov, Pivot
        vitality,       // Rolls: Max HP, Heal Power %
        count
    };

    enum class hero_sub_stat
    {
        atk_power = 0,  // +1 base attack damage
        atk_speed,      // -1 frame attack swing & bow duration
        atk_link,       // -1 frame recovery between combo hits
        atk_rest,       // -2 frames cooldown after combo finisher
        def_armor,      // -2 flat incoming damage
        def_grace,      // +6 hit i-frames & extra dash i-frames
        def_guard,      // +3% chance to shrug off a hit
        agi_move,       // +6 raw run speed
        agi_dash,       // +3 dash distance & +2% exit momentum
        agi_recover,    // -3 frames dash charge recharge
        agi_pivot,      // +4 pivot turn grip & snappier accel/stop
        vit_hp,         // +10 Max HP
        vit_heal,       // +8% stronger healing from potions/fountains
        count
    };

    constexpr int hero_stat_count = int(hero_stat::count);
    constexpr int hero_sub_stat_count = int(hero_sub_stat::count);

    struct hero_stat_info
    {
        const char* name;
        const char* desc;
    };

    constexpr hero_stat_info hero_stat_defs[hero_stat_count] = {
        { "Attack",   "Rolls Power, Speed & Combo" },
        { "Defense",  "Rolls Armor, Grace & Guard" },
        { "Agility",  "Rolls Move, Dash & Pivot"   },
        { "Vitality", "Rolls Max HP & Heal Power"  },
    };

    constexpr const char* hero_sub_stat_short[hero_sub_stat_count] = {
        "+Power", "+AtkSpd", "+Link", "+Rest",
        "+Armor", "+Grace", "+Guard",
        "+Move", "+Dash", "+DashCd", "+Pivot",
        "+10 HP", "+Heal%",
    };

    constexpr const char* hero_sub_stat_full[hero_sub_stat_count] = {
        "Attack Power", "Attack Speed", "Combo Link", "Combo Rest",
        "Raw Defense", "Hit Grace", "Guard Block",
        "Move Speed", "Dash Speed", "Dash Recov", "Pivot Speed",
        "Max Health", "Heal Power",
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
        unsigned char hero_stats[hero_stat_storage];  // invested SP per core stat (0..3), capped at hero_level_cap
        unsigned char hero_sub[hero_sub_stat_count];  // RNG-rolled sub-stat ranks from upgrades
        unsigned char hero_ascension;                 // 0..4 Ascension tier (raises Level Cap by +10 each)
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

    // Persistent Hero Leveling & Ascension (Cap 10 -> 20 -> 30 -> 40 -> 50)
    int hero_xp_for_level(int level);
    int hero_level_from_xp(int xp);
    int hero_level_cap(const save_data& save);
    int hero_level_capped(const save_data& save);
    bool can_ascend_hero(const save_data& save);
    int ascension_cost(const save_data& save);
    bool ascend_hero(save_data& save);
    int hero_max_hp_bonus(int level);
    int hero_atk_bonus(int level);
    int hero_def_bonus(int level);
    int add_hero_xp(save_data& save, int xp);
    int hero_stat_rank(const save_data& save, hero_stat stat);
    int hero_sub_rank(const save_data& save, hero_sub_stat sub);
    int spent_stat_points(const save_data& save);
    int unspent_stat_points(const save_data& save);
    bool invest_stat_point(save_data& save, hero_stat stat, unsigned seed,
                           hero_sub_stat* rolled_a = nullptr, hero_sub_stat* rolled_b = nullptr);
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
