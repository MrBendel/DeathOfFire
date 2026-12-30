#ifndef DOF_CARDS_H
#define DOF_CARDS_H

// Cards (docs/CARDS.md, docs/CARD_PROGRESSION.md): the game's collection. A
// card is a kind (Sharp Edge, Long Dash) at a rarity (Common to Ultra-rare);
// rarity never changes. Spare copies of the same card Enhance it: levels
// raise its main stat, rarity adds attributes, and the level-5 and level-9
// attributes are awakened with gems. Some cards only come from fusing two
// others (Bladesong). Cards and gems are kept forever, even when you die, and
// saved to SRAM the moment they change.

#include "bn_random.h"
#include "bn_string.h"

#include "dof_gear.h"

namespace dof
{
    constexpr int card_tier_count = 5;      // Common, Uncommon, Rare, Epic, Ultra-rare
    constexpr int max_card_kinds = 256;     // room in the save for this many kinds
    constexpr int max_hand_slots = 6;
    constexpr int start_hand_slots = 3;
    constexpr int card_max_level = 12;
    constexpr int card_milestone_levels[2] = { 5, 9 };
    constexpr int max_extra_projectiles = 2;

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
        knife,          // +% projectile damage: thrown weapons, arrows, projectile power-ups
        embers,         // +% Embers
        projectile,     // + projectiles, which do half damage
        count
    };

    // One attribute: a stat and how much (percent, or hearts for max_hp).
    struct card_trait
    {
        card_stat stat;
        uint8_t value;
    };

    struct card_kind_def
    {
        const char* name;
        card_stat stat;
        uint8_t lowest_tier;
        uint8_t highest_tier;
        uint16_t base_x10;              // main stat at level 1, in tenths
        uint8_t per_level_x10;          // added per level, in tenths
        card_trait rarity[3];           // Uncommon, Rare and Epic add one each
        card_trait milestones[2];       // awakened at levels 5 and 9
        bool fusion_only;               // never drops; made by fusing
        // The icon is frame <kind> of graphics/card_icons.bmp (card-list
        // order); fusion cards have their own sheet (card_icon_item).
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
    [[nodiscard]] bn::string<24> card_trait_text(card_trait trait);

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

    // Each card's training, saved after the collection. Added with the card
    // workshop: an older save gets this block on its first boot (every card
    // at level 1, no gems), and its collection is kept as it was.
    struct card_training
    {
        char tag[8];
        uint8_t level[max_card_kinds][card_tier_count];      // 1..card_max_level
        uint16_t growth[max_card_kinds][card_tier_count];    // toward the next level
        uint8_t awakened[max_card_kinds][card_tier_count];   // 0, 5 or 9
        int32_t gems;
        uint8_t hand_tiers[max_hand_slots];                  // rarity of each hand card
        uint8_t version;
        uint8_t reserved;
    };

    void load_cards();
    void store_cards();
    [[nodiscard]] const card_collection& cards();
    [[nodiscard]] const card_training& training();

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
    // order). Returns how many.
    int owned_cards(card_id (&out)[max_card_kinds]);

    // Every owned card, each rarity of a kind separately: rarest first, then
    // card-list order. The hand and workshop screens' list. Returns how many.
    constexpr int max_owned_cards = 80;
    int owned_card_list(card_id (&out)[max_owned_cards]);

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
        int projectiles = 0;     // extra ones, at most max_extra_projectiles
    };

    [[nodiscard]] card_totals hand_totals(const card_hand& hand);

    // Rolls a card for a drop in this room: depth odds, luck protection,
    // then a kind weighted toward the hand and away from maxed kinds.
    // at_least raises the tier (a boss's first card is at least Rare).
    [[nodiscard]] card_id roll_card(bn::random& rng, int room, const card_hand& hand, int at_least = 0);

    // Adds a card to the collection and saves at once.
    void add_card(card_id card);

    // "Rare Sharp Edge", "+15% damage", "Lv 3  2 spare" (or "Lv 3").
    [[nodiscard]] bn::string<32> card_title(card_id card);
    [[nodiscard]] bn::string<32> card_effect(card_id card);
    [[nodiscard]] bn::string<32> card_effect_at(card_id card, int level);
    [[nodiscard]] bn::string<32> card_progress(card_id card);

    // ---- Training (the card workshop) ----

    [[nodiscard]] int card_level(card_id card);
    [[nodiscard]] int card_growth(card_id card);
    [[nodiscard]] int card_awakened(card_id card);          // 0, 5 or 9
    [[nodiscard]] int card_spares(card_id card);            // copies beyond the one you train
    [[nodiscard]] int card_growth_needed(int level);        // to go from level to level + 1
    [[nodiscard]] int card_copy_growth(int tier);           // one spare copy's growth
    [[nodiscard]] int card_main_value(card_id card, int level);

    // The card's attributes after its main stat: rarity ones, then awakened
    // milestones. Returns how many; locked says which milestones aren't yet.
    struct card_attribute
    {
        card_trait trait;
        uint8_t source;     // 0 rarity, 5 or 9: the milestone level
        bool locked;        // a milestone not yet awakened
    };
    int card_attributes(card_id card, card_attribute (&out)[5]);

    // The next milestone to awaken (5 or 9), or 0 when both are.
    [[nodiscard]] int card_next_milestone(card_id card);
    [[nodiscard]] int card_awaken_cost(card_id card, int milestone);

    struct enhance_result
    {
        bool ok = false;
        bool levelled = false;
        bool milestone = false;     // reached level 5 or 9 with it not awakened
        bool capped = false;        // at card_max_level now
        int growth_added = 0;
    };

    // Feeds one spare copy of a card into it. Saves at once.
    enhance_result enhance_card(card_id card);

    // Spends gems on the next milestone; false if not ready or too few gems.
    bool awaken_card(card_id card);

    // Uses up one spare copy (scrapped for Embers by the workshop). Saves.
    bool spend_spare(card_id card);
    [[nodiscard]] int card_scrap_value(int tier);   // Embers for one copy

    [[nodiscard]] int card_gems();
    void add_gems(int gems);    // saves at once

    // Fusion: two trained cards of a recipe make a card that can't drop.
    struct fusion_recipe
    {
        uint8_t first_kind;
        uint8_t second_kind;
        uint8_t result_kind;
        uint8_t result_tier;
        uint8_t min_level;
    };
    [[nodiscard]] const fusion_recipe* card_recipe(int kind);
    [[nodiscard]] bool can_fuse(card_id first, card_id second);

    // Uses up the trained copy of each (its spares stay, back at level 1)
    // and makes the result: it keeps the stronger card's level, growth and
    // awakening. Returns the new card, or an invalid one. Saves.
    card_id fuse_cards(card_id first, card_id second);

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
        int gems;
        int enhanced;           // spare copies fed into cards, ever since boot
        int awakened;
        int fused;
        int scrapped;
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
