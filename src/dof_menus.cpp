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
#include "bn_bg_palette_item.h"
#include "bn_bg_palettes.h"
#include "bn_math.h"
#include "bn_random.h"
#include "bn_sprite_palettes.h"
#include "bn_sprite_text_generator.h"
#include "bn_sprite_tiles.h"
#include "bn_sprites.h"

#include "bn_regular_bg_items_arena_camp.h"
#include "bn_regular_bg_items_menu_camp_bg.h"
#include "bn_regular_bg_items_menu_camp_open_bg.h"
#include "bn_regular_bg_items_menu_hearth_bg.h"
#include "bn_regular_bg_items_menu_hero_stats_bg.h"
#include "bn_regular_bg_items_menu_stat_popup_bg.h"
#include "bn_regular_bg_items_menu_dialog_bg.h"
#include "bn_sprite_items_portrait_sky_64.h"
#include "bn_sprite_items_portrait_sai_64.h"
#include "bn_sprite_items_portrait_rose_64.h"
#include "bn_sprite_items_portrait_wren_64.h"
#include "bn_sprite_items_portrait_tor_64.h"
#include "bn_sprite_items_portrait_bram_64.h"
#include "bn_sprite_items_portrait_pip_64.h"
#include "bn_sprite_items_portrait_vesper_64.h"
#include "bn_sprite_items_card_ui_pills.h"
#include "bn_sprite_items_card_ui_stats.h"
#include "bn_sprite_items_menu_ui_pip.h"
#include "bn_sprite_items_camp_fire.h"
#include "bn_sprite_items_camp_tent.h"
#include "bn_sprite_items_camp_pavilion.h"
#include "bn_sprite_items_camp_npcs.h"
#include "bn_sprite_items_camp_stations.h"
#include "bn_sprite_items_camp_buildings.h"
#include "bn_sprite_items_camp_seating.h"
#include "bn_sprite_items_hero_ash.h"
#include "bn_sprite_items_camp_hero_sky.h"
#include "bn_sprite_items_camp_hero_sai.h"
#include "bn_sprite_items_camp_hero_rose.h"
#include "bn_sprite_items_camp_hero_wren.h"
#include "bn_sprite_items_camp_hero_tor.h"
#include "bn_sprite_tiles_ptr.h"
#include "dof_camp_heroes.h"
#include "bn_sprite_items_shadow.h"
#include "bn_sprite_items_door_forest.h"
#include "bn_sprite_items_props.h"
#include "bn_sprite_items_destructibles.h"
#include "bn_sprite_items_shadow.h"
#include "bn_sprite_items_ember.h"
#include "bn_sound_items.h"

#include "dof_font.h"
#include "dof_cards.h"
#include "dof_combat_art.h"
#include "dof_menu.h"
#include "dof_iso.h"
#include "dof_motor.h"
#include "dof_avatar.h"

namespace dof
{

menu_probe_t menu_probe;
camp_roster_probe_t camp_roster_probe;
bool camp_wake_up = false;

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

    // The camp menu (SELECT): everywhere you can go from camp.
    struct camp_item
    {
        const char* name;
        const char* help;
        scene to;
    };

    constexpr camp_item camp_items[] = {
        { "Set out", "Pick your hand and go", scene::hand },
        { "Cards", "Enhance, awaken, fuse", scene::workshop },
        { "Hearth", "Buy upgrades", scene::hearth },
        { "Bestiary", "Read about your foes", scene::bestiary },
        { "Training", "Tune how you move", scene::lab },
    };
    constexpr int camp_items_count = sizeof(camp_items) / sizeof(camp_items[0]);
}

scene title_scene(save_data& save)
{
    bn::camera_ptr camera = bn::camera_ptr::create(0, 0);
    bn::regular_bg_ptr bg = bn::regular_bg_items::arena_camp.create_bg(0, 0);
    bg.set_priority(3);
    bg.set_camera(camera);

    // 4 Unlockable Camp Skins (0=Woodland Lv1, 1=Autumn Lv2, 2=Winter Lv3, 3=Volcanic Lv4)
    static constexpr bn::color camp_autumn_colors[16] = {
        bn::color( 0,  0,  0), bn::color( 4,  2,  3), bn::color( 6,  3,  3), bn::color( 8,  4,  4),
        bn::color(10,  5,  4), bn::color(12,  6,  4), bn::color(14,  7,  4), bn::color(15,  8,  5),
        bn::color(17,  9,  5), bn::color(18, 11,  6), bn::color(19, 12,  6), bn::color(21, 13,  7),
        bn::color(22, 15,  8), bn::color(24, 17,  9), bn::color(25, 19, 11), bn::color(27, 22, 14),
    };
    static constexpr bn::color camp_winter_colors[16] = {
        bn::color( 0,  0,  0), bn::color( 2,  3,  6), bn::color( 4,  5,  9), bn::color( 5,  7, 11),
        bn::color( 7,  9, 13), bn::color( 8, 11, 15), bn::color(10, 13, 17), bn::color(12, 15, 19),
        bn::color(14, 17, 21), bn::color(16, 19, 23), bn::color(18, 21, 25), bn::color(20, 23, 26),
        bn::color(22, 24, 27), bn::color(24, 26, 28), bn::color(26, 28, 30), bn::color(29, 30, 31),
    };
    static constexpr bn::color camp_volcanic_colors[16] = {
        bn::color( 0,  0,  0), bn::color( 2,  1,  3), bn::color( 3,  2,  4), bn::color( 5,  3,  5),
        bn::color( 6,  4,  6), bn::color( 7,  5,  7), bn::color( 8,  6,  8), bn::color(10,  7,  9),
        bn::color(11,  8, 10), bn::color(13,  9, 10), bn::color(15, 10, 10), bn::color(17, 11, 10),
        bn::color(19, 12, 10), bn::color(21, 13, 10), bn::color(24, 15, 10), bn::color(27, 17, 11),
    };
    static constexpr bn::bg_palette_item camp_pal_autumn(camp_autumn_colors, bn::bpp_mode::BPP_4);
    static constexpr bn::bg_palette_item camp_pal_winter(camp_winter_colors, bn::bpp_mode::BPP_4);
    static constexpr bn::bg_palette_item camp_pal_volcanic(camp_volcanic_colors, bn::bpp_mode::BPP_4);
    static constexpr const char* camp_skin_names[4] = { "Woodland", "Autumn", "Winter", "Volcanic" };

    auto apply_camp_skin = [&](int skin)
    {
        int s = bn::clamp(skin, 0, 3);
        if(s == 1)      bg.set_palette(camp_pal_autumn);
        else if(s == 2) bg.set_palette(camp_pal_winter);
        else if(s == 3) bg.set_palette(camp_pal_volcanic);
        else            bg.set_palette(bn::regular_bg_items::arena_camp.palette_item());
    };
    apply_camp_skin(save.camp_skin);

    bn::sprite_text_generator text(dof::sprite_font);
    text.set_bg_priority(0);
    menu_probe = menu_probe_t();
    camp_roster_probe = camp_roster_probe_t();

    hero_motor motor;
    hero_avatar avatar(camera);
    avatar.set_hero_variant(save.active_hero);
    bn::fixed_point start_world = camp_screen_to_world(0, 42);
    motor.reset(start_world, 0, -1);

    // Key central camp coordinates (512x256 clearing)
    const bn::fixed_point fire_w = camp_screen_to_world(0, 14);
    const bn::fixed_point gate_w = camp_screen_to_world(0, -82);
    const bn::fixed_point braz_l = camp_screen_to_world(-46, -68);
    const bn::fixed_point braz_r = camp_screen_to_world(46, -68);
    const bn::fixed_point barrel_a = camp_screen_to_world(-48, -14);

    // 4 Rearrangeable Camp Plots (0=NW, 1=NE, 2=SW, 3=SE) so players can move any building/quarter!
    struct plot_geom
    {
        int bld_x, bld_y;
        int npc_x, npc_y;
        int p1_x,  p1_y;
        int p2_x,  p2_y;
        int brz_x, brz_y;
        int brl_x, brl_y;
        int cam_x, cam_y;
    };
    static constexpr plot_geom camp_plots[4] = {
        // 0: NW Plot
        { -116, -38,  -86, -12, -124,  -6,  -62, -20,  -56, -36, -148,  -8,  -92, -24 },
        // 1: NE Plot
        {  116, -38,   86, -12,  124,  -6,   62, -20,   56, -36,  148,  -8,   92, -24 },
        // 2: SW Plot
        { -116,  62,  -80,  64,  -56,  56, -144,  74,  -60,  78, -148,  56,  -92,  46 },
        // 3: SE Plot
        {  116,  62,   80,  64,   56,  56,  144,  74,   60,  78,  148,  56,   92,  46 },
    };

    // Dynamic interaction positions updated whenever Camp rebuilds or buildings are moved
    bn::fixed_point bram_w, anvil_w, furnace_w, tent_w;
    bn::fixed_point pip_w, stall_w;
    bn::fixed_point vesper_w, rune_w;
    bn::fixed_point rack_w, dummy_w;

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

    // Growing bespoke camp buildings + seating ring + modular station props + rescued camp residents
    bn::vector<bn::sprite_ptr, 24> tier_props;
    bn::vector<bn::sprite_ptr, 8> station_props;
    bn::vector<bn::sprite_ptr, 6> braziers;
    struct camp_npc
    {
        bn::sprite_ptr sprite;
        bn::sprite_ptr shadow;
        bn::fixed base_y;
        int base_frame;
        bool is_companion;
    };
    bn::vector<camp_npc, 4> residents;
    bool has_vesper = false;
    bool has_bram = false;
    bool has_pip = false;
    bool has_kael = false;

    auto add_building = [&](const bn::fixed_point& world_pos, int frame_idx)
    {
        // Bespoke 64x64 Camp Building (bottom-anchored lift = 28 -> walks cleanly in front & behind!)
        if(auto s = bn::sprite_items::camp_buildings.create_sprite_optional(project(world_pos, 28), frame_idx))
        {
            s->set_camera(camera);
            s->set_z_order(depth_z(world_pos));
            tier_props.push_back(bn::move(*s));
        }
    };

    // Crimson companion palette for Kael sitting by the fire when player is Sky
    static constexpr bn::color kael_colors[16] = {
        bn::color(31,  0, 31), bn::color( 6,  4,  5), bn::color( 7,  6,  6), bn::color(11,  9,  9),
        bn::color(19,  5,  6), bn::color(17, 13,  9), bn::color(24, 17, 11), bn::color(28, 21, 14),
        bn::color(17, 12,  8), bn::color(20, 16,  6), bn::color(26, 22,  8), bn::color(13,  9,  6),
        bn::color(29, 10,  9), bn::color(18, 18, 17), bn::color(31, 22, 18), bn::color(28, 27, 23),
    };
    static constexpr bn::sprite_palette_item kael_palette(kael_colors, bn::bpp_mode::BPP_4);

    struct seated_hero { bn::sprite_ptr sprite; int hero; };
    bn::vector<seated_hero, 4> seated_heroes;
    const bn::fixed_point hero_places[] = {
        camp_screen_to_world(-30,26), camp_screen_to_world(-26,-4),
        camp_screen_to_world(30,26), camp_screen_to_world(26,-4),
        camp_screen_to_world(-30,-10),camp_screen_to_world(58,10)
    };
    const bn::sprite_item* hero_seat_items[] = {
        &bn::sprite_items::camp_hero_sky, &bn::sprite_items::camp_hero_sky,
        &bn::sprite_items::camp_hero_sai, &bn::sprite_items::camp_hero_rose,
        &bn::sprite_items::camp_hero_wren,&bn::sprite_items::camp_hero_tor
    };
    auto rebuild_heroes = [&]()
    {
        seated_heroes.clear();
        camp_roster_probe.active = save.active_hero;
        camp_roster_probe.seated_mask = 0;
        camp_roster_probe.seated_count = 0;
        camp_roster_probe.wren_frame=-1;
        camp_roster_probe.wren_x=hero_places[4].x().data();
        camp_roster_probe.wren_y=hero_places[4].y().data();
        camp_roster_probe.tor_frame=-1;
        camp_roster_probe.tor_x=hero_places[5].x().data();
        camp_roster_probe.tor_y=hero_places[5].y().data();
        for(int i=0; i<6; ++i)
        {
            if(i<4)
            {
                camp_roster_probe.frames[i] = -1;
                camp_roster_probe.seat_x[i] = hero_places[i].x().data();
                camp_roster_probe.seat_y[i] = hero_places[i].y().data();
            }
            if(i == 1 || i == save.active_hero) continue; // retired legacy slot
            auto made = hero_seat_items[i]->create_sprite_optional(project(hero_places[i],13),0);
            if(!made) continue;
            made->set_camera(camera);
            made->set_z_order(depth_z(hero_places[i]));
            made->set_horizontal_flip(i == 2 || i == 3 || i == 5);
            seated_heroes.push_back(seated_hero{ bn::move(*made), i });
            camp_roster_probe.seated_mask |= 1 << i;
            ++camp_roster_probe.seated_count;
        }
    };

    auto add_resident = [&](const bn::fixed_point& world_pos, int base_frame, bool is_companion, bool face_left = true)
    {
        // Seated playable warriors sit perched on top of their campfire seat (lift=17, z-2)
        bn::fixed_point spr_pos = project(world_pos, is_companion ? 17 : 13);
        bn::optional<bn::sprite_ptr> spr = is_companion
            ? bn::sprite_items::hero_ash.create_sprite_optional(spr_pos, 0)
            : bn::sprite_items::camp_npcs.create_sprite_optional(spr_pos, base_frame);
        bn::optional<bn::sprite_ptr> sh = bn::sprite_items::shadow.create_sprite_optional(project(world_pos, 2));
        if(! spr || ! sh)
        {
            return;
        }
        spr->set_camera(camera);
        spr->set_z_order(is_companion ? (depth_z(world_pos) - 2) : depth_z(world_pos));
        if(is_companion)
        {
            spr->set_horizontal_flip(face_left);
            if(save.active_hero == 0)
            {
                spr->set_palette(kael_palette);
            }
            sh->set_visible(false);  // seated on a campfire log/stool
        }
        sh->set_camera(camera);
        sh->set_z_order(1000);
        sh->set_blending_enabled(true);
        residents.push_back(camp_npc{ bn::move(*spr), bn::move(*sh), spr_pos.y(), base_frame, is_companion });
    };

    auto add_station_prop = [&](const bn::fixed_point& world_pos, int frame_idx)
    {
        if(auto spr = bn::sprite_items::camp_stations.create_sprite_optional(project(world_pos, 13), frame_idx))
        {
            spr->set_camera(camera);
            spr->set_z_order(depth_z(world_pos));
            station_props.push_back(bn::move(*spr));
        }
    };

    auto add_brazier = [&](const bn::fixed_point& world_pos)
    {
        if(auto br = bn::sprite_items::props.create_sprite_optional(project(world_pos, 14), 0))
        {
            br->set_camera(camera);
            br->set_z_order(depth_z(world_pos));
            braziers.push_back(bn::move(*br));
        }
    };

    auto add_barrel = [&](const bn::fixed_point& world_pos)
    {
        if(auto b = bn::sprite_items::destructibles.create_sprite_optional(project(world_pos, 13), 0))
        {
            b->set_camera(camera);
            b->set_z_order(depth_z(world_pos));
            tier_props.push_back(bn::move(*b));
        }
    };

    auto add_seat = [&](int sx, int sy, int frame_idx, bool flip_x = false)
    {
        bn::fixed_point wp = camp_screen_to_world(sx, sy);
        if(auto s = bn::sprite_items::camp_seating.create_sprite_optional(project(wp, 13), frame_idx))
        {
            s->set_camera(camera);
            s->set_z_order(depth_z(wp));
            s->set_horizontal_flip(flip_x);
            tier_props.push_back(bn::move(*s));
        }
    };

    int tier = camp_tier(save);
    auto rebuild_camp_tier = [&](int t)
    {
        tier_props.clear();
        station_props.clear();
        braziers.clear();
        residents.clear();

        // Granular visual level (1..10) — every Camp Level visibly expands the clearing!
        int lv = bn::max(camp_rank(save), t == 0 ? 1 : t == 1 ? 2 : t == 2 ? 5 : 10);

        // Populate rescued Camp residents (or unlock progressively as Camp levels up!)
        has_vesper = ((save.rescued_mask & rescue_sage) != 0)  || (lv >= 2);
        has_bram   = ((save.rescued_mask & rescue_smith) != 0) || (lv >= 3);
        has_pip    = ((save.rescued_mask & rescue_shop) != 0)  || (lv >= 5);
        has_kael   = ((save.rescued_mask & rescue_ash) != 0)   || (lv >= 7);

        // 0. Bram's Card Forge (Lv3 Anvil -> Lv4 Forge Hall + Furnace -> Lv8 Barrel -> Lv9 Brazier)
        {
            const plot_geom& pg = camp_plots[quarter_plot(save, 0)];
            bram_w    = camp_screen_to_world(pg.npc_x, pg.npc_y);
            anvil_w   = camp_screen_to_world(pg.p1_x,  pg.p1_y);
            furnace_w = camp_screen_to_world(pg.p2_x,  pg.p2_y);
            tent_w    = camp_screen_to_world(pg.bld_x, pg.bld_y);
            if(has_bram)
            {
                add_resident(bram_w, 0, false);
                add_station_prop(anvil_w, 0);
                if(lv >= 4)
                {
                    add_building(tent_w, 0);
                    add_station_prop(furnace_w, 1);
                }
                if(lv >= 8)
                {
                    add_barrel(camp_screen_to_world(pg.brl_x, pg.brl_y));
                }
                if(lv >= 9)
                {
                    add_brazier(camp_screen_to_world(pg.brz_x, pg.brz_y));
                }
            }
        }

        // 1. Pip's Gem Bazaar (Lv5 Stall + Bazaar Booth -> Lv8 Barrel -> Lv9 Brazier)
        {
            const plot_geom& pg = camp_plots[quarter_plot(save, 1)];
            pip_w   = camp_screen_to_world(pg.npc_x, pg.npc_y);
            stall_w = camp_screen_to_world(pg.p1_x,  pg.p1_y);
            if(has_pip)
            {
                add_resident(pip_w, 2, false);
                add_station_prop(stall_w, 2);
                if(lv >= 5)
                {
                    add_building(camp_screen_to_world(pg.bld_x, pg.bld_y), 1);
                }
                if(lv >= 8)
                {
                    add_barrel(camp_screen_to_world(pg.brl_x, pg.brl_y));
                }
                if(lv >= 9)
                {
                    add_brazier(camp_screen_to_world(pg.brz_x, pg.brz_y));
                }
            }
        }

        // 2. Vesper's Ember Sanctum (Lv2 Runestone -> Lv6 Arcane Sanctum -> Lv9 Sacred Brazier)
        {
            const plot_geom& pg = camp_plots[quarter_plot(save, 2)];
            vesper_w = camp_screen_to_world(pg.npc_x, pg.npc_y);
            rune_w   = camp_screen_to_world(pg.p1_x,  pg.p1_y);
            if(has_vesper)
            {
                add_resident(vesper_w, 4, false);
                add_station_prop(rune_w, 3);
                if(lv >= 6)
                {
                    add_building(camp_screen_to_world(pg.bld_x, pg.bld_y), 2);
                }
                if(lv >= 9)
                {
                    add_brazier(camp_screen_to_world(pg.brz_x, pg.brz_y));
                }
            }
        }

        // 3. Warrior's Sparring Lodge (Lv7 Lodge + Weapon Rack + Dummy -> Lv9 Watch Brazier)
        {
            const plot_geom& pg = camp_plots[quarter_plot(save, 3)];
            rack_w  = camp_screen_to_world(pg.p1_x,  pg.p1_y);
            dummy_w = camp_screen_to_world(pg.p2_x,  pg.p2_y);
            if(has_kael)
            {
                add_station_prop(rack_w, 4);
                if(lv >= 7)
                {
                    add_building(camp_screen_to_world(pg.bld_x, pg.bld_y), 3);
                    add_station_prop(dummy_w, 5);
                }
                if(lv >= 9)
                {
                    add_brazier(camp_screen_to_world(pg.brz_x, pg.brz_y));
                }
            }
        }

        // Growing campfire seating circle around (0, 14) — south approach stays open!
        add_seat(-30, 12, 0);               // Lv 1: mossy log seat
        if(lv >= 2) add_seat( 28, 10, 1);   // Lv 2: carved oak stump stool
        if(lv >= 3) add_seat(-22, -4, 1);   // Lv 3: 2nd oak stump stool
        if(lv >= 4) add_seat( 22, -4, 2);   // Lv 4: crimson-cushioned camp stool
        if(lv >= 6) add_seat( 30, 26, 2);   // Lv 6: 2nd crimson stool
        if(lv >= 8)
        {
            add_seat(  0, -10, 3);          // Lv 8: crafted timber hearth bench + 7th seat
            add_seat(-30,  26, 2, true);
        }

        // Lv 10: Grand Hearth twin North Expedition Gate braziers
        if(lv >= 10)
        {
            add_brazier(braz_l);
            add_brazier(braz_r);
        }
        rebuild_heroes();
    };
    rebuild_camp_tier(tier);

    // A header and a help bar over the camp. The help bar says what A does
    // at the station you're at, or which buttons open the menu and set out.
    bn::regular_bg_ptr hud = bn::regular_bg_items::menu_camp_bg.create_bg(8, 48);
    hud.set_priority(0);
    menu::fonts fonts;
    bn::vector<bn::sprite_ptr, 20> header;
    bn::vector<bn::sprite_ptr, 20> prompt;
    bn::vector<bn::sprite_ptr, 40> lines;       // the open menu
    menu::help_bar help;

    auto add = [&](const bn::sprite_item& item, int x, int y, int frame, bn::ivector<bn::sprite_ptr>& to)
    {
        if(auto sprite = item.create_sprite_optional(x, y, frame))
        {
            sprite->set_bg_priority(0);
            to.push_back(bn::move(*sprite));
        }
    };
    auto write = [&](int x, int y, const bn::string_view& line, bn::ivector<bn::sprite_ptr>& to)
    {
        if(! text.generate_optional(x, y, line, to))
        {
            ++menu_probe.dropped;
        }
    };
    auto draw_header = [&]()
    {
        header.clear();
        menu::plain_text(text);
        text.set_left_alignment();
        write(-108, menu::header_y, "Death of Fire", header);
        write(6, menu::header_y, number_line("Heat ", save.heat), header);
        add(bn::sprite_items::ember, 68, menu::header_y, 0, header);
        write(77, menu::header_y, bn::to_string<8>(save.embers), header);
    };
    draw_header();

    auto draw_prompt = [&](int station)
    {
        prompt.clear();
        menu::plain_text(text);
        text.set_left_alignment();
        if(station >= 0)
        {
            const char* names[] = {
                "Set out",
                "Vesper: Skill Tree",
                "Training",
                "Camp record",
                "Bram: Card Smith",
                "Pip: Gem Bazaar",
                save.active_hero == 0 ? "Play as Kael" : "Play as Sky",
                "Stoke the Fire",
            };
            add(bn::sprite_items::card_ui_keys, -105, menu::help_y, menu::key_a, prompt);
            constexpr const char* hero_labels[] = { "Play as Sky", "Play as Kael", "Play as Sai", "Play as Rose", "Play as Wren", "Play as Tor" };
            write(-94, menu::help_y, station >= 8 ? hero_labels[station-8] : names[station], prompt);
        }
        else
        {
            add(bn::sprite_items::card_ui_pills, -92, menu::help_y, 0, prompt);
            write(-74, menu::help_y, "Menu", prompt);
        }
        add(bn::sprite_items::card_ui_pills, 73, menu::help_y, 1, prompt);
        write(90, menu::help_y, "Go", prompt);
    };

    auto animate_camp = [&](int frame)
    {
        campfire.set_tiles(bn::sprite_items::camp_fire.tiles_item(), (frame / 10) % 2);
        for(bn::sprite_ptr& br : braziers)
        {
            br.set_tiles(bn::sprite_items::props.tiles_item(), (frame / 10) % 2);
        }
        for(camp_npc& npc : residents)
        {
            if(npc.is_companion)
            {
                // Placeholder seated campfire idle animation (gentle breathing bob; swap in custom seated frames later)
                npc.sprite.set_y(npc.base_y - ((frame / 22) % 2));
            }
            else
            {
                npc.sprite.set_tiles(bn::sprite_items::camp_npcs.tiles_item(), npc.base_frame + ((frame / 28) % 2));
            }
        }
        for(seated_hero& hero : seated_heroes)
        {
            int id = hero.hero;
            int phase = (frame + id*17) % (id == 3 ? 144 : id == 2 ? 80 : 112);
            int pose = id == 3 ? (phase < 52 ? 0 : phase < 84 ? 1 : phase < 100 ? 2 : 3) :
                       id == 2 ? (phase < 24 ? 0 : phase < 36 ? 1 : phase < 44 ? 2 : 3) :
                                 (phase < 36 ? 0 : phase < 60 ? 1 : phase < 68 ? 2 : 3);
            if(id==4) pose=((frame+id*17)/16)%6;
            if(id==5) pose=((frame+id*17)/20)%4;
            // Not set_tiles_ref: just after the seats are rebuilt, the old sprite's
            // tiles are still loaded, and loading them twice stops the game.
            if(auto tiles = hero_seat_items[id]->tiles_item().create_tiles_optional(pose)) hero.sprite.set_tiles(*tiles);
            if(id==5) camp_roster_probe.tor_frame=pose;
            else if(id==4) camp_roster_probe.wren_frame=pose;
            else camp_roster_probe.frames[id] = pose;
        }
    };

    // ------------------------------------------------------------ dialog
    // Portrait dialog box: 64x64 character portrait in a gilded frame, gold
    // name plate, word-wrapped typewriter text. A finishes / advances a page,
    // B skips the rest of the conversation.
    struct talk_page
    {
        const bn::sprite_item* portrait;
        const char* name;
        const char* text;
    };

    auto talk = [&](const talk_page* pages, int count, int& frame)
    {
        prompt.clear();
        bn::core::update();
        hud.set_item(bn::regular_bg_items::menu_dialog_bg);

        constexpr int text_x = -38;
        constexpr int name_y = 24;
        constexpr int line_y0 = 39;
        constexpr int line_gap = 13;
        constexpr int wrap_w = 146;
        constexpr int max_lines = 3;

        bn::optional<bn::sprite_ptr> portrait;
        bn::vector<bn::sprite_ptr, 12> name_spr;
        bn::vector<bn::sprite_ptr, 30> done_spr;    // finished lines of the page
        bn::vector<bn::sprite_ptr, 10> live_spr;    // the line being typed
        bn::optional<bn::sprite_ptr> next_mark;
        const bn::sprite_item* shown_portrait = nullptr;

        for(int p = 0; p < count; ++p)
        {
            const talk_page& page = pages[p];

            // Portrait + name plate (only rebuilt when the speaker changes)
            if(page.portrait != shown_portrait)
            {
                portrait.reset();
                bn::core::update();
                shown_portrait = page.portrait;
                portrait = page.portrait->create_sprite_optional(-79, 43, 0);
                if(portrait)
                {
                    portrait->set_bg_priority(0);
                }
                name_spr.clear();
                text.set_left_alignment();
                menu::color_text(text, fonts.tiers[card_tier_count - 1]);
                (void) text.generate_optional(text_x, name_y, page.name, name_spr);
            }

            // Word-wrap the page into at most 3 lines that fit the panel
            menu::plain_text(text);
            bn::string<48> wrapped[max_lines];
            int line_count = 0;
            {
                bn::string<48> cur;
                const char* s = page.text;
                while(*s && line_count < max_lines)
                {
                    bn::string<24> word;
                    while(*s == ' ') ++s;
                    while(*s && *s != ' ' && word.size() < 23) word.push_back(*s++);
                    if(word.empty()) break;
                    bn::string<48> trial = cur;
                    if(! trial.empty()) trial.push_back(' ');
                    trial.append(word);
                    if(text.width(trial) > wrap_w && ! cur.empty())
                    {
                        wrapped[line_count++] = cur;
                        cur = word;
                    }
                    else
                    {
                        cur = trial;
                    }
                }
                if(! cur.empty() && line_count < max_lines) wrapped[line_count++] = cur;
            }

            // Typewriter reveal: 1 char every 2 frames, A completes the page
            done_spr.clear();
            live_spr.clear();
            next_mark.reset();
            int line = 0;
            int chars = 0;
            int tick = 0;
            bool typing = true;
            bool skip_all = false;
            while(true)
            {
                if(typing)
                {
                    bool finish = bn::keypad::a_pressed() && tick > 2;
                    if(finish)
                    {
                        live_spr.clear();
                        for(int l = line; l < line_count; ++l)
                        {
                            (void) text.generate_optional(text_x, line_y0 + l * line_gap, wrapped[l], done_spr);
                        }
                        typing = false;
                    }
                    else if(tick % 2 == 0)
                    {
                        ++chars;
                        if(chars > wrapped[line].size())
                        {
                            // line complete: bank it and start the next one
                            live_spr.clear();
                            (void) text.generate_optional(text_x, line_y0 + line * line_gap, wrapped[line], done_spr);
                            ++line;
                            chars = 0;
                            if(line >= line_count) typing = false;
                        }
                        else
                        {
                            live_spr.clear();
                            bn::string_view part(wrapped[line].data(), chars);
                            (void) text.generate_optional(text_x, line_y0 + line * line_gap, part, live_spr);
                            if(chars % 3 == 1 && wrapped[line][chars - 1] != ' ')
                            {
                                bn::sound_items::sfx_select.play_optional(0.12, bn::fixed(1.3) + bn::fixed(chars % 4) / 10, 0);
                            }
                        }
                    }
                    if(! typing)
                    {
                        next_mark = bn::sprite_items::card_ui_keys.create_sprite_optional(104, 66, menu::key_a);
                        if(next_mark) next_mark->set_bg_priority(0);
                    }
                }
                else
                {
                    if(next_mark) next_mark->set_y(66 - ((frame / 16) % 2));
                    if(bn::keypad::a_pressed())
                    {
                        bn::sound_items::sfx_select.play(0.3);
                        break;
                    }
                }
                if(bn::keypad::b_pressed() && tick > 2)
                {
                    skip_all = true;
                    break;
                }
                ++tick;
                animate_camp(++frame);
                bn::core::update();
            }
            if(skip_all)
            {
                bn::sound_items::sfx_select.play(0.3);
                break;
            }
        }

        portrait.reset();
        name_spr.clear();
        done_spr.clear();
        live_spr.clear();
        next_mark.reset();
        menu::plain_text(text);
        text.set_left_alignment();
        bn::core::update();
        hud.set_item(bn::regular_bg_items::menu_camp_bg);
        draw_header();
    };

    // Met-at-camp flags live in the high bits of rescued_mask (low bits = rescued)
    constexpr int met_vesper = 1 << 8;
    constexpr int met_bram   = 1 << 9;
    constexpr int met_pip    = 1 << 10;

    const bn::sprite_item* hero_portraits[6] = {
        &bn::sprite_items::portrait_sky_64, &bn::sprite_items::portrait_sky_64,
        &bn::sprite_items::portrait_sai_64, &bn::sprite_items::portrait_rose_64,
        &bn::sprite_items::portrait_wren_64, &bn::sprite_items::portrait_tor_64,
    };
    static constexpr const char* hero_names[6] = { "Sky", "Sky", "Sai", "Rose", "Wren", "Tor" };
    static constexpr const char* hero_swap_lines[6][2] = {
        { "My turn. The fire's still warm - let's not keep it waiting.",  "Alright. One more run, and this time we come home." },
        { "My turn. The fire's still warm - let's not keep it waiting.",  "Alright. One more run, and this time we come home." },
        { "Finally! My blades were getting bored. Point me at something!", "Quick in, quicker out. Try to keep up!" },
        { "Steady breath, clean cut. I'm ready when you are.",              "The woods won't clear themselves. Let's go." },
        { "I've marked the trail ahead. Stay behind my arrows.",            "Eyes up. I see everything out there." },
        { "HA! About time! Me and the axe have been itching for this!",     "Let 'em come. Tor's got broad shoulders." },
    };

    auto talk_npc = [&](int who, int& frame)
    {
        // who: 0 = Bram, 1 = Pip, 2 = Vesper
        const bn::sprite_item* pt = who == 0 ? &bn::sprite_items::portrait_bram_64 :
                                    who == 1 ? &bn::sprite_items::portrait_pip_64 :
                                               &bn::sprite_items::portrait_vesper_64;
        const char* nm = who == 0 ? "Bram" : who == 1 ? "Pip" : "Vesper";
        int met_bit = who == 0 ? met_bram : who == 1 ? met_pip : met_vesper;
        bool first = (save.rescued_mask & met_bit) == 0;

        if(first)
        {
            static constexpr const char* intro[3][3] = {
                { "You pulled me out of that mess. Name's Bram - I mend things.",
                  "Bring me the cards you find out there and I'll hammer 'em stronger.",
                  "Spares, embers, a bit of patience. That's all it takes." },
                { "Pip, purveyor of shiny things! Saved by a hero, how dashing.",
                  "Embers for gems, gems for power. Fair trades, mostly.",
                  "Stoke that fire higher and I'll bring out the good stock." },
                { "Ah... the ember in you burns brighter than you know.",
                  "I am Vesper. I can teach you to draw strength from it.",
                  "Bring me embers and we shall kindle your skills together." },
            };
            talk_page pages[3] = {
                { pt, nm, intro[who][0] }, { pt, nm, intro[who][1] }, { pt, nm, intro[who][2] },
            };
            talk(pages, 3, frame);
            save.rescued_mask |= met_bit;
            store_save(save);
            return;
        }

        static constexpr const char* greet[3][4] = {
            { "Forge is hot. What've you brought me?",
              "Careful with that edge - it's sharper than it looks.",
              "Every card's got more in it. You just have to strike it right.",
              "Back in one piece? Good. Let's see your cards." },
            { "Back again? My gems missed you. Well, your embers did.",
              "Today's special: everything! Prices may vary.",
              "Shiny, rare, possibly cursed. Take a look!",
              "Ah, my favorite customer. Don't tell the others." },
            { "Sit. Breathe. Let the fire speak to you.",
              "Each ember you carry home is a lesson learned.",
              "The flame grows with you. Shall we tend it?",
              "Your spirit flickers... yet it endures." },
        };
        talk_page page = { pt, nm, greet[who][(save.runs + frame / 7) % 4] };
        talk(&page, 1, frame);
    };

    auto talk_no_cards = [&](int& frame)
    {
        talk_page page = { &bn::sprite_items::portrait_bram_64, "Bram",
                           "Nothing to work with yet. Find me some cards out there first!" };
        talk(&page, 1, frame);
    };

    // Interactive Camp Layout Editor: glide camera across the 4 plots (NW/NE/SW/SE)
    // and swap any two buildings + residents + station props, persisted to SRAM!
    auto open_layout_editor = [&](int frame)
    {
        static constexpr const char* plot_names[4] = { "NW", "NE", "SW", "SE" };
        static constexpr const char* quarter_names[4] = { "Forge", "Bazaar", "Sanctum", "Lodge" };
        auto quarter_at_plot = [&](int pl) -> int
        {
            for(int q = 0; q < 4; ++q)
            {
                if(quarter_plot(save, q) == pl) return q;
            }
            return 0;
        };

        menu::direction_keys keys;
        lines.clear();
        help.clear();
        prompt.clear();
        bn::core::update();
        hud.set_item(bn::regular_bg_items::menu_camp_bg);
        rebuild_camp_tier(tier);

        int sel_plot = 0;
        int picked_plot = -1;
        bool dirty = true;
        bn::fixed_point edit_cam = camera.position();

        while(true)
        {
            const plot_geom& pg = camp_plots[sel_plot];
            edit_cam.set_x(edit_cam.x() + (bn::fixed(pg.cam_x) - edit_cam.x()) / 6);
            edit_cam.set_y(edit_cam.y() + (bn::fixed(pg.cam_y) - edit_cam.y()) / 6);
            camera.set_position(edit_cam.x().round_integer(), edit_cam.y().round_integer());

            if(dirty)
            {
                dirty = false;
                prompt.clear();
                menu::plain_text(text);
                text.set_left_alignment();
                int q_cur = quarter_at_plot(sel_plot);
                bn::string<32> msg;
                if(picked_plot < 0)
                {
                    msg = plot_names[sel_plot];
                    msg += ": ";
                    msg += quarter_names[q_cur];
                    msg += "  A:Move";
                }
                else
                {
                    int q_pick = quarter_at_plot(picked_plot);
                    msg = "Move ";
                    msg += quarter_names[q_pick];
                    msg += " -> ";
                    msg += plot_names[sel_plot];
                }
                write(-108, menu::help_y, msg, prompt);
                add(bn::sprite_items::card_ui_keys, 74, menu::help_y, menu::key_b, prompt);
                write(86, menu::help_y, "Done", prompt);
            }

            animate_camp(++frame);
            bn::core::update();
            keys.update();

            int col = sel_plot & 1;
            int row = sel_plot >> 1;
            int n_col = keys.left ? 0 : keys.right ? 1 : col;
            int n_row = keys.up ? 0 : keys.down ? 1 : row;
            int next_plot = (n_row << 1) | n_col;
            if(next_plot != sel_plot)
            {
                sel_plot = next_plot;
                dirty = true;
                bn::sound_items::sfx_select.play(0.35);
            }
            else if(bn::keypad::a_pressed())
            {
                if(picked_plot < 0)
                {
                    picked_plot = sel_plot;
                    bn::sound_items::sfx_select.play(0.6);
                    dirty = true;
                }
                else
                {
                    if(picked_plot != sel_plot)
                    {
                        swap_camp_plots(save, picked_plot, sel_plot);
                        store_save(save);
                        rebuild_camp_tier(tier);
                        bn::sound_items::sfx_ember.play(0.75);
                    }
                    else
                    {
                        bn::sound_items::sfx_select.play(0.4);
                    }
                    picked_plot = -1;
                    dirty = true;
                }
            }
            else if(bn::keypad::b_pressed() || bn::keypad::select_pressed())
            {
                if(picked_plot >= 0)
                {
                    picked_plot = -1;
                    bn::sound_items::sfx_select.play(0.4);
                    dirty = true;
                }
                else
                {
                    break;
                }
            }
        }
        bn::sound_items::sfx_select.play(0.5);
        prompt.clear();
    };

    // Central Campfire: Stoke the Fire with Embers to level up the Camp (Lv 1 -> 4),
    // or enter Move Buildings mode to rearrange your Camp quarters!
    auto open_stoke_fire = [&](int frame) -> bool
    {
        menu::direction_keys keys;
        prompt.clear();
        station_props.clear();
        bn::sound_items::sfx_select.play(0.5);
        bn::core::update();
        hud.set_item(bn::regular_bg_items::menu_camp_open_bg);

        bn::optional<menu::hand_cursor> cursor_opt;
        cursor_opt.emplace(-108, -21, 0);
        menu::hand_cursor& cursor = *cursor_opt;
        auto open_hero_stats = [&]()
        {
            lines.clear();
            help.clear();
            bn::core::update();
            hud.set_item(bn::regular_bg_items::menu_hero_stats_bg);

            auto hero_name_for = [](int h) -> const char*
            {
                if(h == 2) return "Sai";
                if(h == 3) return "Rose";
                if(h == 4) return "Wren";
                if(h == 5) return "Tor";
                return "Sky";
            };
            auto make_hero_avatar = [](int h) -> bn::optional<bn::sprite_ptr>
            {
                const bn::sprite_item& item =
                    h == 2 ? bn::sprite_items::camp_hero_sai :
                    h == 3 ? bn::sprite_items::camp_hero_rose :
                    h == 4 ? bn::sprite_items::camp_hero_wren :
                    h == 5 ? bn::sprite_items::camp_hero_tor :
                             bn::sprite_items::camp_hero_sky;
                auto spr = item.create_sprite_optional(-80, -26, 0);
                if(spr)
                {
                    spr->set_bg_priority(0);
                    spr->set_z_order(-10);
                }
                return spr;
            };

            bn::optional<bn::sprite_ptr> hero_portrait = make_hero_avatar(save.active_hero);
            bn::vector<bn::sprite_ptr, 84> stat_lines;

            auto show_stat_popup = [&](const char* title, const char* line1, const char* line2, bool gold_l1)
            {
                // Push Hero Stats UI + sprites to BG priority 1 so the BG priority 0 pop-up cleanly covers them!
                hud.set_priority(1);
                if(hero_portrait) hero_portrait->set_bg_priority(1);
                for(bn::sprite_ptr& s : stat_lines) s.set_bg_priority(1);
                cursor.point_at(-44, 31);
                cursor.update();

                bn::optional<bn::regular_bg_ptr> pop_bg = bn::regular_bg_items::menu_stat_popup_bg.create_bg_optional(8, 48);
                if(pop_bg)
                {
                    pop_bg->set_priority(0);
                    pop_bg->set_z_order(-40);
                }
                bn::vector<bn::sprite_ptr, 48> pop_txt;
                text.set_center_alignment();
                text.set_bg_priority(0);
                text.set_z_order(-100);
                menu::color_text(text, fonts.tiers[card_tier_count - 1]);
                (void) text.generate_optional(0, -33, title, pop_txt);

                if(gold_l1) menu::color_text(text, fonts.tiers[card_tier_count - 1]);
                else menu::plain_text(text);
                (void) text.generate_optional(0, -10, line1, pop_txt);

                menu::plain_text(text);
                (void) text.generate_optional(0, 6, line2, pop_txt);

                menu::color_text(text, fonts.dim);
                (void) text.generate_optional(0, 29, "A: Continue", pop_txt);

                text.set_z_order(0);
                for(int wait = 0; wait < 12 || (! bn::keypad::a_pressed() && ! bn::keypad::b_pressed()); ++wait)
                {
                    cursor.update();
                    animate_camp(++frame);
                    bn::core::update();
                }
                bn::sound_items::sfx_select.play(0.35);
                pop_txt.clear();
                pop_bg.reset();
                hud.set_priority(0);
                if(hero_portrait) hero_portrait->set_bg_priority(0);
                for(bn::sprite_ptr& s : stat_lines) s.set_bg_priority(0);
                bn::core::update();
            };
            int row = 0;
            bool sdirty = true;
            while(true)
            {
                int cap = hero_level_cap(save);
                int lv = hero_level_capped(save);
                int sp = unspent_stat_points(save);
                bool asc_open = can_ascend_hero(save);
                int max_row = asc_open ? hero_stat_count : (hero_stat_count - 1);
                if(row > max_row) row = max_row;

                if(sdirty)
                {
                    sdirty = false;
                    stat_lines.clear();

                    // Left Hero Profile Column (centered at x = -80)
                    text.set_center_alignment();
                    menu::plain_text(text);
                    write(-80, 6, hero_name_for(save.active_hero), stat_lines);

                    menu::color_text(text, lv >= cap ? fonts.tiers[card_tier_count - 1] : fonts.dim);
                    bn::string<16> lv_str = "Lv ";
                    lv_str += bn::to_string<4>(lv);
                    lv_str += "/";
                    lv_str += bn::to_string<4>(cap);
                    write(-80, 19, lv_str, stat_lines);

                    menu::color_text(text, save.hero_ascension > 0 ? fonts.tiers[card_tier_count - 1] : fonts.dim);
                    bn::string<16> asc_str = "Asc ";
                    asc_str += bn::to_string<4>(int(save.hero_ascension));
                    asc_str += "/";
                    asc_str += bn::to_string<4>(max_hero_ascension);
                    write(-80, 32, asc_str, stat_lines);

                    menu::color_text(text, sp > 0 ? fonts.tiers[card_tier_count - 1] : fonts.dim);
                    bn::string<16> sp_str = "SP: ";
                    sp_str += bn::to_string<4>(sp);
                    write(-80, 44, sp_str, stat_lines);

                    // Right Panel: 4 core stats capped at current Level Cap
                    constexpr int top_y = -40;
                    constexpr int step_y = 19;
                    for(int r = 0; r < hero_stat_count; ++r)
                    {
                        int rk = hero_stat_rank(save, hero_stat(r));
                        int y = top_y + r * step_y;

                        menu::plain_text(text);
                        text.set_left_alignment();
                        write(-24, y, hero_stat_defs[r].name, stat_lines);

                        int filled = (rk <= 0) ? 0 : bn::clamp((rk * 5 + cap - 1) / cap, 1, 5);
                        for(int p = 0; p < 5; ++p)
                        {
                            if(! stat_lines.full())
                            {
                                if(auto pip = bn::sprite_items::menu_ui_pip.create_sprite_optional(32 + p * 8, y, p < filled ? 1 : 0))
                                {
                                    pip->set_bg_priority(0);
                                    stat_lines.push_back(bn::move(*pip));
                                }
                            }
                        }

                        text.set_right_alignment();
                        if(rk >= cap) menu::color_text(text, fonts.tiers[card_tier_count - 1]);
                        else if(rk > 0) menu::plain_text(text);
                        else menu::color_text(text, fonts.dim);
                        bn::string<12> rstr = bn::to_string<4>(rk);
                        rstr += "/";
                        rstr += bn::to_string<4>(cap);
                        write(109, y, rstr, stat_lines);
                    }

                    // 5th row inside Right Panel: Ascend! when at cap, or Reset / next Ascend milestone
                    if(asc_open)
                    {
                        int ac = ascension_cost(save);
                        bool can_pay = (save.embers >= ac);
                        text.set_left_alignment();
                        menu::color_text(text, can_pay ? fonts.tiers[card_tier_count - 1] : fonts.dim);
                        bn::string<24> arow = "Ascend! (";
                        arow += bn::to_string<6>(ac);
                        arow += " E)";
                        write(-24, 38, arow, stat_lines);

                        text.set_right_alignment();
                        menu::color_text(text, fonts.dim);
                        write(109, 38, "Cap +10", stat_lines);
                    }
                    else
                    {
                        text.set_left_alignment();
                        menu::color_text(text, fonts.dim);
                        write(-24, 38, "SEL: Reset SP", stat_lines);

                        text.set_right_alignment();
                        if(int(save.hero_ascension) < max_hero_ascension)
                        {
                            bn::string<16> nxt = "Asc@Lv";
                            nxt += bn::to_string<4>(cap);
                            write(109, 38, nxt, stat_lines);
                        }
                        else
                        {
                            menu::color_text(text, fonts.tiers[card_tier_count - 1]);
                            write(109, 38, "Max Asc!", stat_lines);
                        }
                    }

                    int cy = (row < hero_stat_count) ? (top_y + row * step_y + 3) : 41;
                    cursor.point_at(-33, cy);

                    if(row == hero_stat_count)
                    {
                        int ac = ascension_cost(save);
                        bool can_pay = (save.embers >= ac);
                        help.draw(text, can_pay ? "A: Ascend! (Cap +10, +2 SP)" : "Need more Embers to Ascend!", can_pay);
                    }
                    else
                    {
                        bool can_buy = (sp > 0 && hero_stat_rank(save, hero_stat(row)) < cap);
                        help.draw(text, hero_stat_defs[row].desc, can_buy);
                    }
                    draw_header();
                }

                cursor.update();
                animate_camp(++frame);
                bn::core::update();
                keys.update();

                if(keys.up && row > 0)
                {
                    --row;
                    sdirty = true;
                    bn::sound_items::sfx_select.play(0.3);
                }
                else if(keys.down && row < max_row)
                {
                    ++row;
                    sdirty = true;
                    bn::sound_items::sfx_select.play(0.3);
                }
                else if(bn::keypad::a_pressed())
                {
                    if(row == hero_stat_count && asc_open)
                    {
                        if(ascend_hero(save))
                        {
                            store_save(save);
                            bn::sound_items::sfx_ember.play(0.95);
                            bn::string<24> t("ASCENSION ");
                            t += bn::to_string<4>(int(save.hero_ascension));
                            t += "!";
                            bn::string<28> l1("Level Cap -> ");
                            l1 += bn::to_string<4>(hero_level_cap(save));
                            l1 += "!";
                            show_stat_popup(t.c_str(), l1.c_str(), "+20 HP  +1 Atk  +2 SP", true);
                            sdirty = true;
                        }
                        else
                        {
                            bn::sound_items::sfx_hurt.play(0.3);
                        }
                    }
                    else
                    {
                        hero_stat cur_stat = hero_stat(row);
                        hero_sub_stat ra = hero_sub_stat::atk_power;
                        hero_sub_stat rb = hero_sub_stat::atk_power;
                        unsigned seed = unsigned(frame * 17 + save.hero_xp + spent_stat_points(save) * 31 + row * 7 + 13);
                        if(invest_stat_point(save, cur_stat, seed, &ra, &rb))
                        {
                            store_save(save);
                            bn::sound_items::sfx_ember.play(0.8);
                            bn::string<28> t(hero_stat_defs[row].name);
                            t += " UP! (";
                            t += bn::to_string<4>(hero_stat_rank(save, cur_stat));
                            t += "/";
                            t += bn::to_string<4>(cap);
                            t += ")";
                            bn::string<32> l1;
                            bn::string<32> l2;
                            bool crit = (ra == rb);
                            if(crit)
                            {
                                l1 = "BONUS BOOST!";
                                l2 = "+2 ";
                                l2 += hero_sub_stat_full[int(ra)];
                                l2 += " (";
                                l2 += bn::to_string<4>(hero_sub_rank(save, ra));
                                l2 += ")";
                            }
                            else
                            {
                                l1 = "+1 ";
                                l1 += hero_sub_stat_full[int(ra)];
                                l1 += " (";
                                l1 += bn::to_string<4>(hero_sub_rank(save, ra));
                                l1 += ")";
                                l2 = "+1 ";
                                l2 += hero_sub_stat_full[int(rb)];
                                l2 += " (";
                                l2 += bn::to_string<4>(hero_sub_rank(save, rb));
                                l2 += ")";
                            }
                            show_stat_popup(t.c_str(), l1.c_str(), l2.c_str(), crit);
                            sdirty = true;
                        }
                        else
                        {
                            bn::sound_items::sfx_hurt.play(0.3);
                        }
                    }
                }
                else if(bn::keypad::select_pressed())
                {
                    if(spent_stat_points(save) > 0)
                    {
                        reset_stat_points(save);
                        store_save(save);
                        bn::sound_items::sfx_select.play(0.6);
                        sdirty = true;
                    }
                }
                else if(bn::keypad::b_pressed())
                {
                    break;
                }
            }

            bn::sound_items::sfx_select.play(0.45);
            hero_portrait.reset();
            stat_lines.clear();
            help.clear();
            bn::core::update();
            hud.set_item(bn::regular_bg_items::menu_camp_open_bg);
        };

        int sel = 0;
        bool enter_edit = false;
        int stoked_rank = 0;
        bool dirty = true;
        while(true)
        {
            int rank = camp_rank(save);
            int cost = camp_stoke_cost(rank);
            bool at_max = (rank >= max_camp_rank);
            bool can_stoke = (! at_max) && (save.embers >= cost);
            int sp = unspent_stat_points(save);
            if(dirty)
            {
                dirty = false;
                lines.clear();
                menu::plain_text(text);
                text.set_left_alignment();
                bn::string<24> hdr = "Camp Lv ";
                hdr += bn::to_string<4>(rank);
                hdr += "/10";
                write(-104, -44, hdr, lines);

                if(at_max)
                {
                    menu::color_text(text, fonts.dim);
                    write(-96, -24, "Max Flame!", lines);
                }
                else
                {
                    if(can_stoke) menu::plain_text(text);
                    else menu::color_text(text, fonts.dim);
                    bn::string<24> row = "Stoke (";
                    row += bn::to_string<8>(cost);
                    row += " E)";
                    write(-96, -24, row, lines);
                }

                if(sp > 0) menu::color_text(text, fonts.tiers[card_tier_count - 1]);
                else menu::plain_text(text);
                bn::string<24> stat_row = "Hero Stats";
                if(sp > 0)
                {
                    stat_row = "Stats (+";
                    stat_row += bn::to_string<4>(sp);
                    stat_row += ")";
                }
                write(-96, -10, stat_row, lines);

                menu::plain_text(text);
                write(-96, 4, "Move Camp", lines);

                int cur_skin = bn::clamp(save.camp_skin, 0, 3);
                bn::string<24> skin_row = "Skin:";
                skin_row += camp_skin_names[cur_skin];
                write(-96, 18, skin_row, lines);

                // Right panel: Hero Level + Camp passive buffs / unlocks
                int hero_lv = hero_level_from_xp(save.hero_xp);
                menu::plain_text(text);
                bn::string<24> hlv = "Hero Lv ";
                hlv += bn::to_string<4>(hero_lv);
                write(32, -44, hlv, lines);

                menu::color_text(text, fonts.dim);
                if(sel == 1)
                {
                    bn::string<24> spl = "SP Free: ";
                    spl += bn::to_string<4>(sp);
                    write(32, -20, spl, lines);
                    write(32, -5,  "Train Atk,", lines);
                    write(32, 10,  "Def & Spd!", lines);
                }
                else if(sel == 2)
                {
                    write(32, -20, "Swap any of", lines);
                    write(32, -5,  "the 4 Camp", lines);
                    write(32, 10,  "buildings!", lines);
                }
                else if(sel == 3)
                {
                    bn::string<24> unl = "Skins ";
                    unl += bn::to_string<4>(tier + 1);
                    unl += "/4";
                    write(32, -20, unl, lines);
                    write(32, -5,  "Stoke Fire", lines);
                    write(32, 10,  "for more!", lines);
                }
                else
                {
                    bn::string<24> b1 = "+";
                    b1 += bn::to_string<4>(camp_hp_bonus(save));
                    b1 += " Max HP";
                    write(32, -20, b1, lines);

                    bn::string<24> b2 = "+";
                    b2 += bn::to_string<4>(camp_xp_pct(save));
                    b2 += "%XP +";
                    b2 += bn::to_string<4>(camp_ember_pct(save));
                    b2 += "%E";
                    write(32, -5, b2, lines);

                    if(! at_max)
                    {
                        int cur_xp = bn::max(0, save.camp_xp);
                        int nxt_xp = camp_xp_for_rank(rank + 1);
                        bn::string<24> xp_row = "XP ";
                        xp_row += bn::to_string<6>(bn::min(cur_xp, nxt_xp));
                        xp_row += "/";
                        xp_row += bn::to_string<6>(nxt_xp);
                        write(32, 10, xp_row, lines);
                    }
                    else
                    {
                        write(32, 10, "Grand Camp!", lines);
                    }
                }

                cursor.point_at(-107, -21 + sel * 14);
                if(sel == 1)
                {
                    help.draw(text, sp > 0 ? "A: Spend Level-Up Stat Points!" : "A: View & train Hero Stats", true);
                }
                else if(sel == 2)
                {
                    help.draw(text, "A: Rearrange Camp buildings", true);
                }
                else if(sel == 3)
                {
                    help.draw(text, tier > 0 ? "A: Cycle unlocked Camp skins" : "Stoke Fire for more skins!", tier > 0);
                }
                else
                {
                    help.draw(text, at_max ? "Camp burns at max Lv 10!" :
                                    can_stoke ? "A: Stoke Fire to level Camp!" : "Earn Embers or Camp XP!",
                              can_stoke);
                }
                draw_header();
            }
            cursor.update();
            animate_camp(++frame);
            bn::core::update();
            keys.update();

            int next = keys.up ? bn::max(sel - 1, 0) :
                       keys.down ? bn::min(sel + 1, 3) : sel;
            if(next != sel)
            {
                sel = next;
                dirty = true;
                bn::sound_items::sfx_select.play(0.3);
            }
            else if(bn::keypad::a_pressed() || (sel == 3 && (keys.left || keys.right)))
            {
                if(sel == 1)
                {
                    bn::sound_items::sfx_select.play(0.5);
                    open_hero_stats();
                    dirty = true;
                    continue;
                }
                if(sel == 2)
                {
                    enter_edit = true;
                    break;
                }
                if(sel == 3)
                {
                    int max_skins = tier + 1;
                    if(max_skins > 1)
                    {
                        int delta = keys.left ? (max_skins - 1) : 1;
                        save.camp_skin = (bn::clamp(save.camp_skin, 0, max_skins - 1) + delta) % max_skins;
                        store_save(save);
                        apply_camp_skin(save.camp_skin);
                        bn::sound_items::sfx_ember.play(0.6);
                        dirty = true;
                    }
                    else
                    {
                        bn::sound_items::sfx_hurt.play(0.3);
                    }
                    continue;
                }
                if(can_stoke)
                {
                    save.embers -= cost;
                    save.camp_level = bn::min(max_camp_rank - 1, rank);
                    save.camp_xp = bn::max(save.camp_xp, camp_xp_for_rank(rank + 1));
                    store_save(save);
                    tier = camp_tier(save);
                    stoked_rank = camp_rank(save);
                    break;
                }
                else
                {
                    bn::sound_items::sfx_hurt.play(0.3);
                }
            }
            else if(bn::keypad::b_pressed() || bn::keypad::select_pressed())
            {
                break;
            }
        }
        if(stoked_rank == 0)
        {
            bn::sound_items::sfx_select.play(0.5);
        }
        lines.clear();
        help.clear();
        bn::core::update();
        hud.set_item(bn::regular_bg_items::menu_camp_bg);

        if(stoked_rank > 0)
        {
            // Destroy menu cursor cleanly before the cinematic Stoke celebration
            cursor_opt.reset();
            draw_header();

            bn::fixed_point src = project(motor.pos(), 14);
            bn::fixed_point dst = project(fire_w, 12);

            // Act 1: 7 glowing embers arc gracefully from the hero into the campfire!
            struct toss_ember
            {
                bn::sprite_ptr spr;
                int start_t;
                int dur;
                bn::fixed peak_h;
                bn::fixed drift_x;
                bool landed;
            };
            bn::vector<toss_ember, 7> orbs;
            for(int k = 0; k < 7; ++k)
            {
                if(auto s = bn::sprite_items::ember.create_sprite_optional(src))
                {
                    s->set_camera(camera);
                    s->set_z_order(-500);
                    s->set_visible(false);
                    orbs.push_back(toss_ember{
                        bn::move(*s),
                        k * 3,
                        18 + (k % 2) * 3,
                        bn::fixed(24 + (k % 3) * 7),
                        bn::fixed((k - 3) * 3),
                        false
                    });
                }
            }

            bn::fixed cam_x = camera.x();
            bn::fixed cam_y = camera.y();
            for(int t = 0; t < 40; ++t)
            {
                cam_x += (bn::fixed(0) - cam_x) / 8;
                cam_y += (bn::fixed(8) - cam_y) / 8;
                camera.set_position(cam_x.round_integer(), cam_y.round_integer());

                for(int k = 0; k < orbs.size(); ++k)
                {
                    toss_ember& o = orbs[k];
                    int age = t - o.start_t;
                    if(age == 0)
                    {
                        o.spr.set_visible(true);
                        bn::sound_items::sfx_ember.play_optional(0.45, bn::fixed(0.85) + bn::fixed(k) * bn::fixed(0.08), 0);
                    }
                    if(age >= 0 && age <= o.dur)
                    {
                        bn::fixed u = bn::fixed(age) / o.dur;
                        bn::fixed arc = bn::fixed(4) * u * (bn::fixed(1) - u) * o.peak_h;
                        bn::fixed ox = src.x() + (dst.x() - src.x()) * u + o.drift_x * (bn::fixed(1) - u);
                        bn::fixed oy = src.y() + (dst.y() - src.y()) * u - arc;
                        o.spr.set_position(ox, oy);
                    }
                    else if(age > o.dur && ! o.landed)
                    {
                        o.landed = true;
                        o.spr.set_visible(false);
                    }
                }
                animate_camp(++frame);
                bn::core::update();
            }
            orbs.clear();

            // Act 2: Campfire blaze surge + radial 8-spark ring + golden flash as new structures materialize!
            bn::sound_items::sfx_boom.play_optional(0.55);
            bn::sound_items::sfx_ember.play_optional(0.95, 1.25, 0);
            struct burst_spark
            {
                bn::sprite_ptr spr;
                bn::fixed vx, vy;
                bn::fixed x, y;
            };
            static constexpr int bvx[8] = {  14,  10,   0, -10, -14, -10,   0,  10 };
            static constexpr int bvy[8] = {   0,  -9, -13,  -9,   0,   7,  10,   7 };
            bn::vector<burst_spark, 8> burst;
            for(int k = 0; k < 8; ++k)
            {
                if(auto s = bn::sprite_items::ember.create_sprite_optional(dst))
                {
                    s->set_camera(camera);
                    s->set_z_order(-600);
                    burst.push_back(burst_spark{
                        bn::move(*s),
                        bn::fixed(bvx[k]) / 8,
                        bn::fixed(bvy[k]) / 8 - bn::fixed(0.35),
                        dst.x(),
                        dst.y()
                    });
                }
            }

            bool rebuilt = false;
            for(int t = 0; t < 32; ++t)
            {
                // Subtle rumble + double-speed fire animation
                int shk = (t < 18) ? ((t % 2 == 0) ? 2 : -2) : 0;
                camera.set_position(cam_x.round_integer() + shk, cam_y.round_integer() + (shk / 2));

                bn::fixed flash = (t <= 12) ? (bn::fixed(t) / 14) : (bn::fixed(32 - t) / 24);
                flash = bn::clamp(flash, bn::fixed(0), bn::fixed(0.85));
                bn::bg_palettes::set_fade(bn::colors::yellow, flash * bn::fixed(0.7));
                bn::sprite_palettes::set_fade(bn::colors::white, flash * bn::fixed(0.65));

                if(t == 12 && ! rebuilt)
                {
                    rebuilt = true;
                    rebuild_camp_tier(tier);
                }

                for(burst_spark& b : burst)
                {
                    b.x += b.vx;
                    b.y += b.vy;
                    b.vy -= bn::fixed(0.03);
                    b.spr.set_position(b.x, b.y);
                }

                animate_camp(frame += 3);
                bn::core::update();
            }
            bn::bg_palettes::set_fade(bn::colors::yellow, 0);
            bn::sprite_palettes::set_fade(bn::colors::white, 0);
            camera.set_position(cam_x.round_integer(), cam_y.round_integer());
            burst.clear();

            // Act 3: Golden celebration banner announcing the new Camp Level & unlocks!
            static constexpr const char* lv_unlock_msg[max_camp_rank] = {
                "Campfire Kindled!",
                "Vesper & Runestone Join!",
                "Bram & Forge Anvil Join!",
                "Forge Hall & Furnace Built!",
                "Pip & Gem Bazaar Arrive!",
                "Arcane Sanctum Built!",
                "Warrior Lodge Built!",
                "Hearth Bench & Full Ring!",
                "Quarter Braziers Lit!",
                "Grand Hearth Blazes!",
            };
            bn::vector<bn::sprite_ptr, 44> banner;
            text.set_center_alignment();
            text.set_bg_priority(0);
            menu::color_text(text, fonts.tiers[card_tier_count - 1]);
            bn::string<24> hdr_lv("CAMP LEVEL ");
            hdr_lv += bn::to_string<4>(stoked_rank);
            hdr_lv += "!";
            (void) text.generate_optional(0, -34, hdr_lv, banner);
            menu::plain_text(text);
            (void) text.generate_optional(0, -20, lv_unlock_msg[bn::clamp(stoked_rank - 1, 0, max_camp_rank - 1)], banner);

            bn::string<32> perks("+");
            perks += bn::to_string<4>(camp_hp_bonus(save));
            perks += " HP  +";
            perks += bn::to_string<4>(camp_xp_pct(save));
            perks += "% XP & Embers";
            menu::color_text(text, fonts.tiers[card_tier_count - 1]);
            (void) text.generate_optional(0, -7, perks, banner);

            for(int t = 0; t < 85; ++t)
            {
                animate_camp(++frame);
                bn::core::update();
                if(t > 24 && (bn::keypad::a_pressed() || bn::keypad::b_pressed()))
                {
                    break;
                }
            }
            banner.clear();
            menu::plain_text(text);
            draw_header();
        }
        else
        {
            rebuild_camp_tier(tier);
            draw_header();
        }
        return enter_edit;
    };

    // Pip, the Gem Peddler: expanding Bazaar whose wares unlock as you Stoke the Fire!
    auto open_gem_shop = [&](int frame)
    {
        constexpr int offer_count = 4;
        constexpr int offer_cost[offer_count] = { 12, 30, 20, 18 };
        constexpr int offer_req[offer_count]  = {  0,  1,  1,  2 };  // required Camp tier (0=Lv1, 1=Lv2, 2=Lv3)
        const char* offer_names[offer_count] = {
            "1 Gem 12E",
            "3 Gem 30E",
            "Card  20E",
            "Heart 18E",
        };
        bn::random shop_rng;
        for(int s = 0; s < (frame & 63) + 1; ++s) shop_rng.update();

        menu::direction_keys keys;
        prompt.clear();
        station_props.clear();
        bn::sound_items::sfx_select.play(0.5);
        bn::core::update();
        hud.set_item(bn::regular_bg_items::menu_camp_open_bg);

        int sel = 0;
        bool dirty = true;
        bn::string<24> last_note;
        menu::hand_cursor cursor(26, -39, 0);
        while(true)
        {
            bool unlocked = (tier >= offer_req[sel]);
            bool already_blessed = (sel == 3 && save.run_blessing > 0);
            bool can_buy = unlocked && ! already_blessed && (save.embers >= offer_cost[sel]);
            if(dirty)
            {
                dirty = false;
                lines.clear();
                menu::plain_text(text);
                text.set_left_alignment();
                // Left panel: Shop title, Gem count, and item note
                write(-104, -44, "Pip's Bazaar", lines);
                bn::string<24> owned = "Gems: ";
                owned += bn::to_string<8>(card_gems());
                write(-104, -24, owned, lines);

                menu::color_text(text, fonts.dim);
                if(! last_note.empty())
                {
                    menu::plain_text(text);
                    write(-104, -4, last_note, lines);
                }
                else if(sel == 0 || sel == 1)
                {
                    write(-104, -4, "For Card Forge", lines);
                }
                else if(sel == 2)
                {
                    write(-104, -4, "Mystery Card", lines);
                }
                else
                {
                    write(-104, -4, save.run_blessing > 0 ? "Blessing On!" : "+1 Heart Run", lines);
                }

                // Taller right panel: all 4 Bazaar wares fit comfortably!
                for(int i = 0; i < offer_count; ++i)
                {
                    bool row_ok = (tier >= offer_req[i]) && !(i == 3 && save.run_blessing > 0) && (save.embers >= offer_cost[i]);
                    if(row_ok) menu::plain_text(text);
                    else menu::color_text(text, fonts.dim);
                    write(38, -42 + i * 21, offer_names[i], lines);
                }
                cursor.point_at(27, -39 + sel * 21);

                if(! unlocked)
                {
                    bn::string<32> req = "Stoke Fire to Camp Lv ";
                    req += bn::to_string<4>(offer_req[sel] + 1);
                    req += "!";
                    help.draw(text, req, false);
                }
                else if(already_blessed)
                {
                    help.draw(text, "Blessing ready for next run!", false);
                }
                else
                {
                    help.draw(text, can_buy ? "A: Buy with Embers" : "Need more Embers!", can_buy);
                }
                draw_header();
            }
            cursor.update();
            animate_camp(++frame);
            bn::core::update();
            keys.update();

            int next = keys.up ? bn::max(sel - 1, 0) :
                       keys.down ? bn::min(sel + 1, offer_count - 1) : sel;
            if(next != sel)
            {
                sel = next;
                last_note.clear();
                dirty = true;
                bn::sound_items::sfx_select.play(0.3);
            }
            else if(bn::keypad::a_pressed())
            {
                if(can_buy)
                {
                    save.embers -= offer_cost[sel];
                    if(sel == 0)
                    {
                        add_gems(1);
                        last_note = "+1 Gem!";
                    }
                    else if(sel == 1)
                    {
                        add_gems(3);
                        last_note = "+3 Gems!";
                    }
                    else if(sel == 2)
                    {
                        card_id rolled = roll_card(shop_rng, 2 + tier * 2, best_hand(), tier >= 2 ? 1 : 0);
                        add_card(rolled);
                        last_note = "New Card!";
                    }
                    else if(sel == 3)
                    {
                        save.run_blessing = 1;
                        last_note = "Blessed!";
                    }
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
                break;
            }
        }
        bn::sound_items::sfx_select.play(0.5);
        lines.clear();
        help.clear();
        bn::core::update();
        hud.set_item(bn::regular_bg_items::menu_camp_bg);
        rebuild_camp_tier(tier);
    };

    int menu_item = 0;      // remembered while you stay in camp

    // SELECT: the camp's record on the left, where to go on the right.
    // Returns where to go, or scene::title to stay.
    auto open_menu = [&](int frame) -> scene
    {
        constexpr int list_y = -42;
        constexpr int gap = 19;
        menu::direction_keys keys;
        bn::vector<bn::sprite_ptr, 16> hero_lines;
        menu_probe.screen = 1;
        prompt.clear();
        station_props.clear();
        bn::sound_items::sfx_select.play(0.5);
        bn::core::update();     // hand back what was just freed
        hud.set_item(bn::regular_bg_items::menu_camp_open_bg);

        text.set_left_alignment();
        for(int i = 0; i < camp_items_count; ++i)
        {
            bool open = camp_items[i].to != scene::workshop || cards().found_total > 0;
            if(open) menu::plain_text(text);
            else menu::color_text(text, fonts.dim);
            write(46, list_y + i * gap, camp_items[i].name, lines);
        }
        menu::plain_text(text);
        const char* labels[] = { "Camp level", "Runs", "Wins", "Best room" };
        const int values[] = { tier + 1, save.runs, save.wins, save.best_room };
        for(int i = 0; i < 4; ++i)
        {
            text.set_left_alignment();
            write(-108, -43 + i * 11, labels[i], lines);
            text.set_right_alignment();
            write(-7, -43 + i * 11, bn::to_string<8>(values[i]), lines);
        }

        menu::hand_cursor cursor(34, list_y + menu_item * gap + 3, 0);
        scene to = scene::title;
        bool dirty = true;
        while(true)
        {
            bool open = camp_items[menu_item].to != scene::workshop || cards().found_total > 0;
            if(dirty)
            {
                dirty = false;
                help.draw(text, open ? camp_items[menu_item].help : "No cards yet: find them!", open);
                cursor.point_at(34, list_y + menu_item * gap + 3);
                hero_lines.clear();
                text.set_left_alignment();
                bn::string<24> hero_line = "Hero: ";
                hero_line += save.active_hero == 5 ? "Tor" : save.active_hero == 4 ? "Wren" : save.active_hero == 3 ? "Rose" : save.active_hero == 2 ? "Sai" : save.active_hero == 1 ? "Kael" : "Sky";
                write(-108, 1, hero_line, hero_lines);
                write(-108, 13, "At fire: A to play", hero_lines);
            }
            cursor.update();
            animate_camp(++frame);
            menu_probe.item = menu_item;
            menu_probe.index = save.active_hero;
            menu_probe.works = open;
            menu_probe.help_width = help.widest;
            menu_probe.free_tiles = bn::sprite_tiles::available_tiles_count();
            menu_probe.free_sprites = bn::sprites::available_items_count();
            bn::core::update();
            keys.update();

            int next = keys.up ? bn::max(menu_item - 1, 0) :
                       keys.down ? bn::min(menu_item + 1, camp_items_count - 1) : menu_item;
            if(next != menu_item)
            {
                menu_item = next;
                dirty = true;
                bn::sound_items::sfx_select.play(0.3);
            }
            else if(bn::keypad::a_pressed())
            {
                if(open)
                {
                    to = camp_items[menu_item].to;
                    break;
                }
                bn::sound_items::sfx_hurt.play(0.3);    // the help bar says why
            }
            else if(bn::keypad::start_pressed())
            {
                to = scene::hand;
                break;
            }
            else if(bn::keypad::b_pressed() || bn::keypad::select_pressed())
            {
                break;
            }
        }

        bn::sound_items::sfx_select.play(0.6);
        menu_probe.screen = 0;
        if(to != scene::title)
        {
            workshop_back = scene::title;
            fade_to_black();
            return to;
        }
        lines.clear();
        help.clear();
        bn::core::update();     // also uses up the B, so it isn't a dash
        hud.set_item(bn::regular_bg_items::menu_camp_bg);
        rebuild_camp_tier(tier);
        return to;
    };

    bn::fixed_point cam_pos = project(start_world, 12);
    cam_pos.set_x(bn::clamp(cam_pos.x(), bn::fixed(-136), bn::fixed(136)));
    cam_pos.set_y(bn::clamp(cam_pos.y(), bn::fixed(-48), bn::fixed(48)));
    camera.set_position(cam_pos);
    avatar.update(motor, 2);

    if(camp_wake_up)
    {
        camp_wake_up = false;
        // Mirror of the dungeon fade-out: hero lies fallen beside the campfire while the
        // entire Camp world fades back in from darkness, then stirs and rises to their feet!
        int fallen_frame = combat_art::death_start + combat_art::pose_at(89, combat_art::death_ticks);
        avatar.set_forced_frame(fallen_frame);
        avatar.update(motor, 2);

        for(int f = 0; f < 46; ++f)
        {
            animate_camp(f);
            if(f < 12)
            {
                bn::sprite_palettes::set_fade(bn::colors::black, bn::fixed(12 - f) / 12);
                bn::bg_palettes::set_fade(bn::colors::black, 1);
            }
            else
            {
                bn::sprite_palettes::set_fade(bn::colors::black, 0);
                bn::bg_palettes::set_fade(bn::colors::black, bn::fixed(45 - f) / 34);
            }
            bn::core::update();
        }
        bn::bg_palettes::set_fade(bn::colors::black, 0);
        bn::sprite_palettes::set_fade(bn::colors::black, 0);

        bn::sound_items::sfx_ember.play(0.55);
        for(int r = 0; r < 34; ++r)
        {
            animate_camp(46 + r);
            int rev = bn::max(0, 80 - r * 3);
            int fr = (r < 26) ? (combat_art::death_start + combat_art::pose_at(rev, combat_art::death_ticks)) : 0;
            avatar.set_forced_frame(fr);
            avatar.update(motor, 2);
            bn::core::update();
        }
        avatar.set_forced_frame(-1);
        avatar.update(motor, 2);
    }
    else
    {
        fade_from_black();
    }

    int hovered_station = -2;

    for(int frame = 0;; ++frame)
    {
        animate_camp(frame);

        // Press R in camp to preview camp growth tiers (Lv1 -> Lv4)
        if(bn::keypad::r_pressed())
        {
            tier = (tier + 1) % 4;
            rebuild_camp_tier(tier);
            bn::sound_items::sfx_ember.play(0.45);
        }

        if(bn::keypad::select_pressed())
        {
            scene to = open_menu(frame);
            if(to != scene::title)
            {
                return to;
            }
            hovered_station = -2;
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
        for(const seated_hero& hero : seated_heroes)
        {
            if(near(hero_places[hero.hero],18)) { station = 8 + hero.hero; break; }
        }
        camp_roster_probe.hovered = station >= 8 ? station-8 : -1;
        if(station >= 8)
        {
            // The warrior takes priority over the nearby fire's stoke prompt.
        }
        else if(near(gate_w, 42))
        {
            station = 0;  // North Expedition Gateway
        }
        else if(has_bram && (near(bram_w, 34) || near(anvil_w, 28) || (tier >= 2 && near(furnace_w, 28))))
        {
            station = 4;  // NW Quarter: Bram's Card Forge -> Card Workshop
        }
        else if(has_pip && (near(pip_w, 34) || near(stall_w, 28)))
        {
            station = 5;  // NE Quarter: Pip's Gem Bazaar -> Gem Shop
        }
        else if(has_kael && (near(rack_w, 28) || (tier >= 2 && near(dummy_w, 28))))
        {
            station = 2;  // Warrior Lodge Weapon Rack / Training Dummy -> Movement Lab
        }
        else if(has_vesper && (near(vesper_w, 34) || near(rune_w, 28)))
        {
            station = 1;  // SW Quarter: Vesper's Ember Sanctum -> Skill Tree
        }
        else if(near(fire_w, 34))
        {
            station = 7;  // Central Campfire -> Stoke the Fire (Level Up Camp!)
        }
        else if(tier >= 2 && near(tent_w, 44))
        {
            station = 3;  // Forge Tent -> Camp Ledger
        }

        if(station != hovered_station)
        {
            hovered_station = station;
            draw_prompt(station);
        }

        if(bn::keypad::a_pressed() && station >= 0)
        {
            if(station >= 8)
            {
                int chosen = station - 8;
                save.active_hero = chosen;
                store_save(save);
                motor.reset(hero_places[chosen], chosen == 2 || chosen == 3 || chosen == 5 ? -1 : 1,
                            chosen == 1 || chosen == 3 || chosen == 5 ? 1 : -1);
                avatar.set_hero_variant(chosen);
                avatar.update(motor,2);
                rebuild_heroes();
                ++camp_roster_probe.switches;
                bn::sound_items::sfx_select.play(0.6);
                talk_page page = { hero_portraits[chosen], hero_names[chosen],
                                   hero_swap_lines[chosen][camp_roster_probe.switches % 2] };
                talk(&page, 1, frame);
                hovered_station = -2;
            }
            if(station == 0)
            {
                bn::sound_items::sfx_select.play(0.6);
                fade_to_black();
                return scene::hand;
            }
            if(station == 1)
            {
                talk_npc(2, frame);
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
                scene to = open_menu(frame);
                if(to != scene::title)
                {
                    return to;
                }
                hovered_station = -2;
            }
            if(station == 4)
            {
                if(cards().found_total > 0)
                {
                    talk_npc(0, frame);
                    bn::sound_items::sfx_select.play(0.6);
                    fade_to_black();
                    workshop_back = scene::title;
                    return scene::workshop;
                }
                if((save.rescued_mask & met_bram) == 0) talk_npc(0, frame);
                else talk_no_cards(frame);
                hovered_station = -2;
            }
            if(station == 5)
            {
                talk_npc(1, frame);
                open_gem_shop(frame);
                hovered_station = -2;
            }
            if(station == 7)
            {
                if(open_stoke_fire(frame))
                {
                    open_layout_editor(frame);
                }
                hovered_station = -2;
            }
        }

        bn::core::update();
    }
}

// The Hearth: Embers buy permanent upgrades. A row's price is dimmed when
// you can't pay it, and the help bar says so.
scene hearth_scene(save_data& save)
{
    menu_probe = menu_probe_t();
    menu_probe.screen = 3;

    bn::regular_bg_ptr bg = bn::regular_bg_items::menu_hearth_bg.create_bg(8, 48);
    menu::fonts fonts;
    bn::sprite_text_generator text(dof::sprite_font);
    bn::vector<bn::sprite_ptr, 16> header;
    bn::vector<bn::sprite_ptr, 64> rows;
    menu::help_bar help;
    menu::direction_keys keys;
    constexpr int top = -38;
    constexpr int gap = 26;
    constexpr card_stat icons[hearth_upgrades_count] = {
        card_stat::max_hp, card_stat::damage, card_stat::dash_recharge };
    menu::hand_cursor cursor(-104, top + 3);
    int selected = 0;

    int tier = camp_tier(save);

    auto draw = [&]()
    {
        header.clear();
        rows.clear();
        menu::plain_text(text);
        text.set_left_alignment();
        text.generate(-108, menu::header_y, "The Hearth", header);
        header.push_back(bn::sprite_items::ember.create_sprite(62, menu::header_y));
        text.generate(71, menu::header_y, bn::to_string<8>(save.embers), header);

        for(int i = 0; i < hearth_upgrades_count; ++i)
        {
            const hearth_upgrade& up = hearth_upgrades[i];
            int level = upgrade_level(save, i);
            int cap = hearth_cap_for_tier(tier, i);
            int cost = upgrade_cost(save, i);
            int y = top + i * gap;
            rows.push_back(bn::sprite_items::card_ui_stats.create_sprite(-84, y, int(icons[i])));
            menu::plain_text(text);
            text.set_left_alignment();
            text.generate(-71, y, up.name, rows);
            for(int n = 0; n < up.max_level; ++n)
            {
                rows.push_back(bn::sprite_items::menu_ui_pip.create_sprite(30 + n * 9, y, n < level ? 1 : 0));
            }
            text.set_right_alignment();
            if(level >= up.max_level)
            {
                menu::color_text(text, fonts.tiers[card_tier_count - 1]);
                text.generate(108, y, "Full", rows);
            }
            else if(level >= cap)
            {
                menu::color_text(text, fonts.dim);
                bn::string<12> req = "Camp ";
                req += bn::to_string<4>(tier + 2);
                text.generate(108, y, req, rows);
            }
            else
            {
                if(cost <= save.embers) menu::plain_text(text);
                else menu::color_text(text, fonts.dim);
                bn::string<8> price = bn::to_string<8>(cost);
                text.generate(108, y, price, rows);
                rows.push_back(bn::sprite_items::ember.create_sprite(100 - text.width(price), y));
            }
        }

        const hearth_upgrade& sel = hearth_upgrades[selected];
        menu::plain_text(text);
        text.set_left_alignment();
        text.generate(-104, 42, sel.description, rows);
        int level = upgrade_level(save, selected);
        int cap = hearth_cap_for_tier(tier, selected);
        int cost = upgrade_cost(save, selected);
        bool full = level >= sel.max_level;
        bool capped = ! full && level >= cap;
        bool works = ! full && ! capped && save.embers >= cost;
        bn::string<32> line = "Fully kindled";
        if(capped)
        {
            line = "Stoke Fire to Camp Lv ";
            line += bn::to_string<4>(tier + 2);
            line += "!";
        }
        else if(! full)
        {
            line = works ? "Buy for " : "Needs ";
            line += bn::to_string<8>(cost);
            line += " Embers";
        }
        help.draw(text, line, works);
        cursor.point_at(-104, top + selected * gap + 3);
        menu_probe.item = selected;
        menu_probe.works = works;
        menu_probe.help_width = help.widest;
    };

    draw();
    fade_from_black(8);

    while(true)
    {
        keys.update();
        int to = keys.up ? bn::max(selected - 1, 0) :
                 keys.down ? bn::min(selected + 1, hearth_upgrades_count - 1) : selected;
        if(to != selected)
        {
            selected = to;
            bn::sound_items::sfx_select.play(0.3);
            draw();
        }
        else if(bn::keypad::a_pressed())
        {
            int& level = upgrade_level(save, selected);
            int cap = hearth_cap_for_tier(tier, selected);
            int cost = upgrade_cost(save, selected);

            if(level < cap && level < hearth_upgrades[selected].max_level && save.embers >= cost)
            {
                save.embers -= cost;
                ++level;
                store_save(save);
                bn::sound_items::sfx_ember.play(0.7);
                draw();
            }
            else
            {
                bn::sound_items::sfx_hurt.play(0.3);    // the help bar says why
            }
        }
        else if(bn::keypad::b_pressed() || bn::keypad::select_pressed())
        {
            bn::sound_items::sfx_select.play(0.5);
            fade_to_black(8);
            menu_probe.screen = 0;
            return scene::title;
        }

        cursor.update();
        menu_probe.free_tiles = bn::sprite_tiles::available_tiles_count();
        menu_probe.free_sprites = bn::sprites::available_items_count();
        bn::core::update();
    }
}

void result_scene(save_data& save, const run_result& result)
{
    ++save.runs;
    save.embers += result.embers;
    int hero_up = add_hero_xp(save, result.xp_gained);
    int camp_xp_gain = bn::max(5, result.camp_xp_gained);
    int camp_up = add_camp_xp(save, camp_xp_gain);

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
        text.generate(0, -52, "THE WARDEN FALLS", lines);
        text.generate(0, -34, number_line("Heat rises to ", save.heat), lines);
    }
    else
    {
        text.generate(0, -52, "YOU BURNED OUT", lines);
        bn::string<32> room = number_line("Room ", result.room);
        room += " of ";
        room += bn::to_string<4>(rooms_per_run);
        text.generate(0, -34, room, lines);
    }

    bn::string<40> xp_line("Hero Lv ");
    xp_line += bn::to_string<4>(save.hero_level);
    xp_line += "  +";
    xp_line += bn::to_string<6>(result.xp_gained);
    xp_line += " XP";
    if(hero_up > 0) xp_line += "  UP!";
    text.generate(0, -14, xp_line, lines);

    bn::string<40> camp_line("Camp Lv ");
    camp_line += bn::to_string<4>(camp_rank(save));
    camp_line += "  +";
    camp_line += bn::to_string<6>(camp_xp_gain);
    camp_line += " XP";
    if(camp_up > 0) camp_line += "  UP!";
    text.generate(0, -1, camp_line, lines);

    text.generate(0, 14, number_line("Embers carried home  ", result.embers), lines);
    bn::string<40> found = number_line("Cards found  ", result.cards_found);
    if(result.gems > 0)
    {
        found += "   Gems  ";
        found += bn::to_string<4>(result.gems);
    }
    text.generate(0, 27, found, lines);
    for(int i = 0; i < result.best_count && i < 2; ++i)
    {
        text.generate(0, 40 + i * 11, card_title(card_id{ result.best_kind[i], result.best_tier[i] }), lines);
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
