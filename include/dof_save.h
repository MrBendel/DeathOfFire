#ifndef DOF_SAVE_H
#define DOF_SAVE_H

// Persistent meta-progression, stored in cartridge SRAM.

namespace dof
{
    constexpr int max_heat = 9;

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
        int active_hero;   // 0 = Sky, 1 = retired Kael, 2 = Sai, 3 = Rose, 4 = Wren
        int camp_level;    // 0..3 (Camp Lv 1..4), raised by stoking the central Campfire
        int run_blessing;  // 0 = none, 1 = +1 Max Heart bought at Pip's Bazaar for next run
        int camp_layout;   // packed plot assignment for the 4 quarters (0 = default NW/NE/SW/SE)
        int camp_skin;     // 0 = Woodland, 1 = Autumn (Lv2), 2 = Winter (Lv3), 3 = Volcanic (Lv4)
    };

    struct hearth_upgrade
    {
        const char* name;
        const char* description;
        int base_cost;
        int max_level;
    };

    constexpr hearth_upgrade hearth_upgrades[] = {
        { "Ember Heart", "+1 max health", 10, 4 },
        { "Forged Edge", "+1 slash damage", 15, 3 },
        { "Ashen Step", "Faster dash recovery", 8, 4 },
    };

    constexpr int hearth_upgrades_count = 3;

    int& upgrade_level(save_data& save, int index);
    int upgrade_cost(const save_data& save, int index);
    int camp_tier(const save_data& save);
    int camp_stoke_cost(int current_tier);
    int hearth_cap_for_tier(int tier, int index);
    int quarter_plot(const save_data& save, int quarter);
    void swap_camp_plots(save_data& save, int plot_a, int plot_b);

    save_data load_save();
    void store_save(const save_data& save);
}

#endif
