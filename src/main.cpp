// Death of Fire: a Hades-style action roguelite for the Game Boy Advance.

#include "bn_core.h"
#include "bn_colors.h"
#include "bn_bg_palettes.h"
#include "bn_timer.h"

#include "dof_scenes.h"
#include "dof_cards.h"

int main()
{
    bn::core::init();
    bn::bg_palettes::set_transparent_color(bn::color(1, 0, 1));

    // How long the player took to set out picks the run's dice.
    bn::timer clock;
    dof::save_data save = dof::load_save();
    dof::load_cards();
    dof::scene next = dof::scene::title;

    while(true)
    {
        switch(next)
        {
        case dof::scene::title:
            next = dof::title_scene(save);
            break;

        case dof::scene::hearth:
            next = dof::hearth_scene(save);
            break;

        case dof::scene::lab:
            next = dof::lab_scene(save.active_hero);
            break;

        case dof::scene::bestiary:
            next = dof::bestiary_scene();
            break;

        case dof::scene::hand:
            next = dof::hand_scene();
            break;

        case dof::scene::workshop:
            next = dof::workshop_scene(save);
            break;

        default:
        {
            dof::run_result result = dof::run_scene(save, unsigned(clock.elapsed_ticks()));
            bn::core::update();     // see below
            dof::result_scene(save, result);
            dof::camp_wake_up = ! result.won;
            next = dof::scene::title;
            break;
        }
        }

        // Sprite memory a scene lets go of only comes back on the next
        // update, so give one (black) frame between scenes: the next scene
        // then starts with all of it, however much the last one used.
        bn::core::update();
    }
}
