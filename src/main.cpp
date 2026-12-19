// Death of Fire: a Hades-style action roguelite for the Game Boy Advance.

#include "bn_core.h"
#include "bn_colors.h"
#include "bn_bg_palettes.h"

#include "dof_scenes.h"
#include "dof_cards.h"

int main()
{
    bn::core::init();
    bn::bg_palettes::set_transparent_color(bn::color(1, 0, 1));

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
            next = dof::lab_scene();
            break;

        case dof::scene::bestiary:
            next = dof::bestiary_scene();
            break;

        case dof::scene::hand:
            next = dof::hand_scene();
            break;

        default:
            dof::result_scene(save, dof::run_scene(save));
            next = dof::scene::title;
            break;
        }
    }
}
