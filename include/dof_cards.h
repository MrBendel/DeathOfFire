#ifndef DOF_CARDS_H
#define DOF_CARDS_H

// Cards (docs/CARDS.md): the game's collection. A card is a kind (Sharp Edge,
// Long Dash) at a tier (Common to Ultra-rare); a rarer copy is stronger.
// Cards found on a run are kept forever, even when you die, and saved to SRAM
// the moment they're picked up.
//
// First slice: the ten basic stat cards, drops with depth odds, luck
// protection and smart drops, the saved collection, and the hand: chosen at
// camp before each run (your best cards until you choose).

#include "bn_random.h"
#include "bn_string.h"

#include "dof_gear.h"

namespace dof
{
    constexpr int card_tier_count = 5;      // Common, Uncommon, Rare, Epic, Ultra-rare
    constexpr int max_card_kinds = 256;     // room in the save for this many kinds
    constexpr int max_hand_slots = 6;
    constexpr int start_hand_slots = 3;

    enum class card_stat : uint8_t
    {
        move,           // +% run speed
        dash_speed,     // % faster dashes (same distance, fewer frames)
        dash_length,    // +% dash distance
        dash_recharge,  // % faster dash recharge
        damage,         // +% damage
        crit,           // % critical chance
        max_hp,         // + max health (hearts, until the health bar)
        block,          // % chance to shrug off a hit
        knife,          // +% knife damage
        embers,         // +% Embers
        count
    };

    struct card_kind_def
    {
        const char* name;
        card_stat stat;
        uint8_t lowest_tier;
        uint8_t highest_tier;
        uint8_t values[card_tier_count];   // the stat at each tier
        // The icon is frame <kind> of graphics/card_icons.bmp (card-list order).
    };

    struct card_id
    {
        uint8_t kind = 255;
        uint8_t tier = 0;

        [[nodiscard]] bool valid() const
        {
            return kind != 255;
        }
    };

    [[nodiscard]] int card_kind_count();
    [[nodiscard]] const card_kind_def& card_kind(int kind);
    [[nodiscard]] const char* card_tier_name(int tier);

    // The saved collection, loaded at boot.
    struct card_collection
    {
        char tag[8];
        uint8_t counts[max_card_kinds][card_tier_count];
        int16_t luck;           // luck protection bonus on Rare+, in tenths of a point
        uint8_t slots;          // hand slots owned
        uint8_t unlocked;       // kinds in the drop pool
        int32_t found_total;
        // Added after the first release: an older save reads whatever SRAM
        // held here, so a hand is only trusted when hand_chosen is 1 and
        // every kind in it is owned.
        uint8_t hand_kinds[max_hand_slots];     // the hand chosen at camp, 255 = empty
        uint8_t hand_chosen;                    // 1 once a hand has been chosen
    };

    void load_cards();
    void store_cards();
    [[nodiscard]] const card_collection& cards();

    // Highest tier owned of a kind, -1 if none.
    [[nodiscard]] int card_best_tier(int kind);
    [[nodiscard]] int card_count(card_id card);

    // The hand used on a run: the strongest owned card of each kind, best
    // first, as many as there are slots. Fixed for the whole run.
    struct card_hand
    {
        card_id cards[max_hand_slots];
        int size = 0;
    };

    [[nodiscard]] card_hand best_hand();

    // Every owned kind at its best tier, best first (ties in card-list
    // order): the camp screen's list. Returns how many.
    int owned_cards(card_id (&out)[max_card_kinds]);

    // The hand for the next run: the one chosen at camp, each card at its
    // best owned tier, or the best hand until one has been chosen.
    [[nodiscard]] card_hand chosen_hand();

    // Saves the hand chosen at camp.
    void choose_hand(const card_hand& hand);

    // Adds a card's stats to totals; dash speed and length go to the extras.
    struct card_totals
    {
        gear_stats gear;     // the stats the run code already reads
        int dash_speed = 0;
        int dash_length = 0;
    };

    [[nodiscard]] card_totals hand_totals(const card_hand& hand);

    // Rolls a card for a drop in this room: depth odds, luck protection,
    // then a kind weighted toward the hand and away from maxed kinds.
    // at_least raises the tier (a boss's first card is at least Rare).
    [[nodiscard]] card_id roll_card(bn::random& rng, int room, const card_hand& hand, int at_least = 0);

    // Adds a card to the collection and saves at once.
    void add_card(card_id card);

    // "Rare Sharp Edge", "+15% damage", "2/4 to Epic" (or "Top tier").
    [[nodiscard]] bn::string<32> card_title(card_id card);
    [[nodiscard]] bn::string<32> card_effect(card_id card);
    [[nodiscard]] bn::string<32> card_progress(card_id card);

    // Copies of a tier needed to combine into the next: 3, 4, 5.
    [[nodiscard]] int card_copies_to_combine(int tier);

    // Read by the test harness.
    struct card_probe_t
    {
        int found_run;          // cards picked up this run
        int dropped_run;        // cards dropped on the ground this run
        int last_kind;
        int last_tier;
        int hand_size;
        int hand_kinds[max_hand_slots];
        int hand_tiers[max_hand_slots];
        int luck;
        int found_total;
        int tier_counts[card_tier_count];   // cards found this run by tier
    };

    extern card_probe_t card_probe;

    // Visual reveal observations, separate from collection/save bookkeeping.
    struct card_reveal_probe_t
    {
        int age = -1;
        int side = 0;            // 0 inactive, 1 rarity back, 2 illustrated face
        int icon_visible = 0;
        int scale_x100 = 0;
        int tier = -1;
        int frame = -1;
        int tiles_id = -1;
        int tiles_count = 0;
    };
    extern card_reveal_probe_t card_reveal_probe;
}

#endif
