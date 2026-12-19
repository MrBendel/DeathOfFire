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
    };

    struct run_result
    {
        bool won = false;
        int room = 1;
        int embers = 0;
        int cards_found = 0;        // cards picked up on the run (already saved)
        int best_count = 0;         // the best few, for the run-end screen
        unsigned char best_kind[3] = {};
        unsigned char best_tier[3] = {};
    };

    // Two four-room acts: Thornhide at the forest gate, then the Warden.
    constexpr int first_boss_room = 4;
    constexpr int rooms_per_run = 8;

    scene title_scene(save_data& save);
    scene hearth_scene(save_data& save);
    scene lab_scene();
    scene bestiary_scene();
    scene hand_scene();
    run_result run_scene(const save_data& save);
    void result_scene(save_data& save, const run_result& result);

    // Screen fades shared by every scene.
    // Darken the background (0 = normal, 1 = black) for menus over a scene.
    void dim_bg(bn::fixed amount);
    void fade_to_black(int frames = 16);
    void fade_from_black(int frames = 16);
}

#endif
