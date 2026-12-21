// Title screen, the Hearth (meta upgrades) and the end-of-run screen.

#include "dof_scenes.h"

#include "bn_core.h"
#include "bn_keypad.h"
#include "bn_colors.h"
#include "bn_string.h"
#include "bn_vector.h"
#include "bn_camera_ptr.h"
#include "bn_optional.h"
#include "bn_sprite_ptr.h"
#include "bn_sprite_double_size_mode.h"
#include "bn_regular_bg_ptr.h"
#include "bn_bg_palettes.h"
#include "bn_math.h"
#include "bn_sprite_palettes.h"
#include "bn_sprite_text_generator.h"

#include "bn_regular_bg_items_arena_camp.h"
#include "bn_sprite_items_camp_fire.h"
#include "bn_sprite_items_camp_tent.h"
#include "bn_sprite_items_camp_pavilion.h"
#include "bn_sprite_items_door_forest.h"
#include "bn_sprite_items_props.h"
#include "bn_sprite_items_destructibles.h"
#include "bn_sprite_items_shadow.h"
#include "bn_sprite_items_ember.h"
#include "bn_sound_items.h"

#include "dof_font.h"
#include "dof_cards.h"
#include "dof_iso.h"
#include "dof_motor.h"
#include "dof_avatar.h"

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

    bn::fixed_point camp_screen_to_world(bn::fixed sx, bn::fixed sy)
    {
        bn::fixed sum = (sy - 8) * 2;
        return bn::fixed_point((sum + sx) / 2, (sum - sx) / 2);
    }

    int compute_camp_tier(const save_data& save)
    {
        int upgrades = save.up_hp + save.up_damage + save.up_dash;
        if(save.wins > 0 || upgrades >= 4 || save.heat > 0)
        {
            return 3;
        }
        if(upgrades >= 2 || save.runs >= 3)
        {
            return 2;
        }
        if(upgrades >= 1 || save.runs >= 1)
        {
            return 1;
        }
        return 0;
    }
}

scene title_scene(save_data& save)
{
    bn::camera_ptr camera = bn::camera_ptr::create(0, 0);
    bn::regular_bg_ptr bg = bn::regular_bg_items::arena_camp.create_bg(0, 0);
    bg.set_priority(3);
    bg.set_camera(camera);

    bn::sprite_text_generator text(dof::sprite_font);
    text.set_bg_priority(1);
    text.set_center_alignment();

    hero_motor motor;
    hero_avatar avatar(camera);
    bn::fixed_point start_world = camp_screen_to_world(0, 42);
    motor.reset(start_world, 0, -1);

    // Key camp station world positions
    const bn::fixed_point fire_w = camp_screen_to_world(0, 14);
    const bn::fixed_point gate_w = camp_screen_to_world(0, -82);
    const bn::fixed_point tent_w = camp_screen_to_world(-92, 4);
    const bn::fixed_point pav_w  = camp_screen_to_world(92, 4);
    const bn::fixed_point tent2_w = camp_screen_to_world(-122, 62);
    const bn::fixed_point braz_l = camp_screen_to_world(-46, -68);
    const bn::fixed_point braz_r = camp_screen_to_world(46, -68);
    const bn::fixed_point barrel_a = camp_screen_to_world(-42, 26);
    const bn::fixed_point barrel_b = camp_screen_to_world(-124, 18);

    // Always-present Campfire + North Expedition Gateway + starter supply barrel
    bn::sprite_ptr campfire = bn::sprite_items::camp_fire.create_sprite(project(fire_w, 10), 0);
    campfire.set_camera(camera);
    campfire.set_z_order(depth_z(fire_w));

    bn::sprite_ptr gate = bn::sprite_items::door_forest.create_sprite(project(gate_w, 24), 1);
    gate.set_camera(camera);
    gate.set_z_order(depth_z(gate_w) + 2);

    bn::sprite_ptr b0 = bn::sprite_items::destructibles.create_sprite(project(barrel_a, 13), 0);
    b0.set_camera(camera);
    b0.set_z_order(depth_z(barrel_a));

    // Growing camp structures toggled dynamically by camp tier (0..3)
    bn::vector<bn::sprite_ptr, 16> tier_props;
    bn::vector<bn::sprite_ptr, 2> braziers;

    auto add_large_structure = [&](const bn::sprite_item& item, const bn::fixed_point& world_pos)
    {
        // Native 1:1 4-quadrant 128x128 sprite (anchored on row 124 -> center lift = 60)
        bn::fixed_point c = project(world_pos, 60);
        int z = depth_z(world_pos);
        static constexpr int qx[4] = { -32, 32, -32, 32 };
        static constexpr int qy[4] = { -32, -32, 32, 32 };
        for(int q = 0; q < 4; ++q)
        {
            bn::sprite_ptr s = item.create_sprite(c.x().round_integer() + qx[q], c.y().round_integer() + qy[q], q);
            s.set_camera(camera);
            s.set_z_order(z);
            tier_props.push_back(bn::move(s));
        }
    };

    int tier = compute_camp_tier(save);
    auto rebuild_camp_tier = [&](int t)
    {
        tier_props.clear();
        braziers.clear();

        if(t >= 1)
        {
            add_large_structure(bn::sprite_items::camp_tent, tent_w);

            bn::sprite_ptr b1 = bn::sprite_items::destructibles.create_sprite(project(barrel_b, 13), 0);
            b1.set_camera(camera);
            b1.set_z_order(depth_z(barrel_b));
            tier_props.push_back(bn::move(b1));
        }
        if(t >= 2)
        {
            add_large_structure(bn::sprite_items::camp_pavilion, pav_w);
        }
        if(t >= 3)
        {
            add_large_structure(bn::sprite_items::camp_tent, tent2_w);

            for(const bn::fixed_point& bp : { braz_l, braz_r })
            {
                bn::sprite_ptr br = bn::sprite_items::props.create_sprite(project(bp, 14), 0);
                br.set_camera(camera);
                br.set_z_order(depth_z(bp));
                braziers.push_back(bn::move(br));
            }
        }
    };
    rebuild_camp_tier(tier);

    // Top HUD header & dynamic bottom interaction prompt
    text_sprites header;
    text_sprites prompt;
    auto refresh_header = [&]()
    {
        header.clear();
        text.generate(0, -68, "DEATH OF FIRE", header);
        bn::string<36> sub = "Camp Lv";
        sub += bn::to_string<4>(tier + 1);
        sub += "  Heat ";
        sub += bn::to_string<4>(save.heat);
        sub += "  Embers ";
        sub += bn::to_string<6>(save.embers);
        text.generate(0, -54, sub, header);
        text.generate(0, 70, "SELECT: Bestiary", header);
    };
    refresh_header();

    bn::fixed_point cam_pos = project(start_world, 12);
    cam_pos.set_x(bn::clamp(cam_pos.x(), bn::fixed(-136), bn::fixed(136)));
    cam_pos.set_y(bn::clamp(cam_pos.y(), bn::fixed(-48), bn::fixed(48)));
    camera.set_position(cam_pos);
    avatar.update(motor, 2);

    fade_from_black();

    int hovered_station = -2;
    int ledger_timer = 0;

    for(int frame = 0;; ++frame)
    {
        campfire.set_tiles(bn::sprite_items::camp_fire.tiles_item(), (frame / 10) % 2);
        for(bn::sprite_ptr& br : braziers)
        {
            br.set_tiles(bn::sprite_items::props.tiles_item(), (frame / 10) % 2);
        }

        // Press R in camp to preview camp growth tiers (Lv1 -> Lv4)
        if(bn::keypad::r_pressed())
        {
            tier = (tier + 1) % 4;
            rebuild_camp_tier(tier);
            refresh_header();
            bn::sound_items::sfx_ember.play(0.45);
        }

        if(bn::keypad::select_pressed())
        {
            bn::sound_items::sfx_select.play(0.6);
            fade_to_black();
            return scene::bestiary;
        }

        // L: the card workshop (Enhance, Awaken, Fuse, Scrap).
        if(bn::keypad::l_pressed() && cards().found_total > 0)
        {
            bn::sound_items::sfx_select.play(0.6);
            fade_to_black();
            workshop_back = scene::title;
            return scene::workshop;
        }

        // Press START anywhere in camp for quick-depart on an expedition
        // (by way of the hand of cards).
        if(bn::keypad::start_pressed())
        {
            bn::sound_items::sfx_select.play(0.6);
            fade_to_black();
            return scene::hand;
        }

        motor_input input;
        input.dx = int(bn::keypad::right_held()) - int(bn::keypad::left_held());
        input.dy = int(bn::keypad::down_held()) - int(bn::keypad::up_held());
        input.dash_pressed = bn::keypad::b_pressed();

        bn::fixed_point prev = motor.pos();
        motor.update(input, tuning(), 4, 240);
        bn::fixed_point pos = motor.pos();
        bn::fixed_point scr = project(pos, 0);

        // Keep hero inside the cozy twilight clearing & out of the campfire pit
        bool oob = scr.x() < -176 || scr.x() > 176 || scr.y() < -84 || scr.y() > 86;
        bn::fixed fx = pos.x() - fire_w.x();
        bn::fixed fy = pos.y() - fire_w.y();
        if(oob || (fx * fx + fy * fy < 16 * 16))
        {
            pos = prev;
            motor.set_pos(pos);
        }

        avatar.update(motor, 2);

        // Smooth camera follow clamped inside 512x256 campout clearing
        bn::fixed_point target = project(pos, 12);
        target.set_x(bn::clamp(target.x(), bn::fixed(-136), bn::fixed(136)));
        target.set_y(bn::clamp(target.y(), bn::fixed(-48), bn::fixed(48)));
        cam_pos.set_x(cam_pos.x() + (target.x() - cam_pos.x()) / 6);
        cam_pos.set_y(cam_pos.y() + (target.y() - cam_pos.y()) / 6);
        camera.set_position(cam_pos.x().round_integer(), cam_pos.y().round_integer());

        // Check proximity to interactive camp stations
        auto near = [&](const bn::fixed_point& p, int r) -> bool
        {
            bn::fixed dx = pos.x() - p.x();
            bn::fixed dy = pos.y() - p.y();
            return dx * dx + dy * dy < r * r;
        };

        int station = -1;
        if(near(gate_w, 42))
        {
            station = 0;  // North Expedition Gateway
        }
        else if(near(fire_w, 34))
        {
            station = 1;  // Central Campfire -> Hearth Upgrades
        }
        else if(near(pav_w, 44))
        {
            station = 2;  // East Pavilion / Training -> Movement Lab
        }
        else if(tier >= 1 && near(tent_w, 44))
        {
            station = 3;  // Main Canvas Tent -> Camp Ledger
        }

        if(ledger_timer > 0)
        {
            if(--ledger_timer == 0)
            {
                hovered_station = -2;
            }
        }
        else if(station != hovered_station)
        {
            hovered_station = station;
            prompt.clear();
            if(station == 0)
            {
                text.generate(0, 54, "A: Depart Expedition", prompt);
            }
            else if(station == 1)
            {
                text.generate(0, 54, "A: Hearth Upgrades", prompt);
            }
            else if(station == 2)
            {
                text.generate(0, 54, "A: Movement Lab", prompt);
            }
            else if(station == 3)
            {
                text.generate(0, 54, "A: Camp Ledger", prompt);
            }
            else
            {
                text.generate(0, 54, "START: Depart  L: Cards  R: Camp", prompt);
            }
        }

        if(bn::keypad::a_pressed() && station >= 0)
        {
            if(station == 0)
            {
                bn::sound_items::sfx_select.play(0.6);
                fade_to_black();
                return scene::hand;
            }
            if(station == 1)
            {
                bn::sound_items::sfx_select.play(0.6);
                fade_to_black();
                return scene::hearth;
            }
            if(station == 2)
            {
                bn::sound_items::sfx_select.play(0.6);
                fade_to_black();
                return scene::lab;
            }
            if(station == 3)
            {
                bn::sound_items::sfx_ember.play(0.5);
                prompt.clear();
                bn::string<36> msg = "Runs ";
                msg += bn::to_string<4>(save.runs);
                msg += "  Wins ";
                msg += bn::to_string<4>(save.wins);
                msg += "  Camp Lv";
                msg += bn::to_string<4>(tier + 1);
                text.generate(0, 54, msg, prompt);
                ledger_timer = 110;
            }
        }

        bn::core::update();
    }
}

scene hearth_scene(save_data& save)
{
    bn::regular_bg_ptr bg = bn::regular_bg_items::arena_camp.create_bg(0, 0);
    bn::bg_palettes::set_fade(bn::colors::black, 0);
    bn::sprite_palettes::set_fade(bn::colors::black, 0);
    dim_bg(0.4);

    bn::sprite_text_generator text(dof::sprite_font);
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
    bn::sprite_text_generator text(dof::sprite_font);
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
    bn::string<40> found = number_line("Cards found  ", result.cards_found);
    if(result.gems > 0)
    {
        found += "   Gems  ";
        found += bn::to_string<4>(result.gems);
    }
    text.generate(0, 18, found, lines);
    for(int i = 0; i < result.best_count; ++i)
    {
        text.generate(0, 30 + i * 11, card_title(card_id{ result.best_kind[i], result.best_tier[i] }), lines);
    }
    text.generate(0, 66, "A  return to the Hearth", lines);

    for(int frame = 0; frame < 20 || ! bn::keypad::a_pressed(); ++frame)
    {
        bn::core::update();
    }

    bn::sound_items::sfx_select.play(0.6);
    fade_to_black();

    // Free this screen's text before the next scene draws: sprite memory
    // is handed back on the next frame, and the screen is black anyway.
    lines.clear();
    bn::core::update();
}

}
