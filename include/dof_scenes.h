#ifndef DOF_SCENES_H
#define DOF_SCENES_H

#include "bn_fixed.h"
#include "dof_save.h"

namespace dof
{
    enum class scene
    {
        title,
        hearth,
        run,
        lab,
        bestiary,
        hand,       // choose the hand of cards, then set out
        workshop,   // the card workshop: Enhance, Awaken, Fuse, Scrap
    };

    // Where the workshop goes back to (the camp, or the hand screen).
    extern scene workshop_back;
    // Set after a defeat so Camp opens with the hero waking up beside the campfire.
    extern bool camp_wake_up;

    // Read by the test harness (scripts/tests/test_workshop_rom.mjs).
    struct workshop_probe_t
    {
        int mode;           // 0 collection, 1 card, 2 fuse, 3 scrap
        int kind;
        int tier;
        int selected;
        int level;          // as the meter shows it
        int growth;
        int spares;
        int gems;
        int embers;
        int meter_pixels;
        int offered;        // copies sent flying by Enhance
        int holds;          // Enhance presses
        int milestone_stops;
        int holding;
        int flight;
        int button;         // 0 Enhance, 1 Fuse, 2 Scrap
        int free_tiles;
        int free_sprites;
        int chip_focus;     // the attribute icons are chosen (pop-up shown)
        int chip;
        int ready[3];       // Enhance, Fuse, Scrap can be used right now
        int rows;           // commands on show (Fuse only for cards with a recipe)
        int awaken_ready;   // an attribute icon is pulsing
        int help_width;     // widest help line drawn so far, in pixels
        int popup_width;    // widest pop-up line
        int badges;         // cards on the page marked as usable
    };
    extern workshop_probe_t workshop_probe;

    // The hand screen, for the tests.
    struct hand_probe_t
    {
        int selected;       // in the owned list
        int count;
        int size;           // cards in the hand
        int slots;
        int kinds[6];       // the hand on screen, saved only on leaving
        int tiers[6];
        int help_width;     // widest help line drawn so far, in pixels
        int detail_width;   // widest effect line
        int free_tiles;
        int free_sprites;
        int replacing;      // the slot a new card would take, or -1
        int kind;           // of the selected card
    };
    extern hand_probe_t hand_probe;

    // The camp menu, the Hearth and the pause menu, for the tests.
    struct menu_probe_t
    {
        int screen;         // 0 none, 1 camp menu, 2 pause menu, 3 Hearth
        int item;           // the chosen row of its list
        int inside;         // pause: the cursor is in the panel
        int index;          // pause: where in the panel
        int works;          // A does something here
        int windows;        // pause: the window background fitted in memory
        int help_width;     // widest help line drawn so far, in pixels
        int text_width;     // widest panel line drawn so far
        int dropped;        // lines or pictures that didn't fit in memory
        int free_tiles;
        int free_sprites;
    };
    extern menu_probe_t menu_probe;

    struct run_result
    {
        bool won = false;
        int room = 1;
        int embers = 0;
        int xp_gained = 0;          // Hero XP earned during the run (kept on death)
        int levels_gained = 0;      // Hero level-ups triggered during the run
        int camp_xp_gained = 0;     // Camp XP earned from rooms, rescues, and bosses
        int cards_found = 0;        // cards picked up on the run (already saved)
        int gems = 0;               // gems found on the run (already saved)
        int best_count = 0;         // the best few, for the run-end screen
        unsigned char best_kind[3] = {};
        unsigned char best_tier[3] = {};
    };

    // Six escalating biome acts: Woods -> Marsh -> Desert -> Cavern -> Frostpeak -> Sanctum.
    // Each act is four levels of five rooms, 1-1 to 1-4. A mini-boss ends the
    // first three, the act's boss the fourth.
    constexpr int run_acts = 6;
    constexpr int levels_per_act = 4;
    constexpr int rooms_per_level = 5;
    constexpr int rooms_per_act = levels_per_act * rooms_per_level;
    constexpr int first_boss_room = rooms_per_act;
    constexpr int rooms_per_run = run_acts * rooms_per_act;

    constexpr int act_of_room(int room)         // 0 to 5
    {
        return (room - 1) / rooms_per_act;
    }

    constexpr int stage_of_room(int room)       // 1 to 20
    {
        return (room - 1) % rooms_per_act + 1;
    }

    constexpr int level_of_room(int room)       // 1 to 4
    {
        return (stage_of_room(room) - 1) / rooms_per_level + 1;
    }

    constexpr int step_of_room(int room)        // 1 to 5, within its level
    {
        return (room - 1) % rooms_per_level + 1;
    }

    // How deep a room is, 1 to 16 over the run: for health, crowds and card odds.
    constexpr int depth_of_room(int room)
    {
        return 1 + (room - 1) * 15 / (rooms_per_run - 1);
    }

    scene title_scene(save_data& save);
    scene hearth_scene(save_data& save);
    scene lab_scene(int hero_variant = 0);
    scene bestiary_scene();
    scene hand_scene();
    scene workshop_scene(save_data& save);
    // moment: anything that differs from run to run.
    run_result run_scene(const save_data& save, unsigned moment);
    void result_scene(save_data& save, const run_result& result);

    // Screen fades shared by every scene.
    // Darken the background (0 = normal, 1 = black) for menus over a scene.
    void dim_bg(bn::fixed amount);
    void fade_to_black(int frames = 16);
    void fade_from_black(int frames = 16);
}

#endif
