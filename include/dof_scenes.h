#ifndef DOF_SCENES_H
#define DOF_SCENES_H

#include "dof_save.h"

namespace dof
{
    enum class scene
    {
        title,
        hearth,
        run,
        lab,
    };

    struct run_result
    {
        bool won = false;
        int room = 1;
        int embers = 0;
    };

    // Rooms in one descent: the last one is the Warden's.
    constexpr int rooms_per_run = 5;

    scene title_scene(save_data& save);
    scene hearth_scene(save_data& save);
    scene lab_scene();
    run_result run_scene(const save_data& save);
    void result_scene(save_data& save, const run_result& result);

    // Screen fades shared by every scene.
    void fade_to_black(int frames = 16);
    void fade_from_black(int frames = 16);
}

#endif
