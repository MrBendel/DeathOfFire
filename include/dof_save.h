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
        int active_hero;   // 0 = Sky, 1 = Ash
    };

    struct hearth_upgrade
    {
        const char* name;
        const char* description;
        int base_cost;
        int max_level;
    };

    constexpr hearth_upgrade hearth_upgrades[] = {
        { "Ember Heart", "+1 max health", 10, 3 },
        { "Forged Edge", "+1 slash damage", 15, 2 },
        { "Ashen Step", "Faster dash recovery", 8, 3 },
    };

    constexpr int hearth_upgrades_count = 3;

    int& upgrade_level(save_data& save, int index);
    int upgrade_cost(const save_data& save, int index);

    save_data load_save();
    void store_save(const save_data& save);
}

#endif
