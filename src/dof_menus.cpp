// Title screen, the Hearth (meta upgrades) and the end-of-run screen.

#include "dof_scenes.h"

#include "bn_core.h"
#include "bn_keypad.h"
#include "bn_colors.h"
#include "bn_string.h"
#include "bn_vector.h"
#include "bn_sprite_ptr.h"
#include "bn_regular_bg_ptr.h"
#include "bn_bg_palettes.h"
#include "bn_math.h"
#include "bn_sprite_palettes.h"
#include "bn_sprite_text_generator.h"

#include "bn_regular_bg_items_arena.h"
#include "bn_sprite_items_hero.h"
#include "bn_sprite_items_portal.h"
#include "bn_sprite_items_ember.h"
#include "bn_sound_items.h"

#include "common_variable_8x16_sprite_font.h"

namespace dof
{

void dim_bg(bn::fixed amount)
{
    // Brightness only goes 0..1 (brighter); darkening is a fade towards black.
    bn::bg_palettes::set_fade(bn::colors::black, amount);
}

void fade_to_black(int frames)
{
    // Start from any dimming already on the background, so it never flashes brighter.
    bn::fixed bg_start = bn::bg_palettes::fade_intensity();

    for(int i = 1; i <= frames; ++i)
    {
        bn::fixed t = bn::fixed(i) / frames;
        bn::bg_palettes::set_fade(bn::colors::black, bn::max(t, bg_start));
        bn::sprite_palettes::set_fade(bn::colors::black, t);
        bn::core::update();
    }
}

void fade_from_black(int frames)
{
    for(int i = frames - 1; i >= 0; --i)
    {
        bn::fixed t = bn::fixed(i) / frames;
        bn::bg_palettes::set_fade(bn::colors::black, t);
        bn::sprite_palettes::set_fade(bn::colors::black, t);
        bn::core::update();
    }
}

namespace
{
    using text_sprites = bn::vector<bn::sprite_ptr, 48>;

    bn::string<32> number_line(const char* label, int value)
    {
        bn::string<32> s = label;
        s += bn::to_string<8>(value);
        return s;
    }
}

scene title_scene(save_data& save)
{
    bn::regular_bg_ptr bg = bn::regular_bg_items::arena.create_bg(0, 0);
    bn::sprite_text_generator text(common::variable_8x16_sprite_font);
    text.set_center_alignment();
    text_sprites lines;
    text.generate(0, -52, "DEATH OF FIRE", lines);

    constexpr const char* items[] = { "Descend", "Movement Lab", "The Hearth" };
    constexpr scene targets[] = { scene::run, scene::lab, scene::hearth };
    static int selected = 1;
    text_sprites menu;
    bool dirty = true;

    text_sprites stats;
    bn::string<32> heat_line = number_line("Heat ", save.heat);
    heat_line += "    Embers ";
    heat_line += bn::to_string<8>(save.embers);
    text.generate(0, -34, heat_line, stats);

    bn::sprite_ptr portal = bn::sprite_items::portal.create_sprite(0, -14);
    bn::sprite_ptr hero = bn::sprite_items::hero.create_sprite(0, 4);
    hero.set_tiles(bn::sprite_items::hero.tiles_item(), 20);  // facing north, into the gate

    fade_from_black();

    for(int frame = 0;; ++frame)
    {
        portal.set_tiles(bn::sprite_items::portal.tiles_item(), (frame / 10) % 2);
        hero.set_tiles(bn::sprite_items::hero.tiles_item(), 20 + ((frame / 30) % 2));

        if(dirty)
        {
            dirty = false;
            menu.clear();

            for(int i = 0; i < 3; ++i)
            {
                bn::string<24> item = i == selected ? "> " : "";
                item += items[i];
                item += i == selected ? " <" : "";
                text.generate(0, 34 + i * 14, item, menu);
            }
        }

        if(bn::keypad::up_pressed() || bn::keypad::down_pressed())
        {
            selected = (selected + (bn::keypad::up_pressed() ? 2 : 1)) % 3;
            bn::sound_items::sfx_ember.play(0.3);
            dirty = true;
        }

        if(bn::keypad::start_pressed() || bn::keypad::a_pressed())
        {
            bn::sound_items::sfx_select.play(0.6);
            fade_to_black();
            return targets[selected];
        }

        bn::core::update();
    }
}

scene hearth_scene(save_data& save)
{
    bn::regular_bg_ptr bg = bn::regular_bg_items::arena.create_bg(0, 0);
    bn::bg_palettes::set_fade(bn::colors::black, 0);
    bn::sprite_palettes::set_fade(bn::colors::black, 0);
    dim_bg(0.4);

    bn::sprite_text_generator text(common::variable_8x16_sprite_font);
    text_sprites header;
    text_sprites rows;
    text_sprites footer;
    int selected = 0;
    bool dirty = true;

    bn::sprite_ptr ember_icon = bn::sprite_items::ember.create_sprite(-96, -56);

    while(true)
    {
        if(dirty)
        {
            dirty = false;
            header.clear();
            rows.clear();
            footer.clear();
            text.set_left_alignment();
            text.generate(-88, -56, number_line("Embers ", save.embers), header);
            text.set_right_alignment();
            text.generate(108, -56, "THE HEARTH", header);
            text.set_left_alignment();

            for(int i = 0; i < hearth_upgrades_count; ++i)
            {
                const hearth_upgrade& up = hearth_upgrades[i];
                int level = upgrade_level(save, i);
                bn::string<48> row = i == selected ? "> " : "  ";
                row += up.name;
                row += "  ";
                row += bn::to_string<4>(level);
                row += "/";
                row += bn::to_string<4>(up.max_level);
                text.generate(-104, -28 + i * 20, row, rows);
            }

            const hearth_upgrade& sel = hearth_upgrades[selected];
            int level = upgrade_level(save, selected);
            text.generate(-104, 36, sel.description, footer);

            if(level >= sel.max_level)
            {
                text.generate(-104, 52, "Fully kindled.   B  back", footer);
            }
            else
            {
                bn::string<48> cost = "A  buy for ";
                cost += bn::to_string<8>(upgrade_cost(save, selected));
                cost += "     B  back";
                text.generate(-104, 52, cost, footer);
            }
        }

        if(bn::keypad::up_pressed())
        {
            selected = (selected + hearth_upgrades_count - 1) % hearth_upgrades_count;
            dirty = true;
        }
        else if(bn::keypad::down_pressed())
        {
            selected = (selected + 1) % hearth_upgrades_count;
            dirty = true;
        }
        else if(bn::keypad::a_pressed())
        {
            int& level = upgrade_level(save, selected);
            int cost = upgrade_cost(save, selected);

            if(level < hearth_upgrades[selected].max_level && save.embers >= cost)
            {
                save.embers -= cost;
                ++level;
                store_save(save);
                bn::sound_items::sfx_ember.play(0.7);
                dirty = true;
            }
            else
            {
                bn::sound_items::sfx_hurt.play(0.3);
            }
        }
        else if(bn::keypad::b_pressed() || bn::keypad::select_pressed())
        {
            fade_to_black(8);
            return scene::title;
        }

        bn::core::update();
    }
}

void result_scene(save_data& save, const run_result& result)
{
    ++save.runs;
    save.embers += result.embers;

    if(result.room > save.best_room)
    {
        save.best_room = result.room;
    }

    if(result.won)
    {
        ++save.wins;

        if(save.heat < max_heat)
        {
            ++save.heat;
        }
    }

    store_save(save);

    bn::bg_palettes::set_fade(bn::colors::black, 0);
    bn::sprite_palettes::set_fade(bn::colors::black, 0);
    bn::sprite_text_generator text(common::variable_8x16_sprite_font);
    text.set_center_alignment();
    text_sprites lines;

    if(result.won)
    {
        text.generate(0, -40, "THE WARDEN FALLS", lines);
        text.generate(0, -16, number_line("Heat rises to ", save.heat), lines);
    }
    else
    {
        text.generate(0, -40, "YOU BURNED OUT", lines);
        bn::string<32> room = number_line("Room ", result.room);
        room += " of ";
        room += bn::to_string<4>(rooms_per_run);
        text.generate(0, -16, room, lines);
    }

    text.generate(0, 4, number_line("Embers carried home  ", result.embers), lines);
    text.generate(0, 44, "A  return to the Hearth", lines);

    for(int frame = 0; frame < 20 || ! bn::keypad::a_pressed(); ++frame)
    {
        bn::core::update();
    }

    bn::sound_items::sfx_select.play(0.6);
    fade_to_black();
}

}
