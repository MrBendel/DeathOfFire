// One descent: a string of isometric arena rooms, a boon after each, and the Warden at the end.
//
// Everything lives in "world" floor coordinates: a square of side 2 * arena_r,
// drawn as a 2:1 isometric diamond. Positions are ground points (feet); sprites
// are drawn above them with project().

#include "dof_scenes.h"
#include "dof_pace.h"
#include "dof_sai_art.h"
#include "dof_rose_art.h"
#include "dof_wren_art.h"
#include "dof_tor_art.h"
#include "bn_sprite_items_tor_axe.h"
#include "bn_sprite_items_tor_trail_0.h"
#include "bn_sprite_items_tor_trail_1.h"
#include "bn_sprite_items_tor_trail_2.h"
#include "bn_sprite_items_tor_swipe_0.h"
#include "bn_sprite_items_tor_swipe_1.h"
#include "bn_sprite_items_wren_arrow.h"
#include "bn_sprite_items_wren_snap_0.h"
#include "bn_sprite_items_wren_snap_1.h"
#include "bn_sprite_items_sai_weapon.h"
#include "bn_sprite_items_rose_weapon.h"

#include "bn_core.h"
#include "bn_math.h"
#include "bn_keypad.h"
#include "bn_colors.h"
#include "bn_random.h"
#include "bn_string.h"
#include "bn_vector.h"
#include "bn_optional.h"
#include "bn_camera_ptr.h"
#include "bn_sprite_ptr.h"
#include "bn_sprite_palette_item.h"
#include "bn_sprite_tiles.h"
#include "bn_sprite_tiles_ptr.h"
#include "bn_sprite_affine_mat_ptr.h"
#include "bn_sprite_double_size_mode.h"
#include "bn_regular_bg_ptr.h"
#include "bn_bg_palette_item.h"
#include "bn_bg_palettes.h"
#include "bn_sprite_palettes.h"
#include "bn_sprite_text_generator.h"

#include "bn_regular_bg_items_canopy.h"
#include "bn_regular_bg_items_menu_boon_bg.h"
#include "bn_regular_bg_items_bg_dragon_resurrect.h"
#include "bn_sprite_items_pip.h"
#include "bn_sprite_items_hud_hp_bar.h"
#include "bn_sprite_items_level_pips.h"
#include "bn_sprite_items_shadow.h"
#include "bn_sprite_items_slash_grand_q0.h"
#include "bn_sprite_items_slash_grand_q1.h"
#include "bn_sprite_items_slash_grand_q2.h"
#include "bn_sprite_items_slash_grand_q3.h"
#include "bn_sprite_items_slash_grand_p0.h"
#include "bn_sprite_items_slash_grand_p1.h"
#include "bn_sprite_items_slash_grand_p2.h"
#include "bn_sprite_items_slash_grand_p3.h"
#include "bn_sprite_items_kiln_hound.h"
#include "bn_sprite_items_censer_wisp.h"
#include "bn_sprite_items_ember_glob.h"
#include "bn_sprite_items_brood_glob.h"
#include "bn_sprite_items_bramblebeak.h"
#include "bn_sprite_items_thorn_shard.h"
#include "bn_sprite_items_thorn_patch.h"
#include "bn_sprite_items_mossback_mauler.h"
#include "bn_sprite_items_mauler_mark.h"
#include "bn_sprite_items_cairn_hurler.h"
#include "bn_sprite_items_cairn_stone.h"
#include "bn_sprite_items_thornhide_l.h"
#include "bn_sprite_items_thornhide_r.h"
#include "bn_sprite_items_briarbill.h"
#include "bn_sprite_items_warden.h"
#include "bn_sprite_items_fireball.h"
#include "bn_sprite_items_ember.h"
#include "bn_sprite_items_heart.h"
#include "bn_sprite_items_kill_streak.h"
#include "bn_sprite_items_cyclone_fx0.h"
#include "bn_sprite_items_cyclone_fx1.h"
#include "bn_sprite_items_cyclone_fx2.h"
#include "bn_sprite_items_cyclone_fx3.h"
#include "bn_sprite_items_door_forest.h"
#include "bn_sprite_items_door_sandstone.h"
#include "bn_sprite_items_door_sanctum.h"
#include "bn_sprite_items_door_arrow.h"
#include "bn_sprite_items_enemy_arrow.h"
#include "bn_sprite_items_props.h"
#include "bn_sprite_items_prop_tree.h"
#include "bn_sprite_items_prop_giant_tree.h"
#include "bn_sprite_items_prop_redwood.h"
#include "bn_sprite_items_prop_redwood_trunk.h"
#include "bn_sprite_items_prop_pillar_trunk.h"
#include "bn_sprite_items_canopy_dither.h"
#include "bn_sprite_items_prop_pillar.h"
#include "bn_sprite_items_prop_stalagmite.h"
#include "bn_sprite_items_prop_cypress.h"
#include "bn_sprite_items_prop_icespire.h"
#include "bn_sprite_items_prop_monolith.h"
#include "bn_sprite_items_destructibles.h"
#include "bn_sprite_items_destructible_crystal.h"
#include "bn_sprite_items_destructible_spore.h"
#include "bn_sprite_items_destructible_frost.h"
#include "bn_sprite_items_vfx_lightning.h"
#include "bn_sprite_items_vfx_knife.h"
#include "bn_sprite_items_thief_knife.h"
#include "bn_sprite_items_vfx_chain.h"
#include "bn_sprite_items_vfx_flame.h"
#include "bn_sprite_items_vfx_gadgets.h"
#include "bn_sprite_items_vfx_nature.h"
#include "bn_sprite_items_chest.h"
#include "bn_sprite_items_relics.h"
#include "bn_sprite_items_card.h"
#include "bn_sprite_items_card_face.h"
#include "bn_sprite_items_card_ui_pointer.h"
#include "bn_sprite_items_card_back.h"
#include "bn_sprite_items_card_icons.h"
#include "bn_sprite_tiles.h"
#include "bn_sprites.h"
#include "bn_sprite_items_boons.h"
#include "bn_sprite_items_flame_icons.h"
#include "bn_sound_items.h"

#include "dof_font.h"
#include "dof_menu.h"
#include "dof_gear.h"
#include "dof_cards.h"
#include "dof_card_art.h"
#include "dof_card_animation.h"
#include "dof_run_probe.h"
#include "dof_checkpoint.h"
#include "dof_pause_menu.h"
#include "dof_pressure_probe.h"
#include "dof_kill_streak.h"
#include "dof_sprite_guard.h"
#include "dof_streak_art.h"
#include "dof_combo_art.h"
#include "dof_combo_probe.h"

#include "dof_iso.h"
#include "dof_motor.h"
#include "dof_avatar.h"
#include "dof_fx.h"
#include "dof_impact.h"
#include "dof_knight.h"
#include "bn_memory.h"
#include "bn_sprite_tiles_item.h"
#include "bn_sprite_items_sir_scrape.h"
#include "dof_boons.h"
#include "dof_room_gen.h"
#include "dof_combat_probe.h"
#include "dof_throw_art.h"
#include "dof_enemy_art.h"
#include "dof_enemy_probe.h"
#include "dof_boss_art.h"
#include "dof_boss_probe.h"

namespace dof
{
// Pit falls this run, read by the test harness.
int fall_probe = 0;
// Ledge help this run: dashes that came up short of the far edge.
struct ledge_probe_t
{
    int nudges = 0;     // carried onto a near edge instead of falling
    int hangs = 0;      // hung over the gap, waiting for a second dash
    int saves = 0;      // hangs rescued by that second dash
    int state = 0;      // this frame: 0 none, 1 nudging, 2 hanging
};
ledge_probe_t ledge_probe;
pressure_probe_t pressure_probe;
kill_streak_t kill_streak;
combo_probe_t combo_probe;
knight_probe_t knight_probe;
card_reveal_probe_t card_reveal_probe;


combat_probe_t combat_probe;
run_probe_t run_probe;
throw_probe_t throw_probe;
extra_probe_t extra_probe;
enemy_probe_t enemy_probe;
boss_probe_t boss_probe;

namespace
{
    // Only one descent is active. Keep streaming buffers in EWRAM rather
    // than adding4KiB to the run's already substantial IWRAM stack frame.
    BN_DATA_EWRAM_BSS bn::array<bn::array<bn::tile,64>,2> knight_tile_buffers;
    BN_DATA_EWRAM_BSS bn::array<bn::tile,16> tor_weapon_buffer;
    const bn::sprite_item* const slash_small[] = {
        &bn::sprite_items::slash_grand_q0, &bn::sprite_items::slash_grand_q1,
        &bn::sprite_items::slash_grand_q2, &bn::sprite_items::slash_grand_q3,
    };
    const bn::sprite_item* const slash_padded[] = {
        &bn::sprite_items::slash_grand_p0, &bn::sprite_items::slash_grand_p1,
        &bn::sprite_items::slash_grand_p2, &bn::sprite_items::slash_grand_p3,
    };
    // Wide safety bound for 512x512 procedural rooms (actual walls/pits enforced by procedural_room).
    constexpr int run_arena_r = 320;
    constexpr int hero_radius = 4;   // world units kept between the hero's feet and a wall or ledge
    // Knife aim assist: the throw locks onto the nearest live enemy within
    // this many screen degrees of the hero's facing and within its reach.
    constexpr int throw_aim_cone = 40;
    constexpr int throw_aim_range = 120;   // world units; the knife flies out 112

    // Screen angle (degrees counter-clockwise from east) of a world-space offset.
    int screen_angle_of(const bn::fixed_point& w)
    {
        int sx = (w.x() - w.y()).round_integer();
        int sy = ((w.x() + w.y()) / 2).round_integer();
        int a = bn::degrees_atan2(-sy, sx).round_integer();
        return a < 0 ? a + 360 : a;
    }

    int angle_gap(int a, int b)
    {
        int d = bn::abs(a - b) % 360;
        return d > 180 ? 360 - d : d;
    }

    constexpr int prop_radius = 7;   // trunks, pillars, braziers and barrels (see procedural_room::add_solid)

    // How far above its ground point each sprite's centre is drawn.
    // imp_lift and prop_lift adapt automatically to stand-in vs art/ override sprite sizes.
    constexpr int imp_lift = 13;
    constexpr int prop_lift = bn::sprite_items::props.shape_size().height() / 2 - 4;
    constexpr int wraith_lift = 13;
    constexpr int warden_lift = 29;
    constexpr int fireball_lift = 8;

    enum class enemy_kind
    {
        imp,
        wraith,
        warden,
        glob,
        bramble,
        mauler,
        hurler,
        thornhide,
        brood_glob,
        briarbill,
        sir_scrape,
    };

    bool is_boss(enemy_kind kind)
    {
        return kind == enemy_kind::warden || kind == enemy_kind::thornhide || kind == enemy_kind::briarbill;
    }

    // Six acts: Woods (Thornhide), Marsh (Briarbill), Desert (Sunstone Warden),
    // Cavern (Crystal Behemoth), Frostpeak (Glacier Sovereign), Sanctum (The Warden).
    constexpr bool is_boss_room_num(int r)
    {
        return stage_of_room(r) == rooms_per_act;
    }

    constexpr bool is_mini_boss_room(int r)
    {
        return step_of_room(r) == rooms_per_level && ! is_boss_room_num(r);
    }

    // Boons come from the doors of a level's second room and its mini-boss. The
    // others pay embers or healing, or every build would fill up before the end.
    constexpr bool is_lean_room(int r)
    {
        return step_of_room(r) != 2 && step_of_room(r) != rooms_per_level;
    }

    constexpr level_biome biome_for_room(int r)
    {
        return level_biome(act_of_room(r));
    }

    constexpr room_shape boss_shape_for_room(int r)
    {
        return boss_arena(biome_for_room(r));
    }

    constexpr const char* boss_title_for_room(int r)
    {
        constexpr const char* titles[run_acts] = {
            "Thornhide, the Rootbreaker", "Briarbill, the Hollow King", "Sunstone Warden",
            "Crystal Behemoth", "Glacier Sovereign", "The Warden",
        };
        return titles[act_of_room(r)];
    }

    constexpr bn::string_view boss_short_name_for_room(int r)
    {
        constexpr bn::string_view names[run_acts] = { "Thornhide", "Briarbill", "Sunstone", "Behemoth", "Glacier", "Warden" };
        return names[act_of_room(r)];
    }

    constexpr const char* act_name(int r)
    {
        constexpr const char* names[run_acts] = { "Woods", "Marsh", "Desert", "Cavern", "Frostpeak", "Sanctum" };
        return names[act_of_room(r)];
    }

    constexpr const char* level_name(int r)
    {
        constexpr const char* names[run_acts][levels_per_act] = {
            { "Forest Edge", "Deep Woods", "Old Grove", "Thornhide's Den" },
            { "Reedbank", "Sinking Mire", "Lantern Bog", "The Hollow" },
            { "Dune Road", "Canyon Rim", "Buried Temple", "Sunspire" },
            { "Cave Mouth", "Crystal Halls", "Black River", "The Abyss" },
            { "Snowline", "Ice Caves", "Whiteout Pass", "Glacier Crown" },
            { "Ash Fields", "Lava Works", "Burnt Cloister", "The Last Court" },
        };
        return names[act_of_room(r)][level_of_room(r) - 1];
    }

    // The mini-bosses that end an act's first three levels: a champion of one
    // of the big foes, from the desert on sometimes a pair, and in the third
    // level one of each.
    struct mini_boss
    {
        enemy_kind kind;
        const char* name;
        bool pair;
        enemy_kind second = kind;
    };

    constexpr mini_boss mini_boss_for_room(int r)
    {
        constexpr mini_boss foes[run_acts][2] = {
            { { enemy_kind::mauler, "Old Mossback", false },      { enemy_kind::hurler, "The Cairnkeeper", false } },
            { { enemy_kind::brood_glob, "Mire Matron", false },   { enemy_kind::mauler, "Bogstomper", false } },
            { { enemy_kind::hurler, "The Dune Twins", true },     { enemy_kind::mauler, "Sunbaked Brute", false } },
            { { enemy_kind::brood_glob, "Geode Mother", false },  { enemy_kind::mauler, "The Deep Brothers", true } },
            { { enemy_kind::mauler, "Rimeback", false },          { enemy_kind::hurler, "The Avalanche", true } },
            { { enemy_kind::brood_glob, "Cinder Matron", false }, { enemy_kind::mauler, "The Ash Brothers", true } },
        };
        constexpr const char* duos[run_acts] = {
            "Moss and Cairn", "Mire and Stomp", "Dune and Brute", "Geode and Stone", "Rime and Avalanche", "Cinder and Ash",
        };
        const mini_boss* act = foes[act_of_room(r)];
        if(level_of_room(r) == 3) return { act[0].kind, duos[act_of_room(r)], true, act[1].kind };
        return act[level_of_room(r) == 1 ? 0 : 1];
    }

    // Biome-specific 16-color OBJ palettes for Ember Glob & Brood Glob (0 extra VRAM tiles!)
    // Matches ember_glob.bmp's exact index ramp: 0=key, 1..2=eyes, 7..9=body, 11..12=highlight, 13..15=core/splash.
    constexpr bn::color marsh_glob_colors[16] = {
        bn::color(31,  0, 31), bn::color( 3,  5,  4), bn::color( 6,  9,  7), bn::color( 5,  8,  6),
        bn::color( 6, 10,  7), bn::color( 9, 15, 10), bn::color(14, 21, 14), bn::color( 7, 13,  8),
        bn::color(11, 20, 11), bn::color(18, 27, 14), bn::color(16, 24, 14), bn::color(23, 29, 20),
        bn::color(28, 31, 24), bn::color( 6, 16,  9), bn::color(13, 25, 11), bn::color(24, 31, 16),
    };
    constexpr bn::color cavern_glob_colors[16] = {
        bn::color(31,  0, 31), bn::color( 3,  4,  7), bn::color( 5,  7, 11), bn::color( 5,  7, 10),
        bn::color( 6,  9, 14), bn::color( 9, 14, 20), bn::color(14, 20, 26), bn::color( 6, 11, 16),
        bn::color( 9, 18, 24), bn::color(15, 25, 29), bn::color(14, 23, 27), bn::color(22, 29, 31),
        bn::color(27, 31, 31), bn::color( 6, 13, 21), bn::color(11, 22, 29), bn::color(21, 30, 31),
    };
    constexpr bn::color frost_glob_colors[16] = {
        bn::color(31,  0, 31), bn::color( 4,  5,  8), bn::color( 7,  9, 13), bn::color( 7,  9, 12),
        bn::color( 9, 12, 17), bn::color(13, 18, 23), bn::color(19, 24, 28), bn::color(10, 15, 21),
        bn::color(15, 22, 27), bn::color(22, 28, 31), bn::color(20, 26, 30), bn::color(26, 30, 31),
        bn::color(30, 31, 31), bn::color(10, 17, 25), bn::color(17, 25, 30), bn::color(26, 31, 31),
    };
    constexpr bn::sprite_palette_item marsh_glob_palette(marsh_glob_colors, bn::bpp_mode::BPP_4);
    constexpr bn::sprite_palette_item cavern_glob_palette(cavern_glob_colors, bn::bpp_mode::BPP_4);
    constexpr bn::sprite_palette_item frost_glob_palette(frost_glob_colors, bn::bpp_mode::BPP_4);

    const bn::sprite_item& enemy_item(enemy_kind kind)
    {
        switch(kind)
        {
        case enemy_kind::imp: return bn::sprite_items::kiln_hound;
        case enemy_kind::wraith: return bn::sprite_items::censer_wisp;
        case enemy_kind::glob: return bn::sprite_items::ember_glob;
        case enemy_kind::brood_glob: return bn::sprite_items::brood_glob;
        case enemy_kind::bramble: return bn::sprite_items::bramblebeak;
        case enemy_kind::mauler: return bn::sprite_items::mossback_mauler;
        case enemy_kind::hurler: return bn::sprite_items::cairn_hurler;
        case enemy_kind::thornhide: return bn::sprite_items::thornhide_l;
        case enemy_kind::briarbill: return bn::sprite_items::briarbill;
        case enemy_kind::sir_scrape: return bn::sprite_items::sir_scrape;
        default: return bn::sprite_items::warden;
        }
    }

    int enemy_death_duration(enemy_kind kind)
    {
        return kind == enemy_kind::sir_scrape ? knight_art::death_duration :
               kind == enemy_kind::imp ? enemy_art::hound::death_duration :
               kind == enemy_kind::glob ? enemy_art::glob::death_duration :
               kind == enemy_kind::brood_glob ? enemy_art::brood_glob::death_duration :
               kind == enemy_kind::briarbill ? 36 :
               kind == enemy_kind::bramble ? enemy_art::bramble::death_duration :
               kind == enemy_kind::mauler ? enemy_art::mauler::death_duration :
               kind == enemy_kind::hurler ? enemy_art::hurler::death_duration :
               kind == enemy_kind::thornhide ? 66 : enemy_art::wisp::death_duration;
    }

    int enemy_attack_duration(enemy_kind kind)
    {
        return kind == enemy_kind::sir_scrape ? knight_art::attack_duration :
               kind == enemy_kind::imp ? enemy_art::hound::attack_duration :
               kind == enemy_kind::glob ? enemy_art::glob::attack_duration :
               kind == enemy_kind::brood_glob ? enemy_art::brood_glob::attack_duration :
               kind == enemy_kind::bramble ? enemy_art::bramble::attack_duration :
               kind == enemy_kind::mauler ? enemy_art::mauler::attack_duration :
               kind == enemy_kind::hurler ? enemy_art::hurler::attack_duration : enemy_art::wisp::attack_duration;
    }

    struct enemy
    {
        enemy_kind kind;
        bn::sprite_ptr sprite;
        bn::sprite_ptr shadow;
        bn::fixed_point pos;
        bn::fixed_point knock;
        int hp;
        int max_hp;
        int timer = 0;
        int state = 0;
        int flash = 0;
        int spawn = 30;
        int last_swing = -1;
        int last_throw_out = -1;
        int last_throw_back = -1;
        int extra_attack = -1;       // last attack whose extra projectiles hit it
        uint8_t extra_hits = 0;      // which of them have
        int last_wren_volley = -1;
        unsigned wren_volley_hits = 0;
        int anim = 0;
        int attack_tick = -1;
        int death_tick = -1;
        bn::fixed attack_angle = 0;
        bool facing_left = false;
        bool facing_back = false;
        bn::fixed_point attack_target {};
        bn::optional<bn::sprite_ptr> attack_marker {};
        enemy_status status {};   // Burn and Charge (dof_boons.h)
        bn::optional<bn::sprite_ptr> body_part {};
        int boss_phase = 1;
        int boss_combo = 0;
        int boss_windup = 30;
        bool elite = false;                     // tougher, faster, wears an ember crest
        bool champion = false;                  // a mini-boss, or an act's boss without its own kind
        bn::optional<bn::sprite_ptr> crest {};
        int generation = 0; // unique for this run, independent of vector slots
        int knight_slot = -1;
        int shown_frame = -1;
        int block_cooldown = 0;
        int block_jolt = 0;
        bn::fixed_point route {};       // where it's walking to, while the hero is out of a straight line
        bool route_direct = true;
        int route_wait = 0;
    };

    // The rest of a wave, waiting for room in the fight.
    struct reserve_foe
    {
        enemy_kind kind;
        bool elite;
    };

    // Foes up at once in an ordinary wave. More than this is slow, and hard to
    // read; the others come in as these fall, so a room holds as many as ever.
    constexpr int crowd_limit = 8;

    struct projectile
    {
        bn::sprite_ptr sprite;
        bn::fixed_point pos;
        bn::fixed_point vel;
        int life;
        bool debris = false;
        int launch_delay = 0;
        bool thorn = false;     // a shard of Thornhide's stomp ring
    };

    // Thorns that burst from the arena floor after Thornhide's roar: a red
    // crack first, then they sprout and stay for the rest of the fight.
    struct thorn_patch
    {
        bn::sprite_ptr sprite;
        bn::fixed_point pos;
        int age = 0;
    };

    constexpr int thorn_warning_ticks = 50;     // cracked ground, harmless
    constexpr int thorn_grow_ticks = 8;         // sprouting, harmless
    constexpr int thorn_radius = 11;

    // After a swing ends, how long the next press still continues the chain.
    constexpr int combo_grace_ticks = 14;

    // After a finisher (the spin or the lunge) the blade rests before the next
    // chain. Moving, dashing and throwing still work. A press this late in the
    // rest is remembered, so the next chain starts on time.
    constexpr int combo_rest_ticks = 26;
    constexpr int combo_rest_ticks_sai = 18;    // its whole chain is shorter
    constexpr int combo_rest_buffer = 8;
    constexpr int combo_ready_ticks = 10;       // how long the ready mark shows
    constexpr int lunge_ticks = 10;

    struct thrown_stone
    {
        bn::sprite_ptr sprite;
        bn::sprite_ptr marker;
        bn::sprite_ptr shadow;
        bn::fixed_point start;
        bn::fixed_point target;
        int age = 0;
        int flight = enemy_art::hurler::flight_ticks;   // ticks in the air
        int lift = 24;          // height it leaves the thrower's hands at
        int peak = 30;          // extra height at the top of the arc
        int delay = 0;          // ticks before it leaves (volleys), marker already showing
        bool debris = false;    // Thornhide's crash volley
    };

    struct pickup
    {
        bn::sprite_ptr sprite;
        bn::fixed_point pos;
        int value;
        int life = 0;
    };

    struct arena_prop
    {
        bn::sprite_ptr sprite;
        bn::sprite_ptr shadow;
        bn::fixed_point pos;
        bool brazier = false;
        int8_t giant_part_offset = -1;
        uint8_t extra_parts = 0;
        uint8_t hp = 0;            // 0 = indestructible; >0 = destructible cracked pillar (3 HP) or barricade (2 HP)
        uint8_t hit_flash = 0;     // impact shake frames
        bool is_rune_switch = false; // triggers Sunken Causeway rising bridge when struck!
        bool destroyed = false;
    };

    struct destructible_prop
    {
        bn::sprite_ptr sprite;
        bn::optional<bn::sprite_ptr> shadow;
        bn::fixed_point pos;
        uint8_t biome = 0;   // 0=barrel, 1=sandstone urn, 2=sanctum ember urn
        uint8_t state = 0;   // 0=intact, 1=impact flash, 2=shatter burst, 3=rubble
        uint8_t timer = 0;
    };

    struct exit_door
    {
        bn::sprite_ptr sprite;
        bn::optional<bn::sprite_ptr> shadow;
        bn::optional<bn::sprite_ptr> icon;
        bn::optional<bn::sprite_ptr> arrow;
        bn::fixed_point pos;
        reward_kind reward = reward_kind::cinder;
        room_shape next_shape = room_shape::forest_clearing;
        bool open = false;
        bn::fixed drop_z = 0;
        bn::fixed drop_vz = 0;
        bool landed = true;
    };

    struct lightning_bolt
    {
        bn::sprite_ptr sprite;
        bn::fixed_point pos;
        int timer = 12;
    };

    struct phantom_knife
    {
        bn::sprite_ptr sprite;
        bn::fixed_point pos;
        bn::fixed_point vel;
        int state = 0;   // 0 = orbiting, 1 = darting at foe
        int timer = 0;
        bn::fixed angle = 0;
    };

    struct ember_pool
    {
        bn::sprite_ptr sprite;
        bn::fixed_point pos;
        int life = 120;
        int tick_cd = 0;
    };

    struct cinder_bomb_obj
    {
        bn::sprite_ptr sprite;
        bn::sprite_ptr shadow;
        bn::fixed_point start;
        bn::fixed_point target;
        bn::fixed_point pos;
        int tick = 0;
        int flight = 30;
        int fuse = 16;
        bool half = false;           // an extra projectile
    };

    struct volt_boomerang_obj
    {
        bn::sprite_ptr sprite;
        bn::fixed_point pos;
        bn::fixed_point vel;
        int tick = 0;
        bool returning = false;
        int pass_id = 0;
        bool half = false;           // an extra projectile
    };

    struct flock_bird_obj
    {
        bn::sprite_ptr sprite;
        bn::fixed_point pos;
        bn::fixed_point vel;
        int state = 0;   // 0 = V-formation follow, 1 = swooping at enemy
        int timer = 0;
    };

    struct arena_hazard
    {
        bn::sprite_ptr mark;
        bn::fixed_point pos;
        int timer = 52;   // telegraph countdown before eruption
    };

    enum class loot_kind : uint8_t
    {
        ember = 0,
        heart = 1,
        relic = 2,
        gear = 3,       // relic_id indexes _ground_gear
        card = 4,       // relic_id indexes _ground_cards
    };

    struct loot_drop
    {
        bn::sprite_ptr sprite;
        bn::sprite_ptr shadow;
        bn::fixed_point pos;
        bn::fixed_point vel;
        bn::fixed z = 8;
        bn::fixed vz = 2;
        loot_kind kind = loot_kind::ember;
        uint8_t relic_id = 0;
        int life = 0;
    };

    enum class room_prize_kind : uint8_t
    {
        chest = 0,           // Most common (~55%): classic loot-fountain treasure chest
        card_cache = 1,      // ~18%: guaranteed Arcana Card + bonus embers
        relic_shrine = 2,    // ~15%: guaranteed Gear / Relic cache + bonus embers
        hearth_fountain = 3, // ~12% (boosted when hurt): Vitality hearts or Ember jackpot
    };

    struct room_chest
    {
        bn::sprite_ptr sprite;
        bn::sprite_ptr shadow;
        bn::fixed_point pos;
        uint8_t state = 0;  // 0=locked, 1=ready/claimable, 2=claimed/open
        room_prize_kind kind = room_prize_kind::chest;
        bn::fixed drop_z = 0;
        bn::fixed drop_vz = 0;
        bool landed = true;
        uint8_t sub_frame = 0;
    };

    struct relic_def
    {
        const char* toast;
    };

    constexpr relic_def relic_defs[] = {
        { "Ruby Blade +1 DMG" },
        { "Sunstone Ring +Speed" },
        { "Iron Charm +1 Max HP" },
        { "Storm Amulet +Lightning" },
        { "Twin Fang +1 Knife" },
        { "Cinder Cloak +1 Flame" },
    };

    bn::fixed dist2(const bn::fixed_point& a, const bn::fixed_point& b)
    {
        bn::fixed dx = a.x() - b.x();
        bn::fixed dy = a.y() - b.y();
        return dx * dx + dy * dy;
    }

    // Whether two points are less than r apart. Most aren't even close, and
    // those cost no multiplications: use it for shots against many things.
    bool within(const bn::fixed_point& a, const bn::fixed_point& b, int r)
    {
        int far = r << 12;
        int dx = a.x().data() - b.x().data();
        if(dx >= far || dx <= -far) return false;
        int dy = a.y().data() - b.y().data();
        if(dy >= far || dy <= -far) return false;
        dx >>= 6;
        dy >>= 6;
        return dx * dx + dy * dy < r * r << 12;
    }

    // Draw order for small things that fly about. Changing it means sorting
    // the sprites again, so one or two steps out (a few pixels) will do.
    void fly_z(bn::sprite_ptr& sprite, int z)
    {
        int off = sprite.z_order() - z;
        if(off > 2 || off < -2) sprite.set_z_order(z);
    }

    bn::fixed angle_between(const bn::fixed_point& from, const bn::fixed_point& to)
    {
        bn::fixed a = bn::degrees_atan2((to.y() - from.y()).round_integer(), (to.x() - from.x()).round_integer());

        if(a < 0)
        {
            a += 360;
        }

        return a >= 360 ? bn::fixed(0) : a;
    }

    bn::fixed_point from_angle(bn::fixed degrees, bn::fixed speed)
    {
        while(degrees < 0)
        {
            degrees += 360;
        }

        while(degrees >= 360)
        {
            degrees -= 360;
        }

        return bn::fixed_point(bn::degrees_lut_cos(degrees) * speed, bn::degrees_lut_sin(degrees) * speed);
    }

    bn::fixed_point clamp_to_arena(bn::fixed_point p, int margin)
    {
        bn::fixed lo = -run_arena_r + margin;
        bn::fixed hi = run_arena_r - margin;
        p.set_x(bn::clamp(p.x(), lo, hi));
        p.set_y(bn::clamp(p.y(), lo, hi));
        return p;
    }

    class descent
    {

    public:
        // Moves the dice on, so two runs from the same save differ.
        void stir(unsigned moment)
        {
            unsigned mixed = moment * 2654435761u;
            for(unsigned i = mixed >> 20; i > 0; --i) _rng.update();
            for(unsigned i = (mixed >> 8) & 4095; i > 0; --i) _gear_rng.update();
        }

        explicit descent(const save_data& save) :
            _save(save),
            _camera(bn::camera_ptr::create(0, 0)),
            _avatar(_camera),
            _fx(_camera),
            _impacts(_camera),
            _text(dof::sprite_font)
        {
            enemy_probe = enemy_probe_t();
            knight_probe = knight_probe_t();
            wren_art::probe = wren_art::probe_t();
            tor_art::probe = tor_art::probe_t();
            extra_probe = extra_probe_t();
            boss_probe = boss_probe_t();
            flame_probe = flame_probe_t();
            fall_probe = 0;
            ledge_probe = ledge_probe_t();
            gear_probe = gear_probe_t();
            card_probe.found_run = 0;
            card_probe.dropped_run = 0;
            for(int& n : card_probe.tier_counts) n = 0;
            _hand = chosen_hand();
            _cards = hand_totals(_hand);
            for(int i = 0; i < save.runs * 3 + save.heat; ++i)
            {
                _rng.update();
                _gear_rng.update();
                _gear_rng.update();
            }

            int c_tier = camp_tier(save);
            _hero_xp_live = bn::max(0, save.hero_xp);
            _hero_lv_live = hero_level_capped(save);
            int asc       = bn::clamp(int(save.hero_ascension), 0, max_hero_ascension);
            int sub_hp    = hero_sub_rank(save, hero_sub_stat::vit_hp);
            int sub_pow   = hero_sub_rank(save, hero_sub_stat::atk_power);
            int sub_move  = hero_sub_rank(save, hero_sub_stat::agi_move);
            int sub_dash  = hero_sub_rank(save, hero_sub_stat::agi_dash);
            int sub_recov = hero_sub_rank(save, hero_sub_stat::agi_recover);
            int sub_pivot = hero_sub_rank(save, hero_sub_stat::agi_pivot);
            int sub_grace = hero_sub_rank(save, hero_sub_stat::def_grace);
            _max_hp = 60 + save.up_hp * 15 + hero_max_hp_bonus(_hero_lv_live) + camp_hp_bonus(save)
                    + asc * 20 + sub_hp * 10;
            _damage = 2 + save.up_damage + hero_atk_bonus(_hero_lv_live) + asc + sub_pow;
            _tuning = tuning();  // whatever the Movement Lab is set to
            _tuning.run_speed_x100 += sub_move * 6;
            _tuning.dash_distance += sub_dash * 3;
            _tuning.exit_speed_pct = bn::min(115, _tuning.exit_speed_pct + sub_dash * 2);
            _tuning.recharge_frames = bn::max(_tuning.recharge_frames - save.up_dash * 5 - sub_recov * 3, 6);
            _tuning.turn_boost_x10 += sub_pivot * 4;
            _tuning.accel_frames = bn::max(1, _tuning.accel_frames - sub_pivot / 2);
            _tuning.stop_frames = bn::max(1, _tuning.stop_frames - sub_pivot / 2);
            _tuning.iframes_after += sub_grace / 2;

            // Camp Lv 2+ Hero Signatures: Sky gets brisker dash recovery; Kael gets heavier brawn
            if(c_tier >= 1)
            {
                if(save.active_hero == 0)
                {
                    _tuning.recharge_frames = bn::max(_tuning.recharge_frames - 4, 6);
                }
                else if(save.active_hero == 1)
                {
                    _max_hp += 15;
                    if(c_tier >= 2)
                    {
                        _damage += 1;
                    }
                }
            }

            // Pip's Bazaar Heart Blessing (+20 Max HP for this expedition)
            if(save.run_blessing > 0)
            {
                _max_hp += 20;
                save_data consumed = load_save();
                consumed.run_blessing = 0;
                store_save(consumed);
            }
            _hp = _max_hp;

            // The hand's stats, through the same totals gear used.
            _gear = _cards.gear;
            _gear_hp = _gear[gear_stat::max_hp] * 15;
            _max_hp += _gear_hp;
            _hp = _max_hp;
            _hp_display = _hp;

            create_canopy();
            _text.set_bg_priority(1);
        }

        run_result play()
        {
            run_result result;
            int first = choose_start();

            for(int room = first; room <= rooms_per_run; ++room)
            {
                if(_room_override >= 0)
                {
                    room = _room_override;
                    _room_override = -1;
                }
                result.room = room;

                if(! play_room(room))
                {
                    drop_checkpoint_run();
                    result.embers = _run_embers;
                    result.xp_gained = _run_xp;
                    result.levels_gained = _run_levels;
                    result.camp_xp_gained = _run_camp_xp;
                    fill_card_result(result);
                    return result;
                }

                _run_camp_xp += 3;
                if(_room_override < 0 && room < rooms_per_run && step_of_room(room + 1) == 1) keep_run(room + 1);
            }

            drop_checkpoint_run();
            result.won = true;
            result.embers = _run_embers;
            result.xp_gained = _run_xp;
            result.levels_gained = _run_levels;
            result.camp_xp_gained = _run_camp_xp + 25;
            fill_card_result(result);
            return result;
        }

    private:
        // Boons to pick for each biome skipped by a later start.
        static constexpr int catch_up_per_act = 2;

        // The run as it stands at the start of a level.
        void keep_run(int room)
        {
            checkpoint kept = load_checkpoint();
            kept.reached_act = bn::max(int(kept.reached_act), act_of_room(room));
            kept.room = room;
            kept.next_shape = _next_shape;
            kept.active_hero = _save.active_hero;
            kept.heat = _save.heat;
            kept.hp = _hp;
            kept.max_hp = _max_hp;
            kept.damage = _damage;
            kept.gear_hp = _gear_hp;
            kept.embers = _run_embers;
            kept.gems = _run_gems;
            kept.lightning_lvl = _lightning_lvl;
            kept.knife_lvl = _knife_lvl;
            kept.flame_lvl = _flame_lvl;
            kept.tuning = _tuning;
            for(int i = 0; i < gear_slot_count; ++i) kept.worn[i] = _worn[i];
            kept.gear = _gear;
            kept.book = _book;
            kept.hand = _hand;
            kept.found_count = _found_cards.size();
            for(int i = 0; i < _found_cards.size(); ++i) kept.found[i] = _found_cards[i];
            store_checkpoint(kept);
            ++checkpoint_probe.stored;
        }

        void restore_run(const checkpoint& kept)
        {
            _save.active_hero = kept.active_hero;
            _save.heat = kept.heat;
            _next_shape = kept.next_shape;
            _hp = kept.hp;
            _max_hp = kept.max_hp;
            _hp_display = _hp;
            _damage = kept.damage;
            _gear_hp = kept.gear_hp;
            _run_embers = kept.embers;
            _run_gems = kept.gems;
            _tuning = kept.tuning;
            for(int i = 0; i < gear_slot_count; ++i) _worn[i] = kept.worn[i];
            _gear = kept.gear;
            _book = kept.book;
            sync_boon_levels();
            // Relics raise these past the book.
            _lightning_lvl = kept.lightning_lvl;
            _knife_lvl = kept.knife_lvl;
            _flame_lvl = kept.flame_lvl;
            _hand = kept.hand;
            _cards = hand_totals(_hand);
            _found_cards.clear();
            for(int i = 0; i < kept.found_count; ++i) _found_cards.push_back(kept.found[i]);
            for(int i = 0; i < boon_count; ++i) flame_probe.levels[i] = uint8_t(_book.level(boon_id(i)));
            ++checkpoint_probe.restored;
        }

        // Where to set out from, on a black screen: the run kept, if there is
        // one, then every biome reached, furthest first. Returns the first room.
        int choose_start()
        {
            checkpoint kept = load_checkpoint();
            int rows = (kept.room ? 1 : 0) + kept.reached_act + 1;
            // L held is the tests' way straight into the first room.
            if(rows == 1 || bn::keypad::l_held()) return 1;

            bn::vector<bn::sprite_ptr, 80> lines;
            int row = 0;
            bool dirty = true;
            checkpoint_probe.menu = rows;
            _camera.set_position(1000, 1000);       // nothing but the words
            _hearts.clear();
            _ember_hud.clear();
            bn::bg_palettes::set_fade(bn::colors::black, 0);
            bn::sprite_palettes::set_fade(bn::colors::black, 0);

            for(int frame = 0; ; ++frame)
            {
                if(dirty)
                {
                    dirty = false;
                    lines.clear();
                    bn::core::update();
                    checkpoint_probe.row = row;
                    _text.set_center_alignment();
                    (void) _text.generate_optional(0, -58, "Set out from", lines);
                    for(int i = 0; i < rows; ++i)
                    {
                        bool resume = kept.room && i == 0;
                        int act = kept.reached_act - (i - (kept.room ? 1 : 0));
                        int room = resume ? int(kept.room) : act * rooms_per_act + 1;
                        bn::string<40> line;
                        if(resume) line += "Continue  ";
                        line += level_label(room);
                        line += "  ";
                        line += resume ? level_name(room) : act_name(room);
                        (void) _text.generate_optional(0, -36 + i * 13, line, lines);
                        if(i == row)
                        {
                            auto mark = bn::sprite_items::pip.create_sprite_optional(-_text.width(line) / 2 - 10, -35 + i * 13);
                            if(mark) lines.push_back(bn::move(*mark));
                        }
                    }
                    bn::string<40> help;
                    int act = kept.reached_act - (row - (kept.room ? 1 : 0));
                    if(kept.room && row == 0) help = "The run you left";
                    else if(kept.room) help = "Ends the run you left";
                    else if(act == 0) help = "The whole journey";
                    if(! (kept.room && row == 0) && act > 0)
                    {
                        help = bn::to_string<4>(act * catch_up_per_act);
                        help += " boons to catch up";
                        if(kept.room) help += ", ends old run";
                    }
                    (void) _text.generate_optional(0, 66, help, lines);
                }

                if(bn::keypad::up_pressed()) { row = (row + rows - 1) % rows; dirty = true; }
                else if(bn::keypad::down_pressed()) { row = (row + 1) % rows; dirty = true; }
                else if(frame > 10 && (bn::keypad::a_pressed() || bn::keypad::start_pressed())) break;
                bn::core::update();
            }

            bn::sound_items::sfx_select.play_optional(0.7);
            lines.clear();
            _menu_press = true;
            checkpoint_probe.menu = 0;
            bn::bg_palettes::set_fade(bn::colors::black, 1);
            bn::sprite_palettes::set_fade(bn::colors::black, 1);
            bn::core::update();
            if(kept.room && row == 0)
            {
                restore_run(kept);
                return kept.room;
            }

            // The embers of the run left behind still come home.
            if(kept.room) _run_embers += kept.embers;
            drop_checkpoint_run();
            int act = kept.reached_act - (row - (kept.room ? 1 : 0));
            _catch_up = checkpoint_probe.catch_up = act * catch_up_per_act;
            return act * rooms_per_act + 1;
        }

        int _catch_up = 0;

        // The run-end screen lists the cards found, best first.
        void fill_card_result(run_result& result) const
        {
            result.cards_found = _found_cards.size();
            result.gems = _run_gems;
            result.best_count = 0;
            for(int tier = card_tier_count - 1; tier >= 0; --tier)
            {
                for(const card_id& card : _found_cards)
                {
                    if(card.tier == tier && result.best_count < 3)
                    {
                        result.best_kind[result.best_count] = card.kind;
                        result.best_tier[result.best_count] = card.tier;
                        ++result.best_count;
                    }
                }
            }
        }

        save_data _save;        // a copy: a run picked up again brings its own hero and heat
        bn::random _rng;
        bn::camera_ptr _camera;
        procedural_room _room;
        bn::optional<bn::regular_bg_ptr> _canopy;
        hero_motor _motor;
        hero_avatar _avatar;
        fx_layer _fx;
        impact_layer _impacts;
        int _enemy_generation = 0;
        bool _last_hit_critical = false;
        int _last_hit_damage = 0;
        int _spawn_sfx_wait = 0;

        // Enemy arrival: a flickering scorch mark for the telegraph, then a
        // flame burst with the enemy inside, flashing until it can act.
        static constexpr int spawn_reveal = 14;     // frames from the burst until it acts
        static constexpr int spawn_telegraph = 32;  // frames of warning before the burst
        motor_tuning _tuning;
        bn::vector<bn::sprite_ptr, 4> _slashes;
        bn::sprite_affine_mat_ptr _slash_mat = bn::sprite_affine_mat_ptr::create();
        bool _slash_is_padded = false;
        bn::sprite_text_generator _text;
        bn::vector<enemy, 16> _enemies;
        bn::vector<reserve_foe, 12> _reserve;
        int _reserve_wait = 0;
        bn::vector<projectile, 36> _projectiles;
        bn::vector<thrown_stone, 12> _stones;
        bn::vector<thorn_patch, 3> _thorns;
        int _boss_last_move = -1;   // Thornhide's attack picker: 0 sweep, 1 charge, 2 stomp
        int _boss_roar_hp = 0;    // hurlers' lobs and Thornhide's volleys
        bn::vector<pickup, 16> _pickups;
        bn::vector<arena_prop, 8> _props;
        bn::vector<bn::sprite_ptr, 24> _giant_tree_parts;
        bn::vector<destructible_prop, 8> _destructibles;
        bn::vector<exit_door, 2> _doors;
        bn::vector<bn::sprite_ptr, 3> _enemy_arrows;
        bn::vector<bn::sprite_ptr, 4> _dither_masks;
        bn::vector<lightning_bolt, 6> _bolts;
        bn::vector<phantom_knife, 4 + max_extra_projectiles> _knives;
        bn::vector<ember_pool, 10> _flames;
        bn::vector<cinder_bomb_obj, 3 + max_extra_projectiles> _bombs;
        bn::vector<volt_boomerang_obj, 3 + max_extra_projectiles> _boomerangs;
        bn::vector<flock_bird_obj, 5> _birds;
        bn::vector<bn::sprite_ptr, 6> _spore_motes;
        bn::vector<loot_drop, 12> _loot;
        bn::optional<room_chest> _chest;
        bn::optional<arena_hazard> _hazard;
        int _hazard_cd = 150;
        int _toast_timer = 0;
        int _lightning_lvl = 0;
        int _lightning_cd = 0;
        int _knife_lvl = 0;
        int _knife_launch_cd = 0;
        int _flame_lvl = 0;
        int _flame_drop_cd = 0;
        int _bomb_lvl = 0;
        int _bomb_cd = 0;
        int _boom_lvl = 0;
        int _boom_cd = 0;
        int _boom_pass_serial = 1000;
        int _flock_lvl = 0;
        int _flock_cd = 0;
        bn::fixed _flock_heading = 270;
        int _spore_lvl = 0;
        int _spore_tick_cd = 0;
        bn::fixed _spore_angle = 0;
        int _nature_anim = 0;
        boon_book _book;          // this run's boons and their levels
        int _dash_serial = 0;     // counts dashes, so Thunder Dash charges a foe once a dash
        int _debug_reward = 0;    // L cycles boon screens for testing
        bn::vector<bn::sprite_ptr, 16> _hearts;
        bn::vector<bn::sprite_ptr, 12> _ember_hud;
        bn::vector<bn::sprite_ptr, 5> _level_hud;
        bn::vector<bn::sprite_ptr, 12> _boss_bar;
        bn::vector<bn::sprite_ptr, 12> _boss_name;
        bn::vector<bn::sprite_ptr, 24> _banner;
        bn::vector<bn::sprite_ptr, 5> _streak_sprites;
        bn::vector<bn::sprite_ptr, 4> _cyclone_fx;
        bool _cyclone_fx_skipped = false;

        // hero state (world coordinates)
        bn::fixed_point _pos;  // copy of _motor.pos(), updated every frame
        bn::fixed_point _last_safe_pos;
        bn::fixed_point _cam_pos;
        int _next_shape = -1;
        bool _shapes_seen[int(room_shape::count)] = {};     // so one level doesn't repeat a room
        int _last_shape = -1;
        int _current_room_num = 1;
        int _room_override = -1;
        int _max_hp = 60;
        int _hp = 60;
        int _hp_display = 60;
        int _hp_drain_hold = 0;
        int _run_xp = 0;
        int _run_levels = 0;
        int _run_camp_xp = 0;
        int _hero_xp_live = 0;
        int _hero_lv_live = 1;
        int _damage = 2;
        int _hitstop = 0;        // impact pause frames left: the world holds still
        bool _menu_press = false;     // the A that closed a menu is not an attack
        int _press_buffer = 0;   // A/B/R pressed during a pause (1/2/4), used after it
        int _depth = 1;          // room number, for enemy health

        // Gear (docs/GEAR.md). Its own random stream, so gear never changes
        // how enemies roll.
        gear_item _worn[gear_slot_count];
        gear_stats _gear;
        gear_item _ground_gear[6];
        bn::random _gear_rng;
        int _gear_hp = 0;

        // Cards (docs/CARDS.md): the hand is the best cards owned, fixed for
        // the whole run. Cards picked up are saved at once.
        card_hand _hand;
        card_totals _cards;
        card_id _ground_cards[6];
        bn::vector<card_id, 32> _found_cards;
        bn::optional<bn::sprite_ptr> _card_face;
        bn::optional<bn::sprite_ptr> _card_icon;
        bn::vector<bn::sprite_ptr, 24> _card_text;
        int _card_show = 0;
        bool _hud_retry = false;    // ember count waiting for sprite tiles
        int _run_gems = 0;          // gems found this run, kept at once
        int _card_flip_tier = 0;
        int _kills = 0;
        int _walk_tick = 0;
        int _swing_tick = -1;
        int _ledge_hang = 0;        // frames hung over a gap after a short dash; -1 while being carried
        int _spin_tick = -1;
        int _combo_stage = 0;       // swings so far in the chain (1-3); 4 while the spin plays
        int _combo_window = 0;
        int _combo_rest = 0;        // ticks until the blade is ready again, set as a finisher starts
        int _combo_ready = 0;
        bn::optional<bn::sprite_ptr> _rest_mark;
        int _swing_stage = 0;       // the swing on screen: 2 is a backhand, 3 the heavy cut
        bool _lunge = false;        // A A Dash: the dash cuts everything it passes
        bool _attack_queued = false;
        bool _spin_impacted = false;
        int _attack_x = 1;
        int _attack_y = 1;
        int _swing_id = 0;
        bn::optional<bn::sprite_ptr> _return_knife;
        struct extra_throw
        {
            bn::sprite_ptr sprite;
            bn::fixed_point pos;
            bn::fixed_point velocity;
            int age = 0;
            int slot = 0;
            bool returning = false;
        };
        bn::vector<extra_throw, max_extra_projectiles> _extra_throws;
        bn::vector<bn::sprite_ptr, 16> _knife_chain;
        bn::fixed_point _throw_pos;
        bn::fixed_point _throw_origin;
        bn::fixed_point _throw_velocity;
        int _throw_tick = -1;
        int _throw_age = 0;
        int _throw_cd = 0;
        int _throw_x = 0;
        int _throw_y = -1;
        int _throw_id = 0;
        int _throw_aim_facing = 0;   // screen angle the hero faced when R was pressed
        bool _throw_returning = false;
        struct bow_arrow
        {
            bn::sprite_ptr sprite;
            bn::fixed_point pos,velocity;
            int volley,life,lift;
            bool half;
        };
        bn::vector<bow_arrow,wren_art::arrow_capacity> _bow_arrows;
        bn::vector<bn::sprite_ptr,2> _bow_flashes;
        bn::fixed_point _bow_fx_origin;
        int _bow_volley=0,_bow_fx_age=-1,_bow_fx_dir=4;
        bool _bow_fx_fan=false;
        bn::optional<bn::sprite_ptr> _tor_axe;
        bn::vector<bn::sprite_ptr,max_extra_projectiles> _tor_extras;
        bn::array<bn::optional<bn::sprite_ptr>,3> _tor_trails;
        bn::vector<bn::sprite_ptr,2> _tor_fx;
        bn::fixed_point _tor_origin;
        int _tor_direction=4,_tor_extension=0,_tor_rest=0;
        bool _tor_late=false,_tor_paused=false;
        int _invuln = 0;
        int _fall_tick = -1;     // frames into a pit fall, -1 when on the ground
        int _hit_flash = 0;
        int _shake = 0;
        int _quake = 0;          // frames left of a heavy landing's up-and-down jolt
        int _run_embers = 0;
        int _boss_bucket = -1;
        int _biome_idx = 0;
        int _shape_idx = 0;

        void load_room_layout(room_shape shape, unsigned seed, bool boss_room = false)
        {
            clear_tor();
            clear_bow();
            kill_streak = kill_streak_t();
            _streak_sprites.clear();
            cancel_combo();
            combo_probe = combo_probe_t();
            _shape_idx = int(shape) % int(room_shape::count);
            _shapes_seen[_shape_idx] = true;
            _last_shape = _shape_idx;
            _biome_idx = procedural_room::biome_for_shape(shape);
            _room.generate(shape, _biome_idx, seed, _camera);
            spawn_props_for_biome(_biome_idx);
            // Gates and room prize stay hidden during combat; they drop in near
            // the player in the safest accessible area once the room is cleared!
            _doors.clear();
            _chest.reset();
            _loot.clear();
            for(gear_item& g : _ground_gear) g = gear_item();
            for(card_id& c : _ground_cards) c = card_id();
            (void) boss_room;
        }

        // Evaluate concentric rings around `center` and return the safest, most
        // open walkable floor position that avoids walls, props, and `avoid`.
        bn::fixed_point find_safe_drop_spot(const bn::fixed_point& center, int min_r, int max_r,
                                            const bn::fixed_point* avoid, int avoid_n,
                                            const bn::fixed_point& fallback, int solid_clear = 20) const
        {
            static constexpr int radii[5] = { 38, 54, 70, 88, 108 };
            static constexpr int dir_x[16] = {
                0, -1,  1, -2,  2, -3,  3, -4,  4, -3,  3, -2,  2, -1,  1,  0
            };
            static constexpr int dir_y[16] = {
               -4, -4, -4, -3, -3, -2, -2,  0,  0,  2,  2,  3,  3,  4,  4,  4
            };
            static constexpr int halo_dx[8] = { 1, -1, 0, 0, 1, -1, 1, -1 };
            static constexpr int halo_dy[8] = { 0, 0, 1, -1, 1, 1, -1, -1 };

            bool found = false;
            bn::fixed_point best = fallback;
            int best_score = -1000000;

            for(int ri = 0; ri < 5; ++ri)
            {
                int r = radii[ri];
                if(r < min_r || r > max_r)
                {
                    continue;
                }
                for(int di = 0; di < 16; ++di)
                {
                    bn::fixed_point cand(center.x() + bn::fixed(dir_x[di] * r) / 4,
                                         center.y() + bn::fixed(dir_y[di] * r) / 4);
                    if(! _room.can_stand(cand, false))
                    {
                        continue;
                    }
                    bn::fixed_point pushed = _room.push_out_of_solids(cand, solid_clear, false);
                    if(dist2(pushed, cand) > bn::fixed(4))
                    {
                        continue;
                    }
                    bool too_close = false;
                    for(int a = 0; a < avoid_n; ++a)
                    {
                        if(dist2(cand, avoid[a]) < bn::fixed(58 * 58))
                        {
                            too_close = true;
                            break;
                        }
                    }
                    if(too_close)
                    {
                        continue;
                    }

                    int safe_inner = 0;
                    int safe_outer = 0;
                    for(int h = 0; h < 8; ++h)
                    {
                        bn::fixed_point p1(cand.x() + halo_dx[h] * 12, cand.y() + halo_dy[h] * 12);
                        bn::fixed_point p2(cand.x() + halo_dx[h] * 22, cand.y() + halo_dy[h] * 22);
                        if(_room.can_stand(p1, false))
                        {
                            ++safe_inner;
                        }
                        if(_room.can_stand(p2, false))
                        {
                            ++safe_outer;
                        }
                    }
                    if(safe_inner < 6)
                    {
                        continue;
                    }

                    int score = safe_inner * 40 + safe_outer * 18 - r;
                    if(dir_y[di] < 0)
                    {
                        score += 12;
                    }
                    if(! found || score > best_score)
                    {
                        found = true;
                        best_score = score;
                        best = cand;
                    }
                }
                if(found && best_score >= 8 * 40 + 6 * 18 - r)
                {
                    return best;
                }
            }
            return found ? best : fallback;
        }

        room_prize_kind roll_prize_kind()
        {
            // Most commonly a treasure chest (~55%), with varied alternate prizes
            // so each cleared level feels fresh!
            int roll = _rng.get_int(100);
            int hurt_bonus = (_hp < _max_hp) ? 10 : 0;
            if(roll < 55 - hurt_bonus / 2)
            {
                return room_prize_kind::chest;
            }
            if(roll < 73 - hurt_bonus / 2)
            {
                return room_prize_kind::card_cache;
            }
            if(roll < 88 - hurt_bonus)
            {
                return room_prize_kind::relic_shrine;
            }
            return room_prize_kind::hearth_fountain;
        }

        void drop_prize_at(const bn::fixed_point& cp, room_prize_kind kind)
        {
            _chest.reset();
            uint8_t sub_frame = 0;
            bn::optional<bn::sprite_ptr> spr_opt;
            if(kind == room_prize_kind::card_cache)
            {
                sub_frame = uint8_t(_rng.get_int(0, 3));
                spr_opt = bn::sprite_items::card.create_sprite_optional(project(cp, 102), sub_frame);
            }
            else if(kind == room_prize_kind::relic_shrine)
            {
                static constexpr uint8_t relic_frames[4] = { 0, 1, 3, 5 };
                sub_frame = relic_frames[_rng.get_int(0, 4)];
                spr_opt = bn::sprite_items::relics.create_sprite_optional(project(cp, 102), sub_frame);
            }
            else if(kind == room_prize_kind::hearth_fountain)
            {
                sub_frame = (_hp < _max_hp) ? 0 : 1; // 0 = Vitality Heart, 1 = Ember Cache
                spr_opt = (sub_frame == 0)
                    ? bn::sprite_items::heart.create_sprite_optional(project(cp, 102), 0)
                    : bn::sprite_items::ember.create_sprite_optional(project(cp, 102), 0);
            }
            else
            {
                spr_opt = bn::sprite_items::chest.create_sprite_optional(project(cp, 99), 1);
            }
            if(! spr_opt)
            {
                kind = room_prize_kind::chest;
                spr_opt = bn::sprite_items::chest.create_sprite_optional(project(cp, 99), 1);
                if(! spr_opt)
                {
                    return;
                }
            }
            bn::sprite_ptr spr = bn::move(*spr_opt);
            bn::sprite_ptr sh = bn::sprite_items::shadow.create_sprite(project(cp, 2));
            spr.set_camera(_camera);
            sh.set_camera(_camera);
            spr.set_z_order(depth_z(cp));
            sh.set_z_order(1000);
            sh.set_blending_enabled(true);
            sh.set_scale(bn::fixed(0.45));
            _chest.emplace(room_chest{
                bn::move(spr), bn::move(sh), cp, 1, kind, bn::fixed(92), bn::fixed(0), false, sub_frame
            });
        }

        void spawn_loot_arc(const bn::fixed_point& origin, loot_kind kind, uint8_t relic_id, bn::fixed angle, bn::fixed speed, bn::fixed vz0)
        {
            if(_loot.full())
            {
                return;
            }
            bn::fixed_point vel = from_angle(angle, speed);
            bn::sprite_ptr spr =
                kind == loot_kind::relic ? bn::sprite_items::relics.create_sprite(project(origin, 14), relic_id) :
                kind == loot_kind::gear ? bn::sprite_items::relics.create_sprite(project(origin, 14),
                                                                             gear_icon_frame(_ground_gear[relic_id].slot)) :
                kind == loot_kind::card ? bn::sprite_items::card.create_sprite(project(origin, 14), _ground_cards[relic_id].tier) :
                kind == loot_kind::heart ? bn::sprite_items::heart.create_sprite(project(origin, 14), 0) :
                                           bn::sprite_items::ember.create_sprite(project(origin, 14), 0);
            bn::sprite_ptr sh = bn::sprite_items::shadow.create_sprite(project(origin));
            spr.set_camera(_camera);
            sh.set_camera(_camera);
            spr.set_z_order(depth_z(origin) - 2);
            sh.set_z_order(1000);
            sh.set_blending_enabled(true);
            sh.set_scale(bn::fixed(0.55));
            _loot.push_back(loot_drop{
                bn::move(spr), bn::move(sh), origin, vel, bn::fixed(10), vz0, kind, relic_id, 0
            });
        }

        void open_chest()
        {
            if(! _chest || _chest->state != 1 || ! _chest->landed)
            {
                return;
            }
            _chest->state = 2;
            _fx.spawn(fx_kind::burst, _chest->pos, false, 4);
            bn::sound_items::sfx_select.play_optional(0.8, 1.25, 0);
            _shake = bn::max(_shake, 6);

            bn::fixed base_ang = bn::fixed(_rng.get_int(0, 360));
            bn::fixed to_hero = angle_between(_chest->pos, _pos);

            if(_chest->kind == room_prize_kind::chest)
            {
                set_frame(_chest->sprite, bn::sprite_items::chest, 2);
                // Classic loot fountain: 5 bouncing Embers + 1 Health Heart + 25% Card
                for(int i = 0; i < 5; ++i)
                {
                    bn::fixed a = base_ang + bn::fixed(i * 68 + _rng.get_int(-14, 15));
                    spawn_loot_arc(_chest->pos, loot_kind::ember, 0, a, bn::fixed(1.25) + bn::fixed(_rng.get_int(0, 6)) / 10, bn::fixed(2.2));
                }
                spawn_loot_arc(_chest->pos, loot_kind::heart, 0, base_ang + 34, bn::fixed(1.15), bn::fixed(2.7));
                if(_gear_rng.get_int(100) < 25)
                {
                    drop_card(_chest->pos, to_hero);
                }
            }
            else if(_chest->kind == room_prize_kind::card_cache)
            {
                _chest->sprite.set_visible(false);
                _chest->shadow.set_visible(false);
                // Guaranteed Arcana Card + 3 bonus Embers!
                for(int i = 0; i < 3; ++i)
                {
                    bn::fixed a = base_ang + bn::fixed(i * 120);
                    spawn_loot_arc(_chest->pos, loot_kind::ember, 0, a, bn::fixed(1.1), bn::fixed(2.2));
                }
                drop_card(_chest->pos, to_hero);
            }
            else if(_chest->kind == room_prize_kind::relic_shrine)
            {
                _chest->sprite.set_visible(false);
                _chest->shadow.set_visible(false);
                // Guaranteed Relic / Gear piece + 3 bonus Embers!
                for(int i = 0; i < 3; ++i)
                {
                    bn::fixed a = base_ang + bn::fixed(i * 120);
                    spawn_loot_arc(_chest->pos, loot_kind::ember, 0, a, bn::fixed(1.15), bn::fixed(2.3));
                }
                if(_rng.get_int(100) < 55)
                {
                    gear_item g = roll_gear(_gear_rng, roll_gear_rarity(_gear_rng, true));
                    drop_gear(_chest->pos, g, to_hero);
                }
                else
                {
                    uint8_t rid = uint8_t(_rng.get_int(0, 5));
                    spawn_loot_arc(_chest->pos, loot_kind::relic, rid, to_hero, bn::fixed(0.85), bn::fixed(3.0));
                }
            }
            else
            {
                _chest->sprite.set_visible(false);
                _chest->shadow.set_visible(false);
                if(_chest->sub_frame == 0)
                {
                    // Vitality Fountain: 2 bouncing Health Hearts + 4 Embers
                    spawn_loot_arc(_chest->pos, loot_kind::heart, 0, to_hero - 24, bn::fixed(0.95), bn::fixed(2.8));
                    spawn_loot_arc(_chest->pos, loot_kind::heart, 0, to_hero + 24, bn::fixed(0.95), bn::fixed(2.8));
                    for(int i = 0; i < 4; ++i)
                    {
                        bn::fixed a = base_ang + bn::fixed(i * 90);
                        spawn_loot_arc(_chest->pos, loot_kind::ember, 0, a, bn::fixed(1.2), bn::fixed(2.2));
                    }
                }
                else
                {
                    // Ember Cache Jackpot: 8 bouncing Embers + 1 Gem!
                    for(int i = 0; i < 8; ++i)
                    {
                        bn::fixed a = base_ang + bn::fixed(i * 45 + _rng.get_int(-10, 11));
                        spawn_loot_arc(_chest->pos, loot_kind::ember, 0, a, bn::fixed(1.15) + bn::fixed(_rng.get_int(0, 7)) / 10, bn::fixed(2.4));
                    }
                    find_gems(1);
                }
            }
        }

        // ----------------------------------------------------------------- gear

        static int gear_icon_frame(gear_slot slot)
        {
            // Frames of the relics sheet: sword, cloak, amulet, ring.
            switch(slot)
            {
            case gear_slot::armour: return 5;
            case gear_slot::charm: return 3;
            case gear_slot::ring: return 1;
            default: return 0;
            }
        }

        void drop_gear(const bn::fixed_point& at, const gear_item& item, bn::fixed angle, bn::fixed speed = bn::fixed(0.75))
        {
            for(int i = 0; i < 6; ++i)
            {
                if(! _ground_gear[i].valid())
                {
                    _ground_gear[i] = item;
                    spawn_loot_arc(at, loot_kind::gear, uint8_t(i), angle, speed, bn::fixed(3.3));
                    ++gear_probe.drops;
                    return;
                }
            }
        }

        // ---------------------------------------------------------------- cards

        // Rolls a card for this room and arcs it out of `at`.
        bool drop_card(const bn::fixed_point& at, bn::fixed angle, int at_least = 0)
        {
            if(_loot.full())
            {
                return false;
            }
            for(int i = 0; i < 6; ++i)
            {
                if(! _ground_cards[i].valid())
                {
                    card_id card = roll_card(_gear_rng, depth_of_room(_current_room_num), _hand, at_least);
                    if(! card.valid())
                    {
                        return false;
                    }
                    if(! bn::sprite_palette_ptr::find(bn::sprite_items::card.palette_item()) &&
                       bn::sprite_palettes::available_colors_count() < 32)
                    {
                        // No palette to spare for a card on the ground: it
                        // goes straight into the collection instead.
                        keep_card(card);
                        return true;
                    }
                    _ground_cards[i] = card;
                    spawn_loot_arc(at, loot_kind::card, uint8_t(i), angle, bn::fixed(0.75), bn::fixed(3.3));
                    ++card_probe.dropped_run;
                    return true;
                }
            }
            return false;
        }

        // Into the collection (saved now, kept even if the run ends badly).
        void keep_card(card_id card)
        {
            add_card(card);
            if(! _found_cards.full())
            {
                _found_cards.push_back(card);
            }
        }

        // Picked up: the card flips over above the hero, with its tier's
        // flash. Rarer tiers get a short pause and a bigger sound.
        void collect_card(card_id card)
        {
            keep_card(card);
            card_reveal_probe = card_reveal_probe_t();
            _card_face.reset();
            _card_icon.reset();
            _card_text.clear();
            _card_show = 0;
            _banner.clear();     // the card's own lines take the banner's place
            _toast_timer = 0;

            // Only with room to spare: the card is kept either way.
            if(bn::sprites::available_items_count() >= 24 &&
               bn::sprite_tiles::available_tiles_count() >= 160 &&
               bn::sprite_palettes::available_colors_count() >= 32)
            {
                _card_flip_tier = card.tier;
                _card_face = bn::sprite_items::card_back.create_sprite_optional(0, -44, card.tier);
                _card_icon = bn::sprite_items::card_icons.create_sprite_optional(0, -45, card.kind);
                if(_card_face && _card_icon)
                {
                    for(bn::sprite_ptr* s : { &*_card_face, &*_card_icon })
                    {
                        s->set_bg_priority(0);
                        s->set_horizontal_scale(bn::fixed(1));
                    }
                    _card_face->set_z_order(-1001);
                    _card_icon->set_z_order(-1002);
                    _card_icon->set_visible(false);
                    _text.set_center_alignment();
                    _text.generate(0, -16, card_title(card), _card_text);
                    bn::string<48> line = card_effect(card);
                    line += "  ";
                    line += card_progress(card);
                    _text.generate(0, -2, line, _card_text);
                    for(bn::sprite_ptr& s : _card_text)
                    {
                        s.set_bg_priority(0);
                        s.set_visible(false);
                    }
                    _card_show = card_art::show_ticks;
                    card_reveal_probe.age = 0;
                    card_reveal_probe.side = 1;
                    card_reveal_probe.scale_x100 = 100;
                    card_reveal_probe.tier = card.tier;
                }
                else
                {
                    _card_face.reset();
                    _card_icon.reset();
                }
            }

            bn::sound_items::sfx_select.play_optional(bn::fixed(0.55) + bn::fixed(card.tier) / 10, bn::fixed(1) + bn::fixed(card.tier) / 8, 0);
            if(card.tier >= 2)
            {
                hit_pause(6 + card.tier * 2);
                _shake = bn::max(_shake, 3 + card.tier);
                bn::sound_items::sfx_ember.play_optional(0.8, 0.8, 0);
            }
        }

        void update_card_show()
        {
            if(_card_show <= 0)
            {
                card_reveal_probe = card_reveal_probe_t();
                return;
            }
            --_card_show;
            int age = card_art::show_ticks - _card_show;
            // Hold the rarity back briefly, turn edge-on, then reveal the art.
            bn::fixed scale = age < card_art::back_hold_ticks ? bn::fixed(1) : age < card_art::reveal_tick ?
                    bn::max(bn::fixed(0.08), bn::fixed(card_art::reveal_tick - age) / card_art::turn_half_ticks) :
                    age < card_art::opened_tick ? bn::max(bn::fixed(0.08), bn::fixed(age - card_art::reveal_tick) / card_art::turn_half_ticks) : bn::fixed(1);
            if(age == card_art::reveal_tick && _card_face)
            {
                if(_card_icon) _card_icon->set_visible(true);
                for(bn::sprite_ptr& s : _card_text) s.set_visible(true);
            }
            for(bn::optional<bn::sprite_ptr>* s : { &_card_face, &_card_icon })
            {
                if(*s)
                {
                    (*s)->set_horizontal_scale(scale);
                }
            }
            if(_card_face)
            {
                bool back = age < card_art::reveal_tick;
                const auto& tiles = back ? bn::sprite_items::card_back.tiles_item() : bn::sprite_items::card_face.tiles_item();
                int frame = card_art::frame(_card_flip_tier, back ? age : age - card_art::reveal_tick);
                set_card_frame(*_card_face, tiles, frame);
                card_reveal_probe.frame = frame;
                card_reveal_probe.tiles_id = _card_face->tiles().id();
                card_reveal_probe.tiles_count = _card_face->tiles().tiles_count();
            }
            card_reveal_probe.age = age;
            card_reveal_probe.side = age < card_art::reveal_tick ? 1 : 2;
            card_reveal_probe.icon_visible = _card_icon && _card_icon->visible();
            card_reveal_probe.scale_x100 = (scale * 100).round_integer();
            if(_card_show == 0)
            {
                card_reveal_probe = card_reveal_probe_t();
                _card_face.reset();
                _card_icon.reset();
                _card_text.clear();
            }
        }

        // Hero damage with gear: +% damage rounds up by chance (so +10% on 1
        // damage is a 10% chance of 2), then a critical hit doubles it.
        // An extra projectile does half damage, at least 1.
        int hero_hit(int base, int bonus_pct, bool half = false)
        {
            _last_hit_critical = false;
            int damage = base;

            if(bonus_pct > 0 || half)
            {
                int total = bn::max(base * (100 + bonus_pct) / (half ? 2 : 1), 100);
                damage = total / 100;
                if(_gear_rng.get_int(100) < total % 100)
                {
                    ++damage;
                }
            }

            int crit = _gear[gear_stat::crit];

            if(crit > 0 && _gear_rng.get_int(100) < crit)
            {
                damage *= 2;
                ++gear_probe.crits;
                _last_hit_critical = true;
            }

            _last_hit_damage = damage;
            return damage;
        }

        // Damage from a projectile power-up (knives, bombs, boomerangs,
        // birds): the projectile bonus, rounded up by chance, no criticals.
        int shot_hit(int base, bool half = false)
        {
            int bonus_pct = _gear[gear_stat::knife];
            if(bonus_pct <= 0 && ! half) return base;
            int total = bn::max(base * (100 + bonus_pct) / (half ? 2 : 1), 100);
            return total / 100 + (_gear_rng.get_int(100) < total % 100 ? 1 : 0);
        }

        // Whether extra projectile n of this attack hits e for the first time.
        static bool first_extra_hit(enemy& e, int attack, int n)
        {
            if(e.extra_attack != attack)
            {
                e.extra_attack = attack;
                e.extra_hits = 0;
            }
            if(e.extra_hits >> n & 1) return false;
            e.extra_hits |= 1 << n;
            return true;
        }

        static impact_material material_of(enemy_kind kind)
        {
            switch(kind)
            {
            case enemy_kind::hurler: return impact_material::stone;
            case enemy_kind::wraith: return impact_material::spirit;
            case enemy_kind::warden: return impact_material::metal;
            case enemy_kind::sir_scrape: return impact_material::metal;
            case enemy_kind::glob:
            case enemy_kind::brood_glob: return impact_material::slime;
            case enemy_kind::imp:
            case enemy_kind::bramble:
            case enemy_kind::mauler:
            case enemy_kind::thornhide:
            case enemy_kind::briarbill: return impact_material::soft;
            default: return impact_material::soft;
            }
        }

        void strike_feedback(enemy& e, impact_beat beat, int attack, int source = 0, bool pause = true)
        {
            // This consumes the crit result of the actual damage roll, never
            // another gameplay RNG draw. Existing hit gates remain authoritative.
            _impacts.submit({e.generation, attack, source, _save.active_hero,
                    material_of(e.kind), beat, e.pos, _avatar.palette(), e.sprite.palette(),
                    project(e.pos).x() < project(_pos).x(), e.hp <= 0, _last_hit_critical, _last_hit_damage});
            if(_last_hit_critical) hit_pause(4);
            else if(pause) hit_pause(e.hp <= 0 || (beat != impact_beat::normal && beat != impact_beat::ranged) ? 2 : 1);
            _shake = bn::max(_shake, 3);
            if(e.kind == enemy_kind::sir_scrape)
            {
                ++knight_probe.damage_hits;
                knight_probe.hurt_hero_mask |= 1 << _save.active_hero;
            }
        }

        static bool knight_armored(const enemy& e)
        {
            return e.kind == enemy_kind::sir_scrape && !knight_art::exposed(e.attack_tick);
        }

        bool block_knight(enemy& e, const bn::fixed_point& from, bool ranged = false)
        {
            if(!knight_armored(e)) return false;
            ++knight_probe.blocks;
            if(ranged) ++knight_probe.ranged_blocks;
            knight_probe.blocked_hero_mask |= 1 << _save.active_hero;
            // Record the collision before this helper; never roll damage/crit,
            // apply strike boons, hitstop, or restart its attack through armor.
            if(e.block_cooldown == 0)
            {
                e.block_cooldown = 6;
                e.block_jolt = 4;
                if(e.attack_tick < 0) e.knock = from_angle(angle_between(from,e.pos),bn::fixed(1.5));
                _fx.spawn(fx_kind::sparks,e.pos,false,1);
                bn::sound_items::sfx_hit.play_optional(0.3,1.8,0);
            }
            return true;
        }

        void show_enemy_frame(enemy& e, const bn::sprite_item& item, int frame)
        {
            if(e.shown_frame == frame) return;
            if(e.kind != enemy_kind::sir_scrape)
            {
                if(set_frame(e.sprite,item,frame)) e.shown_frame=frame;
                return;
            }
            bn::memory::copy(item.tiles_item().tiles_ref()[frame*64],64,knight_tile_buffers[e.knight_slot][0]);
            bn::sprite_tiles_ptr tiles=e.sprite.tiles();
            tiles.reload_tiles_ref();
            e.shown_frame=frame;
        }

        void add_embers(int amount)
        {
            int bonus = _gear[gear_stat::embers] + camp_ember_pct(_save);

            if(bonus > 0)
            {
                int total = amount * (100 + bonus);
                amount = total / 100 + (_gear_rng.get_int(100) < total % 100 ? 1 : 0);
            }

            _run_embers += amount;
        }

        void apply_gear()
        {
            _gear = gear_totals(_worn, gear_slot_count);
            for(int i = 0; i < int(gear_stat::count); ++i)
            {
                _gear.values[i] += _cards.gear.values[i];
            }
            int hp = _gear[gear_stat::max_hp] * 15;
            int delta = hp - _gear_hp;
            _gear_hp = hp;
            _max_hp += delta;
            if(delta > 0)
            {
                _hp += delta;
            }
            _hp = bn::clamp(_hp, 1, _max_hp);

            for(int i = 0; i < gear_slot_count; ++i)
            {
                gear_probe.equipped[i] = _worn[i].valid() ? int(_worn[i].rarity) + 1 : 0;
            }
            for(int i = 0; i < int(gear_stat::count); ++i)
            {
                gear_probe.stats[i] = _gear.values[i];
            }
            refresh_hud();
        }

        // Walking over gear: compare with what's worn, A equips, B salvages.
        void gear_popup(const gear_item& item)
        {
            ++gear_probe.popups;
            dim_bg(0.5);
            const gear_item& worn = _worn[int(item.slot)];
            bn::sprite_ptr icon = bn::sprite_items::relics.create_sprite(0, -58, gear_icon_frame(item.slot));
            icon.set_bg_priority(1);
            icon.set_z_order(-1000);
            bn::vector<bn::sprite_ptr, 64> labels;
            _text.set_center_alignment();
            (void) _text.generate_optional(0, -40, gear_name(item), labels);

            for(int i = 0; i < item.affix_count; ++i)
            {
                (void) _text.generate_optional(0, -22 + i * 14, gear_affix_line(item.affixes[i], &worn), labels);
            }

            bn::string<48> worn_line = "Worn: ";
            worn_line += worn.valid() ? gear_name(worn) : bn::string<40>("nothing");
            (void) _text.generate_optional(0, 28, worn_line, labels);
            bn::string<48> keys = "A: Equip   B: Salvage +";
            keys += bn::to_string<4>(gear_salvage_embers(item));
            (void) _text.generate_optional(0, 50, keys, labels);

            for(int frame = 0;; ++frame)
            {
                icon.set_y(-58 - ((frame / 10) % 2));

                // A short wait, so a slash in progress doesn't pick for you.
                if(frame > 20 && bn::keypad::a_pressed())
                {
                    if(worn.valid())
                    {
                        add_embers(gear_salvage_embers(worn));
                        ++gear_probe.salvaged;
                    }
                    _worn[int(item.slot)] = item;
                    apply_gear();
                    bn::sound_items::sfx_select.play_optional(0.8, 1.3, 0);
                    break;
                }
                if(frame > 20 && bn::keypad::b_pressed())
                {
                    add_embers(gear_salvage_embers(item));
                    ++gear_probe.salvaged;
                    bn::sound_items::sfx_ember.play_optional(0.7);
                    break;
                }

                bn::core::update();
            }

            dim_bg(0);
            refresh_hud();
        }

        // START: the pause menu (dof_pause_menu.cpp). The canopy layer is an
        // empty placeholder, so the menu's windows borrow its background.
        pause_choice show_pause_menu()
        {
            _banner.clear();
            _toast_timer = 0;
            _card_face.reset();
            _card_icon.reset();
            _card_text.clear();
            _card_show = 0;
            _streak_sprites.clear();
            kill_streak.glyphs = 0;
            _hearts.clear();        // behind the windows: the menu has its own
            _ember_hud.clear();
            _level_hud.clear();
            _fx.clear();
            _impacts.clear();
            _canopy.reset();
            bn::core::update();     // hand back what was just freed

            pause_choice choice = pause_menu({ _hand, _found_cards, _book, _current_room_num, _hp, _max_hp,
                                               _run_embers, is_boss_room_num(_current_room_num) });
            create_canopy();
            refresh_hud();
            show_level_hud();
            rebuild_kill_streak();
            return choice;
        }

        void create_canopy()
        {
            _canopy = bn::regular_bg_items::canopy.create_bg(0, 0);
            _canopy->set_camera(_camera);
            _canopy->set_priority(2);
        }

        void apply_relic(uint8_t relic_id)
        {
            switch(relic_id)
            {
            case 0: ++_damage; break;
            case 1: _tuning.run_speed_x100 += 16; break;
            case 2:
                _max_hp = bn::min(999, _max_hp + 20);
                _hp = bn::min(_hp + 20, _max_hp);
                _hp_display = bn::max(_hp_display, _hp);
                break;
            case 3: ++_lightning_lvl; break;
            case 4:
                ++_knife_lvl;
                sync_knives();
                break;
            default: ++_flame_lvl; break;
            }
            refresh_hud();
            show_banner(relic_defs[relic_id % 6].toast);
            _toast_timer = 110;
        }

        void update_loot_and_chest()
        {
            update_card_show();

            if(_toast_timer > 0 && --_toast_timer == 0)
            {
                _banner.clear();
            }

            // Prize sky-drop physics + gentle bobbing once landed
            if(_chest && _chest->state == 1)
            {
                int base_lift = (_chest->kind == room_prize_kind::chest) ? 7 : 10;
                if(! _chest->landed)
                {
                    _chest->drop_vz += bn::fixed(0.42);
                    _chest->drop_z -= _chest->drop_vz;
                    if(_chest->drop_z <= 0)
                    {
                        _chest->drop_z = 0;
                        _chest->drop_vz = 0;
                        _chest->landed = true;
                        _chest->shadow.set_scale(_chest->kind == room_prize_kind::chest ? bn::fixed(1.1) : bn::fixed(0.75));
                        _fx.spawn(fx_kind::burst, _chest->pos, false, 3);
                        _fx.spawn(fx_kind::step_dust, _chest->pos, false, 2);
                        bn::sound_items::sfx_hit.play_optional(0.6, 0.85, 0);
                        _shake = bn::max(_shake, 4);
                    }
                    else
                    {
                        bn::fixed frac = bn::fixed(1) - (_chest->drop_z / 96);
                        _chest->shadow.set_scale(bn::clamp(bn::fixed(0.4) + frac * bn::fixed(0.65), bn::fixed(0.4), bn::fixed(1.1)));
                    }
                    _chest->sprite.set_position(project(_chest->pos, base_lift + _chest->drop_z.round_integer()));
                }
                else
                {
                    int bob = (_chest->kind == room_prize_kind::chest)
                        ? 0
                        : (((_walk_tick / 10) % 4 == 1) ? 1 : ((_walk_tick / 10) % 4 == 2) ? 2 : ((_walk_tick / 10) % 4 == 3) ? 1 : 0);
                    _chest->sprite.set_position(project(_chest->pos, base_lift + bob));

                    // Prize interaction: walk up & press A (or slash in update_slash) once landed!
                    // Don't steal A if the hero is standing closer to an exit gate.
                    bn::fixed pd2 = dist2(_pos, _chest->pos);
                    bool closer_to_door = false;
                    for(const exit_door& d : _doors)
                    {
                        if(d.open && d.landed && dist2(_pos, d.pos) < pd2)
                        {
                            closer_to_door = true;
                            break;
                        }
                    }
                    if(pd2 < 34 * 34 && ! closer_to_door)
                    {
                        if(_toast_timer == 0)
                        {
                            const char* prompt =
                                _chest->kind == room_prize_kind::chest ? "A: Open Chest" :
                                _chest->kind == room_prize_kind::card_cache ? "A: Claim Card" :
                                _chest->kind == room_prize_kind::relic_shrine ? "A: Claim Relic" :
                                (_chest->sub_frame == 0 ? "A: Claim Vitality" : "A: Claim Embers");
                            show_banner(prompt);
                        }
                        if(bn::keypad::a_pressed())
                        {
                            open_chest();
                        }
                    }
                }
            }

            // Diablo bouncy arc physics + pickup collection
            for(auto it = _loot.begin(); it != _loot.end();)
            {
                ++it->life;
                if(it->z > 0 || it->vz > 0)
                {
                    bn::fixed_point next = it->pos + it->vel;
                    if(_room.can_stand(next, false))
                    {
                        it->pos = _room.push_out_of_solids(next, 7, false);
                    }
                    else
                    {
                        it->vel = bn::fixed_point(-it->vel.x() / 2, -it->vel.y() / 2);
                    }
                    it->z += it->vz;
                    it->vz -= bn::fixed(0.18);
                    if(it->z <= 0)
                    {
                        it->z = 0;
                        if(it->vz < bn::fixed(-0.8))
                        {
                            it->vz = -it->vz * bn::fixed(0.42);
                            it->vel = bn::fixed_point(it->vel.x() * bn::fixed(0.55), it->vel.y() * bn::fixed(0.55));
                        }
                        else
                        {
                            it->vz = 0;
                            it->vel = bn::fixed_point();
                        }
                    }
                }
                else
                {
                    // Gentle magnetic pull on embers once settled
                    bn::fixed d2 = dist2(it->pos, _pos);
                    if(it->kind == loot_kind::ember && d2 < 46 * 46 && d2 > 4)
                    {
                        it->pos += from_angle(angle_between(it->pos, _pos), bn::fixed(2.2));
                    }
                }

                int bob = (it->z == 0 && it->kind != loot_kind::ember) ? (((it->life / 8) % 4 == 1) ? 1 : ((it->life / 8) % 4 == 2) ? 2 : 0) : 0;
                it->sprite.set_position(project(it->pos, 6 + it->z.round_integer() + bob));
                it->sprite.set_z_order(depth_z(it->pos) - 2);
                it->shadow.set_position(project(it->pos));

                if(it->life > 16 && dist2(it->pos, _pos) < 14 * 14)
                {
                    if(it->kind == loot_kind::ember)
                    {
                        add_embers(1);
                        bn::sound_items::sfx_ember.play_optional(0.45);
                        refresh_hud();
                    }
                    else if(it->kind == loot_kind::heart)
                    {
                        if(_hp < _max_hp)
                        {
                            int heal_pct = 35 + hero_sub_rank(_save, hero_sub_stat::vit_heal) * 8;
                            int heal = bn::max(20, _max_hp * heal_pct / 100);
                            _hp = bn::min(_hp + heal, _max_hp);
                            _hp_display = bn::max(_hp_display, _hp);
                            bn::string<24> msg("Potion +");
                            msg += bn::to_string<6>(heal);
                            msg += " HP";
                            show_banner(msg);
                            _toast_timer = 70;
                        }
                        else
                        {
                            _run_embers += 2;
                        }
                        bn::sound_items::sfx_ember.play_optional(0.65, 1.25, 0);
                        refresh_hud();
                    }
                    else if(it->kind == loot_kind::card)
                    {
                        card_id card = _ground_cards[it->relic_id];
                        _ground_cards[it->relic_id] = card_id();
                        it = _loot.erase(it);
                        collect_card(card);
                        continue;
                    }
                    else if(it->kind == loot_kind::gear)
                    {
                        gear_item item = _ground_gear[it->relic_id];
                        _ground_gear[it->relic_id] = gear_item();
                        it = _loot.erase(it);
                        gear_popup(item);
                        continue;
                    }
                    else
                    {
                        bn::sound_items::sfx_select.play_optional(0.75, 1.3, 0);
                        apply_relic(it->relic_id);
                    }
                    it = _loot.erase(it);
                }
                else
                {
                    ++it;
                }
            }
        }

        static const bn::sprite_item& door_item_for_biome(int biome_idx)
        {
            switch(biome_idx % 3)
            {
            case 1:  return bn::sprite_items::door_sandstone;
            case 2:  return bn::sprite_items::door_sanctum;
            default: return bn::sprite_items::door_forest;
            }
        }

        void drop_doors_and_prize(bool boss_room)
        {
            _doors.clear();
            _chest.reset();
            if(boss_room)
            {
                return;
            }

            // Track placed spots so the prize and both gates drop in clean,
            // non-overlapping safe areas right near the player!
            bn::fixed_point placed[3];
            int placed_n = 0;

            // 1) Drop the rolled Room Prize (most commonly a Treasure Chest!)
            bn::fixed_point prize_pos = find_safe_drop_spot(_pos, 34, 88, placed, placed_n, _room.chest_spot());
            placed[placed_n++] = prize_pos;
            room_prize_kind pkind = roll_prize_kind();
            drop_prize_at(prize_pos, pkind);

            // 2) Drop 2 Exit Gates in the safest accessible spots nearby!
            bn::fixed_point fallback_doors[2];
            bool fallback_flips[2] = { false, false };
            _room.fill_door_spots(fallback_doors, fallback_flips);

            int b = _biome_idx % 3;
            const bn::sprite_item& door_item = door_item_for_biome(b);

            reward_kind rewards[2];
            _book.roll_doors(_rng, _hp < _max_hp, rewards);
            if(is_lean_room(_current_room_num))
            {
                // An unhurt hero gets one Hearth boon a level, at its third room.
                rewards[0] = reward_kind::embers;
                rewards[1] = _hp < _max_hp ? reward_kind::heal :
                             step_of_room(_current_room_num) == 3 ? reward_kind::hearth : reward_kind::embers;
            }
            room_shape next_shapes[2] = { room_shape::forest_ravine, room_shape::forest_shrine };
            int next_r = _current_room_num + 1;
            if(is_boss_room_num(next_r))
            {
                // Final room of each World leads directly into that World's dedicated Boss Arena!
                room_shape bs = boss_shape_for_room(next_r);
                next_shapes[0] = bs;
                next_shapes[1] = bs;
            }
            else
            {
                // Any template in this World's look, or one of its built tile
                // stages, but nothing this run has already been through.
                level_biome biome = biome_for_room(next_r);
                static constexpr room_shape built[int(level_biome::count)] = {
                    room_shape::forest_causeway, room_shape::marsh_mist, room_shape::sandstone_chasm,
                    room_shape::cavern_gorge, room_shape::frost_span, room_shape::ember_causeway,
                };
                constexpr int n_layouts = int(level_layout::count);
                const int n_pool = n_layouts + (biome == level_biome::forest ? 2 : 1);
                // The stride shares no factor with 9 or 10, so it reaches the whole pool.
                static_assert(n_layouts == 8);
                static constexpr int strides[3] = { 1, 7, 13 };
                int start = _rng.get_int(n_pool), stride = strides[_rng.get_int(3)];
                int out_i = 0;
                for(int step = 0; step < n_pool && out_i < 2; ++step)
                {
                    int pick = (start + step * stride) % n_pool;
                    room_shape cand = pick < n_layouts  ? generated_shape(biome, level_layout(pick)) :
                                      pick == n_layouts ? built[int(biome)] : room_shape::forest_brook;
                    if(! _shapes_seen[int(cand)])
                    {
                        next_shapes[out_i++] = cand;
                    }
                }
            }

            for(int i = 0; i < 2; ++i)
            {
                bn::fixed_point dpos = find_safe_drop_spot(_pos, 52, 112, placed, placed_n, fallback_doors[i], 26);
                placed[placed_n++] = dpos;
                bool hflip = (dpos.x() > _pos.x());
                bn::fixed start_z = bn::fixed(108 + i * 16);

                bn::sprite_ptr spr = door_item.create_sprite(project(dpos, 24 + start_z.round_integer()), 1);
                spr.set_horizontal_flip(hflip);
                spr.set_camera(_camera);
                spr.set_z_order(depth_z(dpos) + 2);

                bn::optional<bn::sprite_ptr> dsh = bn::sprite_items::shadow.create_sprite_optional(project(dpos, 2));
                if(dsh)
                {
                    dsh->set_camera(_camera);
                    dsh->set_z_order(1000);
                    dsh->set_blending_enabled(true);
                    dsh->set_scale(bn::fixed(0.5));
                }

                bn::fixed_point icon_pos = project(dpos, 46 + start_z.round_integer());
                bn::optional<bn::sprite_ptr> icon;
                if(rewards[i] == reward_kind::cinder || rewards[i] == reward_kind::spark || rewards[i] == reward_kind::stoke)
                {
                    int frame = rewards[i] == reward_kind::cinder ? 0 : rewards[i] == reward_kind::spark ? 1 : 3;
                    icon = bn::sprite_items::flame_icons.create_sprite_optional(icon_pos, frame);
                }
                else if(rewards[i] == reward_kind::hearth)
                {
                    icon = bn::sprite_items::boons.create_sprite_optional(icon_pos, 0);
                }
                else if(rewards[i] == reward_kind::heal)
                {
                    icon = bn::sprite_items::heart.create_sprite_optional(icon_pos, 0);
                }
                else
                {
                    icon = bn::sprite_items::ember.create_sprite_optional(icon_pos, 0);
                }
                if(icon)
                {
                    icon->set_camera(_camera);
                    icon->set_z_order(depth_z(dpos) - 4);
                    icon->set_visible(false);
                }

                bn::optional<bn::sprite_ptr> arrow = bn::sprite_items::door_arrow.create_sprite_optional(0, 0);
                if(arrow)
                {
                    arrow->set_bg_priority(1);
                    arrow->set_z_order(-10);
                    arrow->set_visible(false);
                }

                _doors.push_back(exit_door{
                    bn::move(spr), bn::move(dsh), bn::move(icon), bn::move(arrow),
                    dpos, rewards[i], next_shapes[i], true, start_z, bn::fixed(0), false
                });
            }
            bn::sound_items::sfx_select.play_optional(0.7, 1.15, 0);

            const char* clear_msg =
                pkind == room_prize_kind::chest ? "Chest & Gates Dropped!" :
                pkind == room_prize_kind::card_cache ? "Arcana & Gates Dropped!" :
                pkind == room_prize_kind::relic_shrine ? "Relic & Gates Dropped!" :
                (_hp < _max_hp ? "Fountain & Gates Dropped!" : "Ember Cache & Gates!");
            show_banner(clear_msg);
        }

        void spawn_props_for_biome(int biome_idx)
        {
            _props.clear();
            _room.clear_solids();
            _giant_tree_parts.clear();
            const bool is_causeway = (_room.current_shape() == room_shape::forest_causeway ||
                                      _room.current_shape() == room_shape::sandstone_chasm ||
                                      _room.current_shape() == room_shape::ember_causeway ||
                                      _room.current_shape() == room_shape::cavern_gorge ||
                                      _room.current_shape() == room_shape::marsh_mist ||
                                      _room.current_shape() == room_shape::frost_span);
            const level_biome act = level_biome_of(_room.current_shape());
            const bool is_cavern_room = act == level_biome::cavern;
            const bool is_marsh_room = act == level_biome::marsh;
            const bool is_frost_room = act == level_biome::frost;
            const bn::sprite_item& obs_item =
                is_cavern_room       ? bn::sprite_items::prop_stalagmite :
                is_marsh_room        ? bn::sprite_items::prop_cypress :
                is_frost_room        ? bn::sprite_items::prop_icespire :
                (biome_idx % 3) == 2 ? bn::sprite_items::prop_monolith :
                is_causeway          ? bn::sprite_items::prop_pillar :
                (biome_idx % 3) == 1 ? bn::sprite_items::prop_pillar :
                                       bn::sprite_items::prop_tree;
            constexpr int obs_lift = 28;  // 64x64 obstacle anchored on row 60

            bn::fixed_point spots[8];
            unsigned prop_seed = unsigned(_rng.get_int(0, 65535));
            int n = _room.fill_prop_spots(spots, 8, prop_seed);

            // Sprite memory (1024 tiles) is paid per kind of prop, not per prop,
            // and the giant oak (256 tiles) and the colossal redwoods (160) don't
            // both fit beside a fight (scripts/tests/test_sprite_memory_rom.mjs).
            // So each forest room has one landmark kind, picked from its seed,
            // among broadleaf oaks.
            const bool giant_room = (prop_seed & 8) != 0;

            for(int i = 0; i < n; ++i)
            {
                const bn::fixed_point& p = spots[i];
                // Forest rooms mix a landmark (a Giant Canopy Oak, or Colossal 192px
                // Redwoods) with Classic Broadleaf Oaks.
                bool is_forest = (! is_causeway) && (! is_marsh_room) && (! is_frost_room) && ((biome_idx % 3) == 0);
                bool is_giant_tree = is_forest && giant_room && (i == 0);
                bool is_redwood = is_forest && ! giant_room && (i == 0 || i == 1 || i == 3);
                bool is_brazier = (! is_causeway) && (i >= 6) && ((biome_idx % 3) != 0);

                if(is_giant_tree)
                {
                    bn::fixed_point base = project(p, 0);
                    int z = depth_z(p);
                    // Bottom-left quadrant stored in arena_prop; other 3 quadrants in _giant_tree_parts
                    bn::sprite_ptr bl = bn::sprite_items::prop_giant_tree.create_sprite(base.x() - 32, base.y() - 28, 2);
                    bl.set_camera(_camera);
                    bl.set_z_order(z);

                    int8_t part_off = int8_t(_giant_tree_parts.size());
                    static constexpr int q_dx[3] = { -32, 32, 32 };
                    static constexpr int q_dy[3] = { -92, -92, -28 };
                    static constexpr int q_fr[3] = { 0, 1, 3 };
                    for(int q = 0; q < 3 && ! _giant_tree_parts.full(); ++q)
                    {
                        bn::sprite_ptr part = bn::sprite_items::prop_giant_tree.create_sprite(
                            base.x() + q_dx[q], base.y() + q_dy[q], q_fr[q]);
                        part.set_camera(_camera);
                        part.set_z_order(z);
                        _giant_tree_parts.push_back(bn::move(part));
                    }

                    bn::sprite_ptr sh = bn::sprite_items::shadow.create_sprite(project(p, 2));
                    sh.set_camera(_camera);
                    sh.set_z_order(1000);
                    sh.set_blending_enabled(true);
                    sh.set_scale(bn::fixed(1.65));
                    _props.push_back(arena_prop{ bn::move(bl), bn::move(sh), p, false, part_off, 3 });
                    _room.add_solid(p, prop_radius, false);
                    continue;
                }

                const bn::sprite_item& cur_item = is_redwood ? bn::sprite_items::prop_redwood : obs_item;
                const bool is_tall_3part = (! is_brazier) &&
                    (&cur_item == &bn::sprite_items::prop_redwood ||
                     &cur_item == &bn::sprite_items::prop_pillar ||
                     &cur_item == &bn::sprite_items::prop_stalagmite ||
                     &cur_item == &bn::sprite_items::prop_cypress ||
                     &cur_item == &bn::sprite_items::prop_icespire);
                bn::sprite_ptr spr = is_brazier
                    ? bn::sprite_items::props.create_sprite(project(p, prop_lift), 0)
                    : cur_item.create_sprite(project(p, obs_lift), 0);
                bn::sprite_ptr sh = bn::sprite_items::shadow.create_sprite(project(p, is_brazier ? 0 : 4));
                spr.set_camera(_camera);
                sh.set_camera(_camera);
                int z = depth_z(p);
                spr.set_z_order(z);
                sh.set_z_order(1000);
                sh.set_blending_enabled(true);
                int8_t tall_off = -1;
                uint8_t tall_parts = 0;
                const bool endless = (&cur_item == &bn::sprite_items::prop_stalagmite ||
                                      &cur_item == &bn::sprite_items::prop_icespire);
                const int uppers = endless ? endless_column_middles + 1 : 2;
                if(is_tall_3part && _giant_tree_parts.size() + uppers <= _giant_tree_parts.max_size())
                {
                    // Stack middle & upper 64x64 sections directly on top (192px colossal towering scale!)
                    tall_off = int8_t(_giant_tree_parts.size());
                    // The middle of the stack is a narrow trunk: a 32px copy of frame 1
                    // (scripts/build_prop_trim.py) saves 32 sprite tiles.
                    const bool has_trim_trunk = (&cur_item == &bn::sprite_items::prop_redwood ||
                                                 &cur_item == &bn::sprite_items::prop_pillar);
                    const bn::sprite_item& trunk_item = is_redwood
                        ? bn::sprite_items::prop_redwood_trunk : bn::sprite_items::prop_pillar_trunk;
                    for(int part_idx = 1; part_idx <= uppers; ++part_idx)
                    {
                        bn::sprite_ptr seg = (part_idx == 1 && has_trim_trunk)
                            ? trunk_item.create_sprite(project(p, obs_lift + 64), 0)
                            : cur_item.create_sprite(project(p, obs_lift + part_idx * 64), part_idx == uppers ? 2 : 1);
                        seg.set_camera(_camera);
                        seg.set_z_order(z);
                        _giant_tree_parts.push_back(bn::move(seg));
                    }
                    tall_parts = uint8_t(uppers);
                }
                uint8_t pillar_hp = is_causeway ? 3 : 0;
                _props.push_back(arena_prop{ bn::move(spr), bn::move(sh), p, is_brazier, tall_off, tall_parts, pillar_hp, 0, false, false });
                _room.add_solid(p, prop_radius, false);
            }

            if(is_causeway)
            {
                // Spawn Breakable Timber Barricade blocking the North Shortcut Bridge (2 HP)
                bn::fixed_point bpos = _room.barricade_spot();
                if(! _props.full())
                {
                    const bool is_cavern = (_room.current_shape() == room_shape::cavern_gorge);
                    const bool is_marsh = (_room.current_shape() == room_shape::marsh_mist);
                    const bool is_frost = (_room.current_shape() == room_shape::frost_span);
                    bn::sprite_ptr bspr = is_cavern
                        ? bn::sprite_items::destructible_crystal.create_sprite(project(bpos, 13), 0)
                        : is_marsh
                        ? bn::sprite_items::destructible_spore.create_sprite(project(bpos, 13), 0)
                        : is_frost
                        ? bn::sprite_items::destructible_frost.create_sprite(project(bpos, 13), 0)
                        : bn::sprite_items::destructibles.create_sprite(project(bpos, 13), 0);
                    bn::sprite_ptr bsh = bn::sprite_items::shadow.create_sprite(project(bpos, 2));
                    bspr.set_camera(_camera);
                    bsh.set_camera(_camera);
                    bspr.set_z_order(depth_z(bpos));
                    bsh.set_z_order(1000);
                    bsh.set_blending_enabled(true);
                    bspr.set_scale(bn::fixed(1.25));
                    _props.push_back(arena_prop{ bn::move(bspr), bn::move(bsh), bpos, false, -1, 0, 2, 0, false, false });
                    _room.add_solid(bpos, 14, false);
                }
                // Spawn Glowing Rune Switch overlooking the submerged Sunken Causeway!
                bn::fixed_point rpos = _room.rune_switch_spot();
                if(! _props.full())
                {
                    bn::sprite_ptr rspr = bn::sprite_items::props.create_sprite(project(rpos, prop_lift), 0);
                    bn::sprite_ptr rsh = bn::sprite_items::shadow.create_sprite(project(rpos, 0));
                    rspr.set_camera(_camera);
                    rsh.set_camera(_camera);
                    rspr.set_z_order(depth_z(rpos));
                    rsh.set_z_order(1000);
                    rsh.set_blending_enabled(true);
                    _props.push_back(arena_prop{ bn::move(rspr), bn::move(rsh), rpos, true, -1, 0, 0, 0, true, false });
                    _room.add_solid(rpos, 10, false);
                }
            }

            // Spawn smashable biome destructibles (barrels / sandstone urns / explosive ember urns)
            _destructibles.clear();
            bn::fixed_point dspots[6];
            int dn = _room.fill_destructible_spots(dspots, 6, spots, n, unsigned(_rng.get_int(0, 65535)));
            const bool is_cavern_dest = is_cavern_room;
            const bool is_marsh_dest = is_marsh_room;
            const bool is_frost_dest = is_frost_room;
            uint8_t b_id = is_cavern_dest ? 3 : (is_marsh_dest ? 4 : (is_frost_dest ? 5 : uint8_t(biome_idx % 3)));
            constexpr int dest_lift = 13;  // 32x32 anchored on row 29

            for(int i = 0; i < dn; ++i)
            {
                const bn::fixed_point& p = dspots[i];
                bn::sprite_ptr spr = is_cavern_dest
                    ? bn::sprite_items::destructible_crystal.create_sprite(project(p, dest_lift), 0)
                    : is_marsh_dest
                    ? bn::sprite_items::destructible_spore.create_sprite(project(p, dest_lift), 0)
                    : is_frost_dest
                    ? bn::sprite_items::destructible_frost.create_sprite(project(p, dest_lift), 0)
                    : bn::sprite_items::destructibles.create_sprite(project(p, dest_lift), b_id * 4);
                bn::sprite_ptr sh = bn::sprite_items::shadow.create_sprite(project(p));
                spr.set_camera(_camera);
                sh.set_camera(_camera);
                spr.set_z_order(depth_z(p));
                sh.set_z_order(1000);
                sh.set_blending_enabled(true);
                _destructibles.push_back(destructible_prop{
                    bn::move(spr), bn::move(sh), p, b_id, 0, 0
                });
                _room.add_solid(p, prop_radius, true);
            }
        }

        void shatter_destructible(destructible_prop& d)
        {
            if(d.state != 0)
            {
                return;
            }
            d.state = 1;
            _room.remove_solid(d.pos);
            d.timer = 4;  // 4-frame impact flash & crack
            if(d.biome == 3)
            {
                set_frame(d.sprite, bn::sprite_items::destructible_crystal, 1);
            }
            else if(d.biome == 4)
            {
                set_frame(d.sprite, bn::sprite_items::destructible_spore, 1);
            }
            else if(d.biome == 5)
            {
                set_frame(d.sprite, bn::sprite_items::destructible_frost, 1);
            }
            else
            {
                set_frame(d.sprite, bn::sprite_items::destructibles, d.biome * 4 + 1);
            }
            bn::sound_items::sfx_hit.play_optional(0.55, 1.35, 0);
            _shake = bn::max(_shake, 3);
        }

        void update_destructibles()
        {
            for(destructible_prop& d : _destructibles)
            {
                if(d.state == 0)
                {
                    // Dash right through barrels/urns to smash them (Hades feel!)
                    if(_motor.dashing() && dist2(_pos, d.pos) < 20 * 20)
                    {
                        shatter_destructible(d);
                    }
                    continue;
                }

                if(d.state == 1)
                {
                    if(--d.timer == 0)
                    {
                        d.state = 2;
                        d.timer = 5;  // 5-frame flying splinters / fiery burst
                        if(d.biome == 3)
                        {
                            set_frame(d.sprite, bn::sprite_items::destructible_crystal, 1);
                        }
                        else if(d.biome == 4)
                        {
                            set_frame(d.sprite, bn::sprite_items::destructible_spore, 1);
                        }
                        else if(d.biome == 5)
                        {
                            set_frame(d.sprite, bn::sprite_items::destructible_frost, 1);
                        }
                        else
                        {
                            set_frame(d.sprite, bn::sprite_items::destructibles, d.biome * 4 + 2);
                        }
                        d.shadow.reset();

                        // Drop loot (1 ember, or rare forest HP recovery when hurt)
                        if(d.biome == 0 && _hp < _max_hp && _rng.get_int(4) == 0)
                        {
                            int heal = bn::max(10, _max_hp * 15 / 100);
                            _hp = bn::min(_hp + heal, _max_hp);
                            _hp_display = bn::max(_hp_display, _hp);
                            bn::sound_items::sfx_ember.play_optional(0.7, 1.2, 0);
                            refresh_hud();
                        }
                        else
                        {
                            drop_embers(d.pos, 1);
                        }

                        // Interactive Biome Breakables!
                        // 2 = Sanctum Ember Urn (fiery blast), 3 = Cavern Crystal Geode (shard burst + bonus ember),
                        // 4 = Marsh Spore Pod (toxic spore cloud), 5 = Frostpeak Obelisk (frost-nova shockwave)!
                        if(d.biome >= 2)
                        {
                            int blast_r = (d.biome == 5) ? 52 : (d.biome == 4) ? 48 : (d.biome == 3) ? 44 : 46;
                            bn::fixed blast_kb = (d.biome == 5) ? bn::fixed(5.5) : (d.biome == 4) ? bn::fixed(4.5) : bn::fixed(4);
                            bn::fixed pitch = (d.biome == 5) ? bn::fixed(1.45) : (d.biome == 3) ? bn::fixed(1.35) : (d.biome == 4) ? bn::fixed(0.85) : bn::fixed(1.1);
                            _fx.spawn(fx_kind::burst, d.pos, false, 4);
                            _fx.spawn(fx_kind::step_dust, d.pos, false, 2);
                            bn::sound_items::sfx_boom.play_optional(0.75, pitch, 0);
                            _shake = bn::max(_shake, 8);
                            if(d.biome == 3)
                            {
                                drop_embers(d.pos, 1);  // Crystal Geodes shed an extra ember shard!
                            }
                            for(enemy& e : _enemies)
                            {
                                if(e.spawn > 0 || e.hp <= 0)
                                {
                                    continue;
                                }
                                if(dist2(d.pos, e.pos) < blast_r * blast_r)
                                {
                                    if(knight_armored(e)) continue;
                                    e.hp -= (_damage + 4);
                                    e.flash = 8;
                                    if(! is_boss(e.kind))
                                    {
                                        bn::fixed a = angle_between(d.pos, e.pos);
                                        e.knock = from_angle(a, blast_kb);
                                    }
                                }
                            }
                        }
                    }
                }
                else if(d.state == 2)
                {
                    if(--d.timer == 0)
                    {
                        d.state = 3;  // persistent rubble flat on floor behind characters
                        if(d.biome == 3)
                        {
                            set_frame(d.sprite, bn::sprite_items::destructible_crystal, 1);
                        }
                        else if(d.biome == 4)
                        {
                            set_frame(d.sprite, bn::sprite_items::destructible_spore, 1);
                        }
                        else if(d.biome == 5)
                        {
                            set_frame(d.sprite, bn::sprite_items::destructible_frost, 1);
                        }
                        else
                        {
                            set_frame(d.sprite, bn::sprite_items::destructibles, d.biome * 4 + 3);
                        }
                        d.sprite.set_z_order(990);
                    }
                }
            }
        }

        void hit_arena_prop(arena_prop& pr)
        {
            if(pr.destroyed)
            {
                return;
            }
            if(pr.is_rune_switch)
            {
                pr.is_rune_switch = false;
                pr.hit_flash = 10;
                _room.activate_dynamic_bridge();
                _fx.spawn(fx_kind::burst, pr.pos, false, 4);
                _fx.spawn(fx_kind::burst, _room.screen_to_world(-48, 24), false, 4);
                bn::sound_items::sfx_boom.play_optional(0.8, 0.85, 0);
                _shake = bn::max(_shake, 8);
                return;
            }
            if(pr.hp == 0)
            {
                return;
            }
            --pr.hp;
            pr.hit_flash = 8;
            bn::sound_items::sfx_hit.play_optional(0.7, 0.9, 0);
            _fx.spawn(fx_kind::sparks, pr.pos, false, 4);
            _shake = bn::max(_shake, 3);
            if(pr.hp == 0)
            {
                // Hades-style pillar/barricade collapse: remove solid + AoE rubble shockwave!
                pr.destroyed = true;
                pr.sprite.set_visible(false);
                pr.shadow.set_visible(false);
                if(pr.giant_part_offset >= 0)
                {
                    for(int q = 0; q < pr.extra_parts && (pr.giant_part_offset + q) < _giant_tree_parts.size(); ++q)
                    {
                        _giant_tree_parts[pr.giant_part_offset + q].set_visible(false);
                    }
                }
                _room.remove_solid(pr.pos);
                _fx.spawn(fx_kind::burst, pr.pos, false, 4);
                bn::sound_items::sfx_boom.play_optional(0.8, 1.0, 0);
                _shake = bn::max(_shake, 7);
                for(enemy& e : _enemies)
                {
                    if(e.spawn > 0 || e.hp <= 0)
                    {
                        continue;
                    }
                    if(dist2(pr.pos, e.pos) < 46 * 46)
                    {
                        if(knight_armored(e)) continue;
                        e.hp -= (_damage + 4);
                        e.flash = 8;
                        if(e.kind != enemy_kind::warden)
                        {
                            bn::fixed a = angle_between(pr.pos, e.pos);
                            e.knock = from_angle(a, 4);
                        }
                    }
                }
            }
        }

        void update_props()
        {
            int flame_frame = (_walk_tick / 10) % 2;
            for(arena_prop& pr : _props)
            {
                if(pr.destroyed)
                {
                    continue;
                }
                if(pr.hit_flash > 0)
                {
                    --pr.hit_flash;
                    int jx = (pr.hit_flash > 0) ? ((pr.hit_flash & 1) ? 2 : -2) : 0;
                    int lift = pr.brazier ? prop_lift : (pr.hp > 0 && pr.pos == _room.barricade_spot() ? 13 : 28);
                    bn::fixed_point sp = project(pr.pos, lift);
                    pr.sprite.set_position(sp.x() + jx, sp.y());
                }
            }
            bn::fixed_point hero_scr = project(_pos, 12);
            bool hero_occluded = false;

            while(_dither_masks.size() < 4)
            {
                bn::sprite_ptr m = bn::sprite_items::canopy_dither.create_sprite(0, 0);
                m.set_camera(_camera);
                m.set_visible(false);
                _dither_masks.push_back(bn::move(m));
            }

            // The foes a tall prop could hide, worked out once for all the props.
            struct body
            {
                const bn::fixed_point* pos;
                bn::fixed_point scr;
                int z;
            };
            bn::vector<body, 16> bodies;
            for(const enemy& e : _enemies)
            {
                if(e.spawn != 0 || e.hp <= 0) continue;
                bn::fixed_point scr = project(e.pos, 10);
                if(bn::abs(scr.x() - _cam_pos.x()) > 136 || bn::abs(scr.y() - _cam_pos.y()) > 104) continue;
                bodies.push_back(body{ &e.pos, scr, depth_z(e.pos) });
            }
            const int hero_z = depth_z(_pos);

            int mask_used = 0;
            auto place_mask = [&](const bn::fixed_point& world_pos, int lift)
            {
                if(mask_used >= _dither_masks.size())
                {
                    return;
                }
                bn::sprite_ptr& m = _dither_masks[mask_used++];
                m.set_visible(true);
                m.set_position(project(world_pos, lift));
                m.set_z_order(depth_z(world_pos) - 2);
            };

            const bool endless = has_endless_columns(_room.current_shape());
            bool top_shown = false;
            room_probe.columns = 0;
            for(arena_prop& pr : _props)
            {
                if(pr.brazier)
                {
                    set_frame(pr.sprite, bn::sprite_items::props, flame_frame);
                    continue;
                }
                if(endless && pr.extra_parts > 2 && ! pr.destroyed)
                {
                    bn::fixed_point top = project(pr.pos, endless_column_height) - _camera.position();
                    top_shown |= bn::abs(top.x()) < 120 + 16 && top.y() >= -80 && top.y() < 80;
                    ++room_probe.columns;
                }

                // Classic 16-bit screen-door checkered occlusion:
                // Keep the tree canopy rich & solid opaque, push its z-order behind occluded
                // characters (995), and stamp a snug character-hugging 1x1 checkered foliage
                // dither over strictly-behind characters (never triggered in front!).
                bn::fixed_point base = project(pr.pos, 0);
                int tree_z = depth_z(pr.pos);
                bn::fixed half_w = pr.extra_parts >= 3 && ! endless ? bn::fixed(36) : (pr.extra_parts > 0 ? bn::fixed(26) : bn::fixed(26));
                bn::fixed tall = endless && pr.extra_parts > 2 ? bn::fixed(endless_column_height) : pr.extra_parts > 0 ? bn::fixed(160) : bn::fixed(54);

                auto is_behind = [&](int body_z, const bn::fixed_point& scr) -> bool
                {
                    return body_z > tree_z &&
                           scr.y() > base.y() - tall &&
                           bn::abs(scr.x() - base.x()) < half_w;
                };

                bool occluded = false;
                if(is_behind(hero_z, hero_scr))
                {
                    occluded = true;
                    if(! hero_occluded)
                    {
                        hero_occluded = true;
                        place_mask(_pos, hero_lift);
                    }
                }
                for(const body& b : bodies)
                {
                    if(is_behind(b.z, b.scr))
                    {
                        occluded = true;
                        place_mask(*b.pos, 12);
                    }
                }

                int z = occluded ? 995 : tree_z;
                if(pr.sprite.z_order() == z)
                {
                    continue;       // its other parts go with it
                }
                pr.sprite.set_z_order(z);
                if(pr.giant_part_offset >= 0)
                {
                    int off = pr.giant_part_offset;
                    for(int q = 0; q < pr.extra_parts && (off + q) < _giant_tree_parts.size(); ++q)
                    {
                        _giant_tree_parts[off + q].set_z_order(z);
                    }
                }
            }

            room_probe.tops_shown += top_shown;
            for(int i = mask_used; i < _dither_masks.size(); ++i)
            {
                _dither_masks[i].set_visible(false);
            }
            _avatar.set_occluded(false);
        }

        void update_enemy_arrows()
        {
            while(_enemy_arrows.size() < 3)
            {
                bn::sprite_ptr a = bn::sprite_items::enemy_arrow.create_sprite(0, 0);
                a.set_bg_priority(1);
                a.set_z_order(-11);
                a.set_visible(false);
                _enemy_arrows.push_back(bn::move(a));
            }

            int used = 0;
            for(const enemy& e : _enemies)
            {
                if(used >= _enemy_arrows.size())
                {
                    break;
                }
                if(e.spawn > 0 || e.hp <= 0)
                {
                    continue;
                }
                bn::fixed_point es = project(e.pos, 10);
                bn::fixed dx = es.x() - _cam_pos.x();
                bn::fixed dy = es.y() - _cam_pos.y();
                bool on_screen = (dx > -108 && dx < 108 && dy > -68 && dy < 68);
                if(on_screen)
                {
                    continue;
                }

                bn::sprite_ptr& arr = _enemy_arrows[used++];
                arr.set_visible(true);
                arr.set_position(
                    bn::clamp(dx, bn::fixed(-108), bn::fixed(108)),
                    bn::clamp(dy, bn::fixed(-64), bn::fixed(64)));
                bn::fixed ang = bn::degrees_atan2(-dy.round_integer(), dx.round_integer());
                if(ang < 0) ang += 360;
                if(ang >= 360) ang = 0;
                arr.set_rotation_angle(ang);
            }

            for(int i = used; i < _enemy_arrows.size(); ++i)
            {
                _enemy_arrows[i].set_visible(false);
            }
        }

        int heat() const
        {
            return _save.heat;
        }

        // A fresh hero needs a whole combo (2 + 2 + 3 + 4) for one of these.
        static constexpr int small_foe_hp = 10;

        // Bosses and mini-bosses grow with the act, to keep up with the hero's boons.
        int boss_hp() const
        {
            constexpr int bosses[run_acts] = { 120, 200, 280, 370, 450, 580 };
            return scaled_hp(bosses[act_of_room(_current_room_num)], false);
        }

        int mini_boss_hp(bool pair) const
        {
            int hp = 60 + act_of_room(_current_room_num) * 42 + (level_of_room(_current_room_num) - 1) * 18;
            return scaled_hp(pair ? hp * 2 / 3 : hp, false);
        }

        // Elites, mini-bosses, the wounded and everything in the later acts fight harder.
        bool fierce(const enemy& e) const
        {
            return e.elite || e.hp * 2 <= e.max_hp || _depth >= 6;
        }

        void crown(enemy& e, int hp)
        {
            make_elite(e);
            e.champion = true;
            e.hp = e.max_hp = hp;
        }

        // Small foes toughen half as fast as big ones, so a hero who has grown
        // through a run gets to mow them down in the end, but not at the start.
        int scaled_hp(int base, bool deep = true) const
        {
            int hp = (base * (4 + heat()) + 3) / 4;
            int slowness = base <= small_foe_hp ? 16 : 8;
            return deep ? hp + (hp * (_depth - 1) + slowness / 2) / slowness : hp;
        }

        int alive_enemies() const
        {
            int alive = 0;
            for(const enemy& e : _enemies)
            {
                if(e.hp > 0) ++alive;
            }
            return alive;
        }

        // A short freeze on impact. Presses made during it are kept for after.
        void hit_pause(int frames)
        {
            if(frames > _hitstop)
            {
                if(_hitstop == 0) ++pressure_probe.pauses;
                _hitstop = frames;
            }
        }

        bool pressed(int bit)
        {
            bool now = bit == 1 ? bn::keypad::a_pressed() : bit == 2 ? bn::keypad::b_pressed() : bn::keypad::r_pressed();
            if(now && bit == 1 && _menu_press) return false;
            if(now) return true;
            if(_press_buffer & bit)
            {
                _press_buffer &= ~bit;
                return true;
            }
            return false;
        }

        void make_elite(enemy& e)
        {
            e.elite = true;
            e.hp = e.max_hp = (e.hp * 5 + 1) / 2;
            e.crest = bn::sprite_items::ember.create_sprite(project(e.pos, 30));
            e.crest->set_camera(_camera);
            e.crest->set_visible(false);
            ++pressure_probe.elites;
        }

        // Foes on foot also quicken a little with depth.
        bn::fixed chase(bn::fixed base) const
        {
            return enemy_speed(base) + base * (_depth - 1) * bn::fixed(0.02);
        }

        bn::fixed enemy_speed(bn::fixed base) const
        {
            return base + base * heat() * bn::fixed(0.08);
        }

        static int radius(enemy_kind kind)
        {
            return kind == enemy_kind::imp || kind == enemy_kind::bramble ? 5 : kind == enemy_kind::wraith ? 7 :
                   kind == enemy_kind::glob ? 6 : kind == enemy_kind::sir_scrape ? 8 : kind == enemy_kind::mauler || kind == enemy_kind::hurler ? 11 :
                   kind == enemy_kind::brood_glob ? 15 :
                   kind == enemy_kind::briarbill ? 18 :
                   kind == enemy_kind::thornhide ? 20 : 14;
        }

        // ---------------------------------------------------------------- rooms

        bool play_room(int room)
        {
            run_probe.room = room;
            ++run_probe.rooms_entered;
            _current_room_num = room;
            _reserve.clear();
            pace::reset();
            bool forest_boss = room == first_boss_room;
            bool boss_room = is_boss_room_num(room);
            // Playtest: hold L while setting out to start in Sunlit Glade, the
            // painted room the fight tests are written for.
            const bool glade = room == 1 && bn::keypad::l_held();
            room_shape shape =
                boss_room        ? boss_shape_for_room(room) :
                _next_shape >= 0 ? room_shape(_next_shape) :
                glade            ? room_shape::forest_clearing :
                                   generated_shape(biome_for_room(room), level_layout(_rng.get_int(int(level_layout::count))));
            _next_shape = -1;
            // Rooms may come back in a later level, never twice in one. The
            // shape the hero has just left counts for the new one too.
            if(step_of_room(room) == 1)
            {
                for(bool& seen : _shapes_seen) seen = false;
                if(_last_shape >= 0) _shapes_seen[_last_shape] = true;
            }
            load_room_layout(shape, unsigned(_rng.get_int(0, 65535)), boss_room);
            _hazard.reset();
            _hazard_cd = 150;
            if(forest_boss)
            {
                _props.clear();
                _destructibles.clear();
                _room.clear_solids();
            }

            _pos = _room.hero_spawn();
            _last_safe_pos = _pos;
            _cam_pos = project(_pos, hero_lift);
            _cam_pos.set_x(bn::clamp(_cam_pos.x(), bn::fixed(-_room.cam_max_x()), bn::fixed(_room.cam_max_x())));
            _cam_pos.set_y(bn::clamp(_cam_pos.y(), bn::fixed(-_room.cam_max_y()), bn::fixed(_room.cam_max_y())));
            _camera.set_position(_cam_pos);
            _motor.reset(_pos, 0, -1);
            _fall_tick = -1;
            _avatar.set_fall(-1);
            _avatar.clear_effects();
            _slashes.clear();
            _swing_tick = -1;
            combat_probe = combat_probe_t();
            throw_probe = throw_probe_t();
            _return_knife.reset();
            _extra_throws.clear();
            _knife_chain.clear();
            _throw_tick = -1;
            _throw_cd = 0;
            clear_bow();
            _fx.clear();
            _impacts.clear();
            _projectiles.clear();
            clear_stones();
            _pickups.clear();
            _enemies.clear();
            _bolts.clear();
            _flames.clear();
            _bombs.clear();
            _boomerangs.clear();
            _birds.clear();
            _spore_motes.clear();
            sync_knives();
            sync_flock_and_spores();
            _boss_bar.clear();
            _boss_name.clear();
            _boss_bucket = -1;
            refresh_hud();
            show_level_hud();
            _avatar.set_hero_variant(_save.active_hero);
            _avatar.update(_motor, _tuning.dash_charges);

            int waves = boss_room ? 1 : is_mini_boss_room(room) ? 3 : room == 1 ? 4 : room <= rooms_per_act ? 5 : 6;
            _depth = depth_of_room(room);
            pressure_probe.room = room;
            pressure_probe.waves = waves;
            pressure_probe.waves_spawned = 0;
            pressure_probe.overlapped = 0;
            pressure_probe.peak_alive = 0;
            pressure_probe.room_enemies = 0;
            _hitstop = 0;
            _press_buffer = 0;
            int wave = 0;
            int wave_delay = 50;
            bool cleared = false;
            bool doors_unlocked = false;
            int hovered_door = -1;

            if(boss_room) show_banner(boss_title_for_room(room));
            else if(is_mini_boss_room(room)) show_banner(mini_boss_for_room(room).name);
            else show_banner(room_label(room));
            fade_from_black();
            int banner_timer = 90;

            // Setting out from a later biome: a few boons to catch up.
            if(_catch_up > 0) _banner.clear();
            while(_catch_up > 0)
            {
                constexpr reward_kind kinds[3] = { reward_kind::cinder, reward_kind::spark, reward_kind::hearth };
                choose_boon(kinds[_catch_up % 3]);
                checkpoint_probe.catch_up = --_catch_up;
                bn::core::update();
                if(! _catch_up) show_banner(room_label(room));
            }

            while(true)
            {
                if(bn::keypad::r_held() && bn::keypad::b_held() && bn::keypad::select_pressed())
                {
                    // Playtest chord: straight to a boss. Hold a direction for a later one.
                    _room_override = bn::keypad::l_held()     ? rooms_per_run :
                                     bn::keypad::left_held()  ? 2 * rooms_per_act :
                                     bn::keypad::up_held()    ? 3 * rooms_per_act :
                                     bn::keypad::right_held() ? 4 * rooms_per_act :
                                     bn::keypad::down_held()  ? 5 * rooms_per_act : first_boss_room;
                    // With A, START or both held too: that act's first, second or third mini-boss.
                    if(bn::keypad::a_held() && bn::keypad::start_held()) _room_override -= rooms_per_level;
                    else if(bn::keypad::a_held()) _room_override -= 3 * rooms_per_level;
                    else if(bn::keypad::start_held()) _room_override -= 2 * rooms_per_level;
                    _next_shape = -1;
                    fade_to_black();
                    return true;
                }
                if(bn::keypad::r_held() && bn::keypad::l_pressed() && ! boss_room)
                {
                    // Playtest encounter: Up isolates the Mauler, Down the Bramblebeak.
                    _enemies.clear();
                    enemy_probe = enemy_probe_t();
                    wave = waves;
                    cleared = false;
                    clear_stones();
                    if(bn::keypad::right_held() && bn::keypad::up_held())
                    {
                        add_enemy(enemy_kind::brood_glob, random_spawn());
                        show_banner("Brood Glob Mini-Boss!");
                    }
                    else if(bn::keypad::b_held() && bn::keypad::down_held())
                    {
                        add_enemy(enemy_kind::sir_scrape,random_spawn());
                        if(bn::keypad::left_held())
                        {
                            add_enemy(enemy_kind::sir_scrape,random_spawn());
                            add_enemy(enemy_kind::imp,random_spawn());
                        }
                    }
                    else if(bn::keypad::b_held()) add_enemy(enemy_kind::hurler, random_spawn());
                    else if(bn::keypad::a_held()) add_enemy(enemy_kind::wraith, random_spawn());
                    else if(bn::keypad::left_held()) add_enemy(enemy_kind::imp, random_spawn());
                    else if(bn::keypad::right_held()) add_enemy(enemy_kind::glob, random_spawn());
                    else
                    {
                        if(! bn::keypad::up_held()) add_enemy(enemy_kind::bramble, random_spawn());
                        if(! bn::keypad::down_held()) add_enemy(enemy_kind::mauler, random_spawn());
                    }
                    if(! (bn::keypad::right_held() && bn::keypad::up_held()))
                    {
                        show_banner("Forest challengers");
                    }
                    banner_timer = 75;
                }
                else if(bn::keypad::l_pressed())
                {
                    choose_boon(debug_reward());
                }

                // The pause menu's Debug list does the same as the chords below.
                pause_choice asked = pause_choice::resume;
                if(bn::keypad::start_pressed() && bn::keypad::r_held())
                {
                    // Playtest chord (R+START): drop a card at the hero's feet
                    drop_card(_pos, 0);
                }
                else if(bn::keypad::start_pressed() && _hp > 0)
                {
                    asked = show_pause_menu();
                    if(asked == pause_choice::boon)
                    {
                        choose_boon(debug_reward());
                    }
                    else if(asked == pause_choice::drop_card)
                    {
                        drop_card(_pos, 0);
                    }
                }

                if(asked==pause_choice::sir_scrape && !boss_room)
                {
                    _enemies.clear();
                    _impacts.clear();
                    clear_stones();
                    _projectiles.clear();
                    _doors.clear();
                    doors_unlocked=false;
                    wave=waves;
                    cleared=false;
                    add_enemy(enemy_kind::sir_scrape,random_spawn());
                    show_banner("Sir Scrape!");
                    banner_timer=75;
                }
                if((asked == pause_choice::clear_room || (bn::keypad::r_held() && bn::keypad::select_pressed())) &&
                   ! boss_room)
                {
                    // Playtest chord (R+SELECT): clear room immediately to test chest & doors
                    _enemies.clear();
                    _reserve.clear();
                    wave = waves;
                }
                else if(asked == pause_choice::walls || (bn::keypad::b_held() && bn::keypad::select_pressed()))
                {
                    // Playtest chord (B+SELECT): show the room's collision edges
                    _room.set_collision_overlay(! _room.collision_overlay());
                }
                else if(asked == pause_choice::next_arena || bn::keypad::select_pressed())
                {
                    // Cycle through all 18 built arenas in World order, then every generated template:
                    // Act I Woods -> Act II Desert -> Sunken Marsh -> Cavern -> Frostpeak -> Act III Ember Sanctum
                    static constexpr room_shape order[18] = {
                        room_shape::forest_clearing,
                        room_shape::forest_river,
                        room_shape::forest_ravine,
                        room_shape::forest_shrine,
                        room_shape::forest_brook,
                        room_shape::forest_causeway,
                        room_shape::forest_boss,
                        room_shape::sandstone_bridges,
                        room_shape::sandstone_chasm,
                        room_shape::desert_boss,
                        room_shape::marsh_mist,
                        room_shape::marsh_boss,
                        room_shape::cavern_gorge,
                        room_shape::cavern_boss,
                        room_shape::frost_span,
                        room_shape::frost_boss,
                        room_shape::ember_causeway,
                        room_shape::sanctum_ring,
                    };
                    int cur = 0;
                    for(int i = 0; i < 18; ++i)
                    {
                        if(order[i] == _room.current_shape())
                        {
                            cur = i;
                            break;
                        }
                    }
                    constexpr int n_all = int(room_shape::count);
                    room_shape now = _room.current_shape();
                    if(is_generated(now)) cur = int(now);
                    int nxt = (cur + 1) % n_all;
                    room_shape next_s = nxt < 18 ? order[nxt] : room_shape(nxt);
                    load_room_layout(next_s, unsigned(_rng.get_int(0, 65535)));
                    _pos = _room.hero_spawn();
                    if(is_generated(next_s))
                    {
                        // Whoever came along starts on floor.
                        for(enemy& e : _enemies) e.pos = random_spawn();
                    }
                    _last_safe_pos = _pos;
                    _cam_pos = project(_pos, hero_lift);
                    _cam_pos.set_x(bn::clamp(_cam_pos.x(), bn::fixed(-_room.cam_max_x()), bn::fixed(_room.cam_max_x())));
                    _cam_pos.set_y(bn::clamp(_cam_pos.y(), bn::fixed(-_room.cam_max_y()), bn::fixed(_room.cam_max_y())));
                    _camera.set_position(_cam_pos);
                    _room.update_weather(_cam_pos, _walk_tick);
                    _motor.reset(_pos, 0, -1);
                    show_banner(_room.shape_name());
                    banner_timer = 75;
                }

                if(banner_timer > 0 && --banner_timer == 0)
                {
                    _banner.clear();
                }

                pressure_probe.alive = alive_enemies();
                pressure_probe.peak_alive = bn::max(pressure_probe.peak_alive, pressure_probe.alive);
                pressure_probe.pickups = _pickups.size();
                if(! _pickups.empty())
                {
                    const pickup* near = &_pickups[0];
                    for(const pickup& pk : _pickups)
                    {
                        if(dist2(pk.pos, _pos) < dist2(near->pos, _pos)) near = &pk;
                    }
                    pressure_probe.pickup_x = near->pos.x().data();
                    pressure_probe.pickup_y = near->pos.y().data();
                }
                send_reserve();
                if(! cleared && wave < waves && _reserve.empty() &&
                   (wave == 0 ? _enemies.empty() : pressure_probe.alive <= 2))
                {
                    if(--wave_delay <= 0)
                    {
                        if(pressure_probe.alive > 0) ++pressure_probe.overlapped;
                        spawn_wave(room, wave, boss_room);
                        ++wave;
                        ++pressure_probe.waves_spawned;
                        wave_delay = 40;
                    }
                }
                if(! cleared && wave >= waves && _enemies.empty() && _reserve.empty())
                {
                    {
                        cleared = true;
                        _projectiles.clear();
                        boss_probe.debris_active = 0;
                        clear_stones();

                        if(boss_room)
                        {
                            return finish_boss(room);
                        }

                        _run_embers += 1 + depth_of_room(room);
                        refresh_hud();
                    }
                }

                run_probe.doors_open = doors_unlocked ? _doors.size() : 0;
                for(int i = 0; i < _doors.size() && i < 2; ++i)
                {
                    run_probe.door_x[i] = _doors[i].pos.x().data();
                    run_probe.door_y[i] = _doors[i].pos.y().data();
                }
                run_probe.chest_state = _chest ? int(_chest->state) : -1;
                if(_chest)
                {
                    run_probe.chest_x = _chest->pos.x().data();
                    run_probe.chest_y = _chest->pos.y().data();
                }

                kill_streak.tick();
                if(_hitstop > 0)
                {
                    --_hitstop;
                    ++pressure_probe.paused_frames;
                    if(bn::keypad::a_pressed()) _press_buffer |= 1;
                    if(bn::keypad::b_pressed()) _press_buffer |= 2;
                    if(bn::keypad::r_pressed()) _press_buffer |= 4;
                    update_camera();
                }
                else
                {
                    update_hero();
                    _press_buffer = 0;
                    _menu_press = false;
                    update_enemies();
                    _fx.update();
                    _impacts.update();
                    update_projectiles();
                    update_stones();
                    update_thorns();
                    update_pickups();
                    update_props();
                    update_enemy_arrows();
                    update_destructibles();
                    update_powerups();
                    update_loot_and_chest();
                    update_flames();
                    update_arena_hazard(cleared);
                    update_camera();
                }

                update_level_hud();
                update_kill_streak();
                if(_hp <= 0)
                {
                    _streak_sprites.clear();
                    kill_streak.glyphs = 0;
                    burn_out();
                    return false;
                }

                if(cleared && ! doors_unlocked && _pickups.empty())
                {
                    drop_doors_and_prize(boss_room);
                    doors_unlocked = true;
                    banner_timer = 90;

                    // Early-run rescue missions: clearing Rooms 1..3 rescues Camp residents!
                    int r_bit = (room == 1) ? rescue_sage : (room == 2) ? rescue_smith : (room == 3) ? rescue_shop : 0;
                    if(r_bit != 0)
                    {
                        save_data cur_save = load_save();
                        if((cur_save.rescued_mask & r_bit) == 0)
                        {
                            cur_save.rescued_mask |= r_bit;
                            store_save(cur_save);
                            const char* r_msg = (r_bit == rescue_sage) ? "Rescued Vesper! Joined Camp!" :
                                                (r_bit == rescue_smith) ? "Rescued Bram! Card Smith!" :
                                                                          "Rescued Pip! Gem Shop!";
                            show_banner(r_msg);
                            banner_timer = 130;
                        }
                    }
                }

                if(doors_unlocked)
                {
                    int bob = ((_walk_tick / 10) % 4 == 1) ? 1 : ((_walk_tick / 10) % 4 == 2) ? 2 : ((_walk_tick / 10) % 4 == 3) ? 1 : 0;
                    int near_idx = -1;
                    bool next_is_boss = is_boss_room_num(room + 1);

                    for(int i = 0; i < _doors.size(); ++i)
                    {
                        exit_door& d = _doors[i];
                        if(! d.landed)
                        {
                            d.drop_vz += bn::fixed(0.45);
                            d.drop_z -= d.drop_vz;
                            if(d.drop_z <= 0)
                            {
                                d.drop_z = 0;
                                d.drop_vz = 0;
                                d.landed = true;
                                if(d.shadow)
                                {
                                    d.shadow->set_scale(bn::fixed(1.25));
                                }
                                if(d.icon)
                                {
                                    d.icon->set_visible(true);
                                }
                                _fx.spawn(fx_kind::burst, d.pos, false, 3);
                                _fx.spawn(fx_kind::step_dust, d.pos, false, 2);
                                bn::sound_items::sfx_hit.play_optional(0.65, 0.78, 0);
                                _shake = bn::max(_shake, 5);
                            }
                            else if(d.shadow)
                            {
                                bn::fixed frac = bn::fixed(1) - (d.drop_z / 124);
                                d.shadow->set_scale(bn::clamp(bn::fixed(0.45) + frac * bn::fixed(0.8), bn::fixed(0.45), bn::fixed(1.25)));
                            }
                            d.sprite.set_position(project(d.pos, 24 + d.drop_z.round_integer()));
                            continue;
                        }

                        bn::fixed_point door_scr = project(d.pos, 24);
                        if(d.icon)
                        {
                            d.icon->set_position(project(d.pos, 46 + bob));
                        }

                        // Off-screen directional edge arrow pointing toward unlocked doors
                        if(d.arrow)
                        {
                            bn::fixed dx = door_scr.x() - _cam_pos.x();
                            bn::fixed dy = door_scr.y() - _cam_pos.y();
                            bool on_screen = (dx > -106 && dx < 106 && dy > -66 && dy < 66);
                            d.arrow->set_visible(! on_screen);
                            if(! on_screen)
                            {
                                bn::fixed ax = bn::clamp(dx, bn::fixed(-108), bn::fixed(108));
                                bn::fixed ay = bn::clamp(dy, bn::fixed(-64), bn::fixed(64));
                                d.arrow->set_position(ax, ay);
                                // Screen Y is down while Butano rotation_angle is CCW
                                bn::fixed ang = bn::degrees_atan2(-dy.round_integer(), dx.round_integer());
                                if(ang < 0)
                                {
                                    ang += 360;
                                }
                                if(ang >= 360)
                                {
                                    ang = 0;
                                }
                                d.arrow->set_rotation_angle(ang);
                            }
                        }

                        bn::fixed d2 = dist2(_pos, d.pos);
                        if(d2 < 46 * 46)
                        {
                            near_idx = i;
                        }
                    }

                    if(near_idx != hovered_door)
                    {
                        hovered_door = near_idx;
                        if(near_idx >= 0)
                        {
                            const exit_door& d = _doors[near_idx];
                            bn::string<32> prompt = "A: ";
                            prompt += reward_name(d.reward);
                            prompt += " - ";
                            prompt += next_is_boss ? boss_short_name_for_room(room + 1) :
                                      is_mini_boss_room(room + 1) ? bn::string_view("Mini-boss") :
                                                                    procedural_room::shape_short_name(d.next_shape);
                            show_banner(prompt);
                            banner_timer = 0;
                        }
                        else if(banner_timer == 0)
                        {
                            _banner.clear();
                        }
                    }

                    // Press A at an unlocked doorway to claim its reward & enter the chosen biome
                    if(near_idx >= 0 && bn::keypad::a_pressed())
                    {
                        exit_door& d = _doors[near_idx];
                        bn::sound_items::sfx_select.play_optional(0.7);
                        _banner.clear();
                        for(exit_door& ed : _doors)
                        {
                            ed.arrow.reset();
                        }

                        if(d.reward != reward_kind::heal && d.reward != reward_kind::embers)
                        {
                            choose_boon(d.reward);
                        }
                        else if(d.reward == reward_kind::heal)
                        {
                            int heal = bn::max(25, _max_hp * 40 / 100);
                            _hp = bn::min(_hp + heal, _max_hp);
                            _hp_display = bn::max(_hp_display, _hp);
                            _run_embers += 3;
                            refresh_hud();
                        }
                        else
                        {
                            _run_embers += 8 + depth_of_room(room);
                            refresh_hud();
                        }

                        _next_shape = int(d.next_shape);
                        fade_to_black();
                        return true;
                    }
                }

                bn::core::update();
                pace::update();
            }
        }

        static bn::string<24> room_label(int room)
        {
            bn::string<24> s = level_label(room);
            if(step_of_room(room) == 1)
            {
                s += "  ";
                s += level_name(room);
            }
            return s;
        }

        static bn::string<8> level_label(int room)      // "1-2"
        {
            bn::string<8> s = bn::to_string<4>(act_of_room(room) + 1);
            s += "-";
            s += bn::to_string<4>(level_of_room(room));
            return s;
        }

        // Bottom left: the level, and a pip for each of its rooms, lit up to this one.
        void show_level_hud()
        {
            _level_hud.clear();
            _text.set_left_alignment();
            (void) _text.generate_optional(-114, 73, level_label(_current_room_num), _level_hud);
            checkpoint_probe.pips = 0;
            int step = step_of_room(_current_room_num);
            if(auto pips = bn::sprite_items::level_pips.create_sprite_optional(-76, 74, step - 1))
            {
                pips->set_bg_priority(1);
                _level_hud.push_back(bn::move(*pips));
                checkpoint_probe.pips = step;
            }
        }

        // Big fights use nearly every sprite there is: the level steps aside.
        void update_level_hud()
        {
            int free = bn::sprites::available_items_count();
            if(! _level_hud.empty() && free < 24) _level_hud.clear();
            else if(_level_hud.empty() && free > 44) show_level_hud();
        }

        // Gems awaken card attributes at camp (docs/CARD_PROGRESSION.md).
        void find_gems(int gems)
        {
            add_gems(gems);
            _run_gems += gems;
            if(gems == 1)
            {
                show_banner("Gem +1");
                _toast_timer = 70;
            }
        }

        void show_banner(const bn::string_view& text)
        {
            _banner.clear();
            _text.set_center_alignment();
            (void) _text.generate_optional(0, -20, text, _banner);
        }

        bn::fixed_point random_spawn()
        {
            if(is_generated(_room.current_shape()))
            {
                return level::spawn_near(_pos, unsigned(_rng.get_int(0, 1 << 20)));
            }

            // Pick a guaranteed walkable floor tile in a ring around the hero
            bn::fixed_point p = _room.hero_spawn();

            for(int tries = 0; tries < 24; ++tries)
            {
                int sx = _rng.get_int(-200, 201);
                int sy = _rng.get_int(-180, 181);
                if(_room.tile_at_screen(sx, sy) != room_tile::floor)
                {
                    continue;
                }
                bn::fixed_point cand = _room.screen_to_world(sx, sy);
                if(dist2(cand, _pos) > 48 * 48 && dist2(cand, _pos) < 150 * 150)
                {
                    return cand;
                }
                p = cand;
            }

            return p;
        }

        void add_enemy(enemy_kind kind, const bn::fixed_point& p)
        {
            // One fewer in the crowd rather than no sprites left for the rest.
            if(_enemies.full() || (! is_boss(kind) && bn::sprites::available_items_count() < 8))
            {
                return;
            }

            const bn::sprite_item& item = enemy_item(kind);
            if(! is_boss(kind) && ! fx_fits(item, 1, 0))
            {
                return;     // nor when its drawing has no room
            }
            bn::optional<bn::sprite_ptr> knight_sprite;
            int knight_slot = -1;
            if(kind == enemy_kind::sir_scrape)
            {
                for(int slot=0;slot<2;++slot)
                {
                    bool used=false;
                    for(const enemy& other:_enemies) if(other.knight_slot==slot) used=true;
                    if(!used) { knight_slot=slot; break; }
                }
                if(knight_slot<0 || !fx_fits(item,1,decor_reserve_tiles))
                { ++knight_probe.spawn_skipped; return; }
                bn::memory::copy(item.tiles_item().tiles_ref()[0],64,knight_tile_buffers[knight_slot][0]);
                bn::sprite_tiles_item tiles(bn::span<const bn::tile>(knight_tile_buffers[knight_slot].data(),64),bn::bpp_mode::BPP_4);
                bn::sprite_item streamed(item.shape_size(),tiles,item.palette_item());
                knight_sprite=streamed.create_sprite_optional(project(p));
                if(!knight_sprite) { ++knight_probe.spawn_skipped; return; }
            }
            // Room in total isn't always room in one piece, so ask instead of
            // stopping the game: one fewer foe here too. Bosses must come.
            bn::optional<bn::sprite_ptr> body = knight_sprite ? bn::move(knight_sprite) :
                    is_boss(kind) ? bn::optional<bn::sprite_ptr>(item.create_sprite(project(p))) :
                    item.create_sprite_optional(project(p));
            if(! body) return;
            bn::optional<bn::sprite_ptr> shadow = bn::sprite_items::shadow.create_sprite_optional(project(p));
            if(! shadow) return;
            int base_hp = kind == enemy_kind::imp || kind == enemy_kind::glob || kind == enemy_kind::bramble ? small_foe_hp :
                          kind == enemy_kind::brood_glob ? 42 :
                          kind == enemy_kind::mauler ? 34 : kind == enemy_kind::hurler || kind == enemy_kind::sir_scrape ? 26 : 12;
            int hp = is_boss(kind) ? boss_hp() : scaled_hp(base_hp);
            if(! is_boss(kind)) ++pressure_probe.room_enemies;
            if(base_hp == small_foe_hp) pressure_probe.fodder_hp = hp;
            _enemies.push_back(enemy{ kind, bn::move(*body), bn::move(*shadow),
                                      p, bn::fixed_point(), hp, hp });
            enemy& e = _enemies.back();
            e.generation = ++_enemy_generation;
            e.knight_slot=knight_slot;
            if(kind==enemy_kind::sir_scrape)
            {
                e.shown_frame=0;
                ++knight_probe.spawned;
                if(knight_slot==0) knight_probe.tile_id0=e.sprite.tiles().id();
                else knight_probe.tile_id1=e.sprite.tiles().id();
            }
            e.boss_phase = kind == enemy_kind::thornhide ? 1 : 0;   // the others count from their first summons
            if(! is_boss(kind)) ++enemy_probe.spawned;
            if(kind == enemy_kind::wraith) ++enemy_probe.wisp_spawned;
            if(kind == enemy_kind::glob) ++enemy_probe.glob_spawned;
            if(kind == enemy_kind::bramble) ++enemy_probe.bramble_spawned;
            if(kind == enemy_kind::mauler) ++enemy_probe.mauler_spawned;
            if(kind == enemy_kind::hurler) ++enemy_probe.hurler_spawned;
            e.attack_angle = angle_between(p, _pos);
            e.sprite.set_camera(_camera);
            e.shadow.set_camera(_camera);
            e.shadow.set_z_order(1000);
            e.shadow.set_blending_enabled(true);
            e.timer = kind == enemy_kind::wraith ? 90 + _rng.get_int(60) : kind == enemy_kind::glob ? 40 : 80;
            // Staggered, so a wave ripples in instead of popping all at once.
            e.spawn = spawn_reveal + spawn_telegraph + _rng.get_int(28);
            e.sprite.set_visible(false);
            if(kind == enemy_kind::thornhide)
            {
                e.body_part = bn::sprite_items::thornhide_r.create_sprite(project(p));
                e.body_part->set_camera(_camera);
                e.body_part->set_visible(false);
                e.shadow.set_scale(bn::fixed(2.5), bn::fixed(1.6));
                e.timer = 40;
                boss_probe.active = 1;
            }
            if(kind == enemy_kind::mauler || kind == enemy_kind::hurler)
            {
                e.shadow.set_scale(1.6);
                e.timer = 40;
            }
            if(kind == enemy_kind::brood_glob)
            {
                e.shadow.set_scale(bn::fixed(2.0), bn::fixed(1.6));
                e.timer = 75;
            }
            if(kind == enemy_kind::glob || kind == enemy_kind::brood_glob)
            {
                // Biome-specific palette swap (0 extra VRAM tiles, 0 extra OBJ palettes!)
                level_biome cs = level_biome_of(_room.current_shape());
                if(cs == level_biome::marsh)
                {
                    e.sprite.set_palette(marsh_glob_palette);
                }
                else if(cs == level_biome::cavern)
                {
                    e.sprite.set_palette(cavern_glob_palette);
                }
                else if(cs == level_biome::frost)
                {
                    e.sprite.set_palette(frost_glob_palette);
                }
            }

            if(kind == enemy_kind::briarbill)
            {
                e.shadow.set_scale(bn::fixed(2.0), bn::fixed(1.5));
                e.timer = 55;
            }
            if(kind == enemy_kind::warden)
            {
                e.spawn = spawn_reveal + spawn_telegraph + 20;
                e.shadow.set_scale(2);
            }
        }

        void spawn_wave(int room, int wave, bool boss_room)
        {
            if(boss_room)
            {
                if(room == first_boss_room)
                {
                    add_enemy(enemy_kind::thornhide, _room.boss_spawn());
                    return;
                }
                if(room == 2 * rooms_per_act)
                {
                    // World 2 Mega-Boss: Briarbill, the Hollow King in Bog Hollow!
                    add_enemy(enemy_kind::briarbill, _room.boss_spawn());
                    return;
                }
                if(room == 4 * rooms_per_act || room == 5 * rooms_per_act)
                {
                    // Biome Boss Encounters: Mire Matriarch (Marsh), Crystal Behemoth (Cavern), Glacier Sovereign (Frostpeak)
                    add_enemy(enemy_kind::brood_glob, _room.boss_spawn());
                    if(! _enemies.empty())
                    {
                        crown(_enemies.back(), boss_hp());
                    }
                    if(room == 4 * rooms_per_act) add_enemy(enemy_kind::hurler, random_spawn());
                    if(room == 5 * rooms_per_act) add_enemy(enemy_kind::mauler, random_spawn());
                    add_enemy(enemy_kind::glob, random_spawn());
                    add_enemy(enemy_kind::glob, random_spawn());
                    return;
                }
                // The Sunstone Warden (desert) and the last Warden
                add_enemy(enemy_kind::warden, _room.boss_spawn());

                for(int i = 0; i < 2 + heat() / 3 && i < 4; ++i)
                {
                    add_enemy(enemy_kind::imp, random_spawn());
                }

                return;
            }

            if(is_mini_boss_room(room))
            {
                // The champion, then its followers a few at a time.
                mini_boss foe = mini_boss_for_room(room);
                if(wave == 0)
                {
                    for(int i = 0; i < (foe.pair ? 2 : 1); ++i)
                    {
                        int before = _enemies.size();
                        add_enemy(i ? foe.second : foe.kind, random_spawn());
                        if(_enemies.size() > before) crown(_enemies.back(), mini_boss_hp(foe.pair));
                    }
                }
                for(int i = 0; i < (wave == 0 ? 1 : 3) + act_of_room(room) / 3; ++i)
                {
                    add_enemy(i % 2 ? enemy_kind::imp : wave == 1 ? enemy_kind::bramble : enemy_kind::glob, random_spawn());
                }
                if(wave > 0 && room > rooms_per_act) add_enemy(enemy_kind::wraith, random_spawn());
                return;
            }

            int imps = bn::min(4 + (_depth - 1) / 7 + wave / 3 + heat() / 2, 8);
            int wraiths = wave == 0 ? 0 : bn::min((_depth + 1) / 5 + heat() / 3, 2);
            bool big_two = _depth >= 5 && wave % 2 == 1;    // a second big foe
            // Sir Scrape joins at 1-3: twice a room there to introduce him, once a room after.
            bool knight_wave = room > 2 * rooms_per_level && (wave == 2 || (wave == 0 && room <= 3 * rooms_per_level));

            for(int i = 0; i < imps; ++i)
            {
                enemy_kind kind = i % 3 == 0 ? enemy_kind::glob : enemy_kind::imp;
                if(i == 1 && (wave > 0 || room > 1)) kind = enemy_kind::bramble;
                if(i == imps - 1 && room >= 2) kind = enemy_kind::mauler;
                if(i == imps - 1 && room >= 3 && wave % 2 == 0) kind = enemy_kind::hurler;
                if(i == imps - 1 && room >= 3 && wave == 1) kind = enemy_kind::brood_glob;
                if(i == imps - 2 && big_two) kind = wave == 1 ? enemy_kind::hurler : enemy_kind::mauler;
                if(i == imps - 1 && knight_wave) kind = enemy_kind::sir_scrape;
                bool elite = room >= 2 && (wave == 1 || (wave == 3 && _depth >= 5)) && i == (imps > 3 ? 2 : 0);   // a small one, not the Mauler
                send_foe({ kind, elite });
            }

            for(int i = 0; i < wraiths; ++i)
            {
                send_foe({ enemy_kind::wraith, false });
            }
        }

        // Into the fight, or into the reserve when it's crowded already.
        void send_foe(const reserve_foe& foe)
        {
            if(alive_enemies() >= crowd_limit && ! _reserve.full())
            {
                _reserve.push_back(foe);
                return;
            }

            int before = _enemies.size();
            add_enemy(foe.kind, random_spawn());
            if(foe.kind == enemy_kind::sir_scrape && _enemies.size() == before)
            {
                add_enemy(enemy_kind::hurler, random_spawn());  // no room in memory for his drawings
            }
            if(foe.elite && _enemies.size() > before)
            {
                make_elite(_enemies.back());
            }
        }

        void send_reserve()
        {
            pace_probe.waiting = _reserve.size();
            if(_reserve_wait > 0) --_reserve_wait;
            if(_reserve.empty() || _reserve_wait > 0 || alive_enemies() >= crowd_limit) return;
            reserve_foe foe = _reserve.front();
            _reserve.erase(_reserve.begin());
            _reserve_wait = 20;
            send_foe(foe);
        }

        void update_arena_hazard(bool cleared)
        {
            // Interactive periodic arena hazards in Marsh (Spore Vent), Cavern (Stalactite),
            // Frostpeak (Glacial Geyser), and Ember Sanctum (Lava Geyser).
            level_biome act = level_biome_of(_room.current_shape());
            bool has_hazard = act != level_biome::forest && act != level_biome::desert;
            if(! has_hazard || cleared || _enemies.empty())
            {
                _hazard.reset();
                return;
            }

            if(! _hazard)
            {
                if(--_hazard_cd <= 0)
                {
                    _hazard_cd = 175 + _rng.get_int(0, 65);
                    // Spawn on clear floor near the hero/combat so you can dodge OR lure foes in!
                    bn::fixed ang = bn::fixed(_rng.get_int(0, 360));
                    bn::fixed_point cand = _pos + from_angle(ang, bn::fixed(24 + _rng.get_int(0, 36)));
                    if(_room.can_stand(cand, false))
                    {
                        bn::optional<bn::sprite_ptr> mk = bn::sprite_items::mauler_mark.create_sprite_optional(project(cand), 0);
                        if(mk)
                        {
                            mk->set_camera(_camera);
                            mk->set_z_order(995);
                            mk->set_blending_enabled(true);
                            _hazard.emplace(arena_hazard{ bn::move(*mk), cand, 54 });
                        }
                    }
                }
                return;
            }

            --_hazard->timer;
            // Pulse warning ring faster as eruption approaches
            int period = (_hazard->timer < 18) ? 3 : 6;
            _hazard->mark.set_visible((_hazard->timer / period) % 2 == 0);
            if(_hazard->timer <= 0)
            {
                bn::fixed_point hp_pos = _hazard->pos;
                _hazard.reset();
                _fx.spawn(fx_kind::burst, hp_pos, false, 4);
                _fx.spawn(fx_kind::step_dust, hp_pos, false, 2);
                bn::sound_items::sfx_boom.play_optional(0.6, 1.05, 0);
                _shake = bn::max(_shake, 5);

                // Damages BOTH enemies lured into the vent AND an unwary hero!
                constexpr int r = 24;
                for(enemy& e : _enemies)
                {
                    if(e.spawn > 0 || e.hp <= 0)
                    {
                        continue;
                    }
                    if(dist2(hp_pos, e.pos) < r * r)
                    {
                        if(knight_armored(e)) continue;
                        e.hp -= 6;
                        e.flash = 8;
                        if(! is_boss(e.kind))
                        {
                            e.knock = from_angle(angle_between(hp_pos, e.pos), bn::fixed(3.5));
                        }
                    }
                }
                if(_invuln == 0 && ! _motor.dashing() && dist2(hp_pos, _pos) < (r - 4) * (r - 4))
                {
                    hurt_hero();
                }
            }
        }

        bool finish_boss(int room)
        {
            bool final_boss = (room == rooms_per_run);
            _hazard.reset();
            _boss_bar.clear();
            _boss_name.clear();
            bn::string<36> msg;
            msg += boss_short_name_for_room(room);
            msg += " falls  +3 gems";
            show_banner(msg);
            find_gems(3);
            _toast_timer = 0;
            if(final_boss)
            {
                // The run ends here, so the Warden's cards go straight home.
                keep_card(roll_card(_gear_rng, depth_of_room(_current_room_num), _hand, 2));
                keep_card(roll_card(_gear_rng, depth_of_room(_current_room_num), _hand));
            }
            _run_embers += (final_boss ? 10 : 15) + heat() * 3;
            _run_camp_xp += final_boss ? 40 : 18;
            if(! final_boss)
            {
                // Rescuing Kael (playable companion) upon defeating Thornhide in Room 4!
                if(room == first_boss_room)
                {
                    save_data cur_save = load_save();
                    if((cur_save.rescued_mask & rescue_ash) == 0)
                    {
                        cur_save.rescued_mask |= rescue_ash;
                        store_save(cur_save);
                    }
                }
                // Mid-run biome bosses reward 2 cards (first Rare+) and 50% HP recovery before the next act.
                int heal = bn::max(30, _max_hp * 50 / 100);
                _hp = bn::min(_hp + heal, _max_hp);
                _hp_display = bn::max(_hp_display, _hp);
                drop_card(_pos, 0, 2);
                drop_card(_pos, 180);
                ++boss_probe.reward_drops;
            }
            refresh_hud();

            for(int i = 0; i < 120; ++i)
            {
                update_hero();
                update_pickups();
                update_loot_and_chest();
                update_camera();
                bn::core::update();
            }

            fade_to_black(30);
            _banner.clear();
            return true;
        }

        void burn_out()
        {
            clear_tor();
            clear_bow();
            // A card still showing hands its sprites back for the death & resurrection sequence.
            _card_face.reset();
            _card_icon.reset();
            _card_text.clear();
            _card_show = 0;
            cancel_combo();
            clear_stones();
            _return_knife.reset();
            _extra_throws.clear();
            _knife_chain.clear();
            _throw_tick = -1;
            throw_probe.stage = 0;
            throw_probe.chain_segments = 0;
            throw_probe.chain_length = 0;
            throw_probe.chain_bend = 0;
            bn::sound_items::sfx_boom.play_optional(0.6);
            _slashes.clear();
            _swing_tick = -1;
            _avatar.clear_effects();

            // Show the full Ancient Ember Dragon cutscene on the player's first defeat;
            // subsequent defeats use a snappy fade-to-black + brief text straight to Camp.
            const bool full_dragon = (_save.runs <= _save.wins);

            // Act 1: The hero falls to the ground while the entire dungeon world fades away into darkness.
            const int act1_frames = full_dragon ? 90 : 66;
            const int fade_start  = full_dragon ? 24 : 18;
            const int fade_len    = full_dragon ? 40 : 30;
            const int clear_frame = full_dragon ? 58 : 44;
            for(int i = 0; i < act1_frames; ++i)
            {
                int frame = combat_art::death_start + combat_art::pose_at(i, combat_art::death_ticks);
                _avatar.set_forced_frame(frame);
                combat_probe.death_frame = frame;
                combat_probe.hp = _hp;
                combat_probe.parts = 0;
                _avatar.set_hero_variant(_save.active_hero);
                _avatar.update(_motor, i >= clear_frame ? 0 : _tuning.dash_charges);

                if(i >= fade_start && i <= fade_start + fade_len)
                {
                    bn::bg_palettes::set_fade(bn::colors::black, bn::fixed(i - fade_start) / fade_len);
                }
                if(i == clear_frame)
                {
                    // Dissolve the entire world around the fallen hero, leaving only the hero in the void
                    _enemies.clear();
                    _projectiles.clear();
                    _thorns.clear();
                    _pickups.clear();
                    _props.clear();
                    _giant_tree_parts.clear();
                    _destructibles.clear();
                    _doors.clear();
                    _enemy_arrows.clear();
                    _dither_masks.clear();
                    _bolts.clear();
                    _knives.clear();
                    _flames.clear();
                    _bombs.clear();
                    _boomerangs.clear();
                    _birds.clear();
                    _spore_motes.clear();
                    _loot.clear();
                    _chest.reset();
                    _hazard.reset();
                    _hearts.clear();
                    _ember_hud.clear();
                    _level_hud.clear();
                    _boss_bar.clear();
                    _boss_name.clear();
                    _banner.clear();
                    _fx.clear();
                    _impacts.clear();
                    if(_canopy) _canopy->set_visible(false);
                }

                // Gently frame the fallen hero in the lower-center void
                bn::fixed_point want = project(_pos, 14) - bn::fixed_point(0, full_dragon ? 26 : 10);
                _cam_pos.set_x(_cam_pos.x() + (want.x() - _cam_pos.x()) / 8);
                _cam_pos.set_y(_cam_pos.y() + (want.y() - _cam_pos.y()) / 8);
                _camera.set_position(_cam_pos.x().round_integer(), _cam_pos.y().round_integer());
                bn::core::update();
            }

            if(! full_dragon)
            {
                // Fast resurrection path: brief atmospheric text in the dark, then fade straight to Camp.
                bn::bg_palettes::set_transparent_color(bn::colors::black);
                bn::bg_palettes::set_fade(bn::colors::black, 1);
                bn::vector<bn::sprite_ptr, 40> lines;
                menu::fonts fonts;
                static constexpr const char* quick_lines[4] = {
                    "The Ember Dragon recalls your soul...",
                    "A warm flame pulls you back to camp...",
                    "Your ember refuses to go out...",
                    "The hearth calls you home...",
                };
                _text.set_bg_priority(0);
                _text.set_center_alignment();
                menu::color_text(_text, fonts.tiers[4]);
                (void) _text.generate_optional(0, 44, quick_lines[_save.runs % 4], lines);
                bn::sound_items::sfx_ember.play_optional(0.55, 0.85, 0);

                for(int t = 0; t < 58; ++t)
                {
                    bn::core::update();
                    if(t > 14 && (bn::keypad::a_pressed() || bn::keypad::start_pressed()))
                    {
                        break;
                    }
                }

                fade_to_black(14);
                lines.clear();
                menu::plain_text(_text);
                _text.set_bg_priority(1);
                return;
            }

            // Act 2: The Ancient Ember Dragon emerges from the darkness to grant another chance at life.
            bn::bg_palettes::set_transparent_color(bn::colors::black);
            bn::bg_palettes::set_fade(bn::colors::black, 1);
            bn::optional<bn::regular_bg_ptr> dragon_bg = bn::regular_bg_items::bg_dragon_resurrect.create_bg_optional(8, 48);
            if(dragon_bg)
            {
                dragon_bg->set_priority(3);
                dragon_bg->set_z_order(-1);  // covers dungeon BG3, sits cleanly behind fallen hero!
            }

            // Rising golden embers floating around the fallen hero
            struct res_spark
            {
                bn::sprite_ptr spr;
                bn::fixed x, y, vy;
            };
            bn::vector<res_spark, 6> sparks;
            static constexpr int sx_init[6] = { -28, -16, -5, 7, 18, 29 };
            for(int k = 0; k < 6; ++k)
            {
                bn::fixed sy = bn::fixed(36 - (k * 9) % 28);
                if(auto sp = bn::sprite_items::ember.create_sprite_optional(sx_init[k], sy))
                {
                    sp->set_bg_priority(0);
                    sp->set_z_order(-1001);
                    sparks.push_back(res_spark{ bn::move(*sp), bn::fixed(sx_init[k]), sy, bn::fixed(0.45) + bn::fixed(k % 3) * bn::fixed(0.18) });
                }
            }

            bn::vector<bn::sprite_ptr, 56> lines;
            menu::fonts fonts;
            struct dragon_script
            {
                const char* p1_a;
                const char* p1_b;
                const char* p2_a;
                const char* p2_b;
            };
            static constexpr dragon_script scripts[3] = {
                {
                    "I pull your soul from the dark.",
                    "My ember still binds you to life.",
                    "Return to camp, little spark.",
                    "Rise again and face the fire!",
                },
                {
                    "Death shall not keep your soul.",
                    "I breathe my flame back into you.",
                    "Go back to the hearth and rest.",
                    "Gather your strength... try again!",
                },
                {
                    "Your soul is mine to safeguard.",
                    "Not yet may your light fade out.",
                    "Wake once more by the campfire.",
                    "Try again, and kindle the ash!",
                },
            };
            const dragon_script& sc = scripts[_save.runs % 3];
            _text.set_bg_priority(0);
            _text.set_center_alignment();

            auto draw_dragon_page = [&](const char* a, const char* b)
            {
                lines.clear();
                menu::color_text(_text, fonts.tiers[4]);
                (void) _text.generate_optional(0, 40, "THE EMBER DRAGON", lines);
                menu::plain_text(_text);
                (void) _text.generate_optional(0, 54, a, lines);
                (void) _text.generate_optional(0, 67, b, lines);
            };

            auto tick_sparks = [&](int t)
            {
                for(int k = 0; k < sparks.size(); ++k)
                {
                    sparks[k].y -= sparks[k].vy;
                    if(sparks[k].y < -20) sparks[k].y = 42;
                    sparks[k].spr.set_position(sparks[k].x + ((t / 8 + k) % 2), sparks[k].y);
                }
            };

            // Page 1: The Dragon saves your soul from darkness
            for(int t = 0; t < 110; ++t)
            {
                if(t <= 32)
                {
                    bn::bg_palettes::set_fade(bn::colors::black, bn::fixed(32 - t) / 32);
                }
                if(t == 22)
                {
                    bn::sound_items::sfx_ember.play_optional(0.55, 0.75, 0);
                    draw_dragon_page(sc.p1_a, sc.p1_b);
                }
                tick_sparks(t);
                bn::core::update();
                if(t > 38 && (bn::keypad::a_pressed() || bn::keypad::start_pressed()))
                {
                    bn::sound_items::sfx_select.play_optional(0.45);
                    break;
                }
            }

            // Page 2: The Dragon sends you back to Camp to try again
            bn::bg_palettes::set_fade(bn::colors::black, 0);
            draw_dragon_page(sc.p2_a, sc.p2_b);
            bn::sound_items::sfx_ember.play_optional(0.45, 0.9, 0);
            for(int t = 0; t < 95; ++t)
            {
                tick_sparks(t + 110);
                bn::core::update();
                if(t > 20 && (bn::keypad::a_pressed() || bn::keypad::start_pressed()))
                {
                    break;
                }
            }

            // Act 3: Resurrection blaze — hero rises back up in golden fire and returns to Camp!
            bn::sound_items::sfx_ember.play_optional(0.9, 1.15, 0);
            for(int r = 0; r < 28; ++r)
            {
                // Reverse collapse poses so hero rises back to their feet
                int rev = bn::max(0, 80 - r * 3);
                int frame = (r < 20) ? (combat_art::death_start + combat_art::pose_at(rev, combat_art::death_ticks)) : 0;
                _avatar.set_forced_frame(frame);
                _avatar.update(_motor, 0);

                for(int k = 0; k < sparks.size(); ++k)
                {
                    sparks[k].y -= sparks[k].vy * 3;
                    sparks[k].spr.set_position(sparks[k].x, sparks[k].y);
                }
                bn::fixed flare = bn::fixed(r) / 27;
                bn::bg_palettes::set_fade(bn::colors::white, flare);
                bn::sprite_palettes::set_fade(bn::colors::white, flare);
                bn::core::update();
            }

            lines.clear();
            sparks.clear();
            dragon_bg.reset();
            menu::plain_text(_text);
            _text.set_bg_priority(1);
            fade_to_black(18);
        }

        // ---------------------------------------------------------------- boons

        bn::sprite_ptr boon_icon(boon_id id, int x, int y)
        {
            if(id == boon_id::cinder_bomb)
            {
                return bn::sprite_items::vfx_gadgets.create_sprite(x, y, 0);
            }
            if(id == boon_id::volt_boomerang)
            {
                return bn::sprite_items::vfx_gadgets.create_sprite(x, y, 2);
            }
            if(id == boon_id::ember_flock)
            {
                return bn::sprite_items::vfx_nature.create_sprite(x, y, 0);
            }
            if(id == boon_id::spore_ring)
            {
                return bn::sprite_items::vfx_nature.create_sprite(x, y, 2);
            }
            if(int(id) <= int(boon_id::ember_wake))
            {
                return bn::sprite_items::boons.create_sprite(x, y, int(id));
            }

            flame source = boon_info(id).source;
            int frame = source == flame::cinder ? 0 : source == flame::spark ? 1 : 2;
            return bn::sprite_items::flame_icons.create_sprite(x, y, frame);
        }

        // The playtest boon screens take turns.
        reward_kind debug_reward()
        {
            constexpr reward_kind cycle[] = { reward_kind::cinder, reward_kind::spark, reward_kind::stoke, reward_kind::hearth };
            return cycle[_debug_reward++ % 4];
        }

        // Up to 3 choices from a reward door. Stoke levels up a boon already held.
        void choose_boon(reward_kind kind)
        {
            // The game resumes in the same frame the pick is confirmed, so
            // that A press would otherwise also swing the sword.
            _menu_press = true;
            // A card still flipping gives its sprites back to the menu.
            _card_face.reset();
            _card_icon.reset();
            _card_text.clear();
            _card_show = 0;
            boon_offer options[3];
            bool stoke = kind == reward_kind::stoke;
            int count = stoke ? _book.roll_stoke(_rng, options) : _book.roll_offers(_rng, kind, heat(), options);

            if(count == 0)
            {
                if(stoke)
                {
                    choose_boon(reward_kind::hearth);
                }
                else
                {
                    _run_embers += 10;      // nothing left to learn
                    refresh_hud();
                }

                return;
            }

            dim_bg(0.62);
            combat_probe.reward_count = count;
            for(int i = 0; i < 3; ++i) combat_probe.reward_ids[i] = i < count ? int(options[i].id) : -1;

            // Clear streak & room banner sprites so the 3 stacked boon plaques have full VRAM headroom.
            _streak_sprites.clear();
            _banner.clear();
            kill_streak.glyphs = 0;
            bn::core::update();

            // Elemental BG palettes for Cinder (fiery amber trim) and Spark (electric cyan trim)
            static constexpr bn::color cinder_bg_colors[16] = {
                bn::color(31,  0, 31), bn::color( 2,  1,  2), bn::color( 4,  2,  3), bn::color( 5,  3,  4),
                bn::color( 7,  4,  5), bn::color( 3,  1,  2), bn::color(11,  6,  6), bn::color(18,  8,  4),
                bn::color(25, 12,  5), bn::color(30, 19,  8), bn::color(31, 26, 15), bn::color( 8,  4,  5),
                bn::color(14,  7,  5), bn::color( 4,  3,  4), bn::color( 8,  6,  6), bn::color(31, 31, 31),
            };
            static constexpr bn::color spark_bg_colors[16] = {
                bn::color(31,  0, 31), bn::color( 1,  2,  4), bn::color( 2,  3,  6), bn::color( 3,  5,  9),
                bn::color( 5,  7, 12), bn::color( 1,  2,  5), bn::color( 7, 10, 14), bn::color( 8, 15, 20),
                bn::color(10, 22, 27), bn::color(16, 27, 30), bn::color(24, 30, 31), bn::color( 5,  8, 13),
                bn::color( 7, 12, 16), bn::color( 3,  4,  7), bn::color( 6,  9, 13), bn::color(31, 31, 31),
            };
            static constexpr bn::bg_palette_item cinder_bg_pal(cinder_bg_colors, bn::bpp_mode::BPP_4);
            static constexpr bn::bg_palette_item spark_bg_pal(spark_bg_colors, bn::bpp_mode::BPP_4);

            bn::optional<bn::regular_bg_ptr> plaque_bg = bn::regular_bg_items::menu_boon_bg.create_bg_optional(8, 48);
            if(plaque_bg)
            {
                plaque_bg->set_priority(0);
                if(kind == reward_kind::cinder)      plaque_bg->set_palette(cinder_bg_pal);
                else if(kind == reward_kind::spark)  plaque_bg->set_palette(spark_bg_pal);
            }

            _text.set_bg_priority(0);
            menu::fonts fonts;
            constexpr int plaque_y[3] = { -33, 7, 47 };
            constexpr int icon_x = -87;

            bn::vector<bn::sprite_ptr, 3> icons;
            for(int i = 0; i < count; ++i)
            {
                icons.push_back(boon_icon(options[i].id, icon_x, plaque_y[i]));
                icons.back().set_bg_priority(0);
                icons.back().set_z_order(-1002);
                icons.back().set_double_size_mode(bn::sprite_double_size_mode::ENABLED);
            }

            bn::vector<bn::sprite_ptr, 8> title;
            _text.set_center_alignment();
            menu::plain_text(_text);
            (void) _text.generate_optional(0, -66,
                stoke ? "Stoke a Boon" :
                kind == reward_kind::cinder ? "Cinder Boon" :
                kind == reward_kind::spark  ? "Spark Boon"  : "Hearth Boon", title);

            bn::vector<bn::sprite_ptr, 96> labels;
            int selected = count / 2;
            menu::hand_cursor cursor(-111, plaque_y[selected] + 2, 0);
            bool dirty = true;
            bool cleared = false;

            auto draw_plaque_text = [&](int i, bool is_sel)
            {
                const boon_offer& offer = options[i];
                const boon_def& def = boon_info(offer.id);
                int held = _book.level(offer.id);
                int next_lvl = def.max_level > 0 ? bn::min(held + offer.levels, int(def.max_level)) : 1;
                bool is_new = (held == 0 && def.max_level > 0);
                bool is_max = (def.max_level > 1 && next_lvl >= int(def.max_level));
                int py = plaque_y[i];

                // Top-left: Boon Name (gold on MAX! / Duo, sky-blue on Lv upgrade, emerald on NEW!)
                _text.set_left_alignment();
                if(is_sel)
                {
                    int c = (is_max || def.source == flame::duo) ? 4 : is_new ? 1 : 2;
                    menu::color_text(_text, fonts.tiers[c]);
                }
                else
                {
                    menu::plain_text(_text);
                }
                (void) _text.generate_optional(-70, py - 8, def.name, labels);

                // Top-right: NEW! / Lv 2 / MAX! badge
                _text.set_right_alignment();
                bn::string<16> tag;
                if(def.max_level == 0)
                {
                    tag = "Heal";
                }
                else if(is_new)
                {
                    tag = "NEW!";
                }
                else if(is_max)
                {
                    tag = "MAX!";
                }
                else
                {
                    tag = "Lv ";
                    tag += bn::to_string<4>(next_lvl);
                }
                if(is_new || is_max) menu::color_text(_text, fonts.tiers[4]);
                else if(is_sel)      menu::color_text(_text, fonts.tiers[2]);
                else                 menu::color_text(_text, fonts.dim);
                (void) _text.generate_optional(108, py - 8, tag, labels);

                // Bottom-left: Tangible per-level evolution description!
                _text.set_left_alignment();
                if(is_sel) menu::plain_text(_text);
                else       menu::color_text(_text, fonts.dim);

                boon_id holder = def.slot == boon_slot::passive ? boon_id::count : _book.slot_holder(def.slot);
                if(is_sel && holder != boon_id::count && holder != offer.id)
                {
                    bn::string<36> rep = "Replaces ";
                    rep += boon_info(holder).name;
                    (void) _text.generate_optional(-70, py + 7, rep, labels);
                }
                else
                {
                    (void) _text.generate_optional(-70, py + 7, boon_level_desc(offer.id, next_lvl), labels);
                }
            };

            for(int frame = 0;; ++frame)
            {
                if(dirty && ! cleared)
                {
                    labels.clear();
                    cleared = true;
                }
                else if(dirty)
                {
                    dirty = false;
                    cleared = false;
                    // Draw selected plaque first so it ALWAYS gets priority on crowded screens
                    draw_plaque_text(selected, true);
                    for(int i = 0; i < count; ++i)
                    {
                        if(i != selected) draw_plaque_text(i, false);
                    }
                    menu::plain_text(_text);
                    cursor.point_at(-111, plaque_y[selected] + 2);
                }

                cursor.update();
                for(int i = 0; i < icons.size(); ++i)
                {
                    bool is_sel = (i == selected);
                    int bob = is_sel ? ((frame / 10) % 2) : 0;
                    icons[i].set_y(plaque_y[i] - bob);
                    icons[i].set_scale(is_sel ? bn::fixed(1.12) : bn::fixed(1.0));
                }

                if(bn::keypad::up_pressed() || bn::keypad::left_pressed())
                {
                    selected = (selected + count - 1) % count;
                    dirty = true;
                    bn::sound_items::sfx_select.play_optional(0.45);
                }
                else if(bn::keypad::down_pressed() || bn::keypad::right_pressed())
                {
                    selected = (selected + 1) % count;
                    dirty = true;
                    bn::sound_items::sfx_select.play_optional(0.45);
                }
                else if(frame > 15 && bn::keypad::a_pressed())
                {
                    take_boon(options[selected]);
                    bn::sound_items::sfx_ember.play_optional(0.85);
                    for(int pop = 0; pop < 6; ++pop)
                    {
                        if(selected < icons.size())
                        {
                            icons[selected].set_scale(bn::fixed(1.15) + bn::fixed(pop) * bn::fixed(0.05));
                        }
                        bn::core::update();
                    }
                    break;
                }

                bn::core::update();
            }

            menu::plain_text(_text);
            _text.set_center_alignment();
            _text.set_bg_priority(1);
            plaque_bg.reset();
            dim_bg(0);
            combat_probe.reward_count = 0;
            refresh_hud();
        }

        void take_boon(const boon_offer& offer)
        {
            int gained = 0;
            _book.take(offer.id, offer.levels, gained);

            for(int i = 0; i < gained; ++i)
            {
                apply_boon(int(offer.id));
            }

            sync_boon_levels();
            sync_knives();
            sync_flock_and_spores();
        }

        void sync_boon_levels()
        {
            // Slot boons can push each other out, so levels come from the book.
            _lightning_lvl = _book.level(boon_id::stormcall);
            _knife_lvl = _book.level(boon_id::phantom_knives);
            _flame_lvl = _book.level(boon_id::ember_wake);
            _bomb_lvl = _book.level(boon_id::cinder_bomb);
            _boom_lvl = _book.level(boon_id::volt_boomerang);
            _flock_lvl = _book.level(boon_id::ember_flock);
            _spore_lvl = _book.level(boon_id::spore_ring);
        }

        void apply_boon(int index)
        {
            switch(index)
            {
            case 0:
                ++_damage;
                break;

            case 1:
                _tuning.run_speed_x100 += 18;
                break;

            case 2:
                _max_hp = bn::min(999, _max_hp + 20);
                _hp = bn::min(_hp + 20, _max_hp);
                _hp_display = bn::max(_hp_display, _hp);
                break;

            case 3:
                _tuning.recharge_frames = bn::max(_tuning.recharge_frames * 3 / 4, 6);
                break;

            case 4:
                break; // Slash size is derived from the book's two earned ranks.

            case 5:
                _hp = _max_hp;
                _hp_display = _hp;
                break;

            default:
                break;  // Flame boons read their levels from _book
            }
        }

        // --------------------------------------------------------------- flames

        void add_burn(enemy& e, int stacks)
        {
            if(stacks <= 0 || e.hp <= 0 || knight_armored(e))
            {
                return;
            }

            if(! e.status.burn)
            {
                e.status.burn_timer = first_burn_tick;  // catches fast, then burns steadily
            }

            e.status.burn = uint8_t(bn::min(e.status.burn + stacks, max_burn));
        }

        void add_charge(enemy& e, int stacks)
        {
            if(stacks <= 0 || e.hp <= 0 || e.status.overload_cool || knight_armored(e))
            {
                return;
            }

            e.status.charge = uint8_t(bn::min(e.status.charge + stacks, overload_charge));
        }

        void flame_damage(enemy& e, int amount, int flash, bool applied_status = false)
        {
            if(knight_armored(e) && !applied_status) return;
            e.hp -= amount * 2;     // boon numbers are in the old, half-size units
            e.flash = bn::max(e.flash, flash);
        }

        void on_strike_hit(enemy& e)
        {
            add_burn(e, _book.strike_burn());
            add_charge(e, _book.strike_charge());
        }

        void bolt_at(const bn::fixed_point& pos)
        {
            if(_bolts.full())
            {
                return;
            }

            if(! fx_room(bn::sprite_items::vfx_lightning))
            {
                return;
            }

            bn::sprite_ptr spr = bn::sprite_items::vfx_lightning.create_sprite(project(pos, 28), 0);
            spr.set_camera(_camera);
            spr.set_z_order(depth_z(pos) - 5);
            _bolts.push_back(lightning_bolt{ bn::move(spr), pos, 12 });
        }

        // A fully Charged foe overloads: lightning strikes it and leaps to its
        // nearest neighbours, charging them in turn (chain reactions in crowds).
        void overload(enemy& source)
        {
            source.status.charge = 0;
            source.status.overload_cool = 20;
            ++flame_probe.overloads;
            int damage = _book.overload_damage();
            int firestorm = _book.level(boon_id::firestorm);
            bolt_at(source.pos);
            flame_damage(source, damage, 8, true);
            add_burn(source, firestorm);
            const enemy* struck[5] = { &source };
            int struck_count = 1;

            for(int jump = 0; jump < _book.overload_jumps() && struck_count < 5; ++jump)
            {
                enemy* best = nullptr;
                bn::fixed best_d2 = 72 * 72;

                for(enemy& e : _enemies)
                {
                    bool seen = false;

                    for(int i = 0; i < struck_count; ++i)
                    {
                        seen |= struck[i] == &e;
                    }

                    bn::fixed d2 = dist2(source.pos, e.pos);

                    if(! seen && e.spawn == 0 && e.hp > 0 && d2 < best_d2)
                    {
                        best_d2 = d2;
                        best = &e;
                    }
                }

                if(! best)
                {
                    break;
                }

                struck[struck_count++] = best;
                ++flame_probe.jumps;
                bolt_at(best->pos);
                flame_damage(*best, damage, 8);
                add_burn(*best, firestorm);
                add_charge(*best, 1);
            }

            _shake = bn::max(_shake, 4);
            bn::sound_items::sfx_boom.play_optional(0.4, 2.0, 0);
        }

        // Burn ticks, Charge overloads, Thunder Dash and Flashpoint, once a frame.
        void update_flames()
        {
            if(_motor.dash_started())
            {
                _dash_serial = _dash_serial % 255 + 1;
            }

            int dash_charge = _motor.dashing() ? _book.dash_charge() : 0;
            flame_probe.dash_frames += _motor.dashing();
            bool firestorm = _book.has(boon_id::firestorm);
            int overloads = 0;

            for(enemy& e : _enemies)
            {
                enemy_status& s = e.status;

                if(e.spawn > 0)
                {
                    continue;
                }

                if(e.hp <= 0)
                {
                    if(! s.dead)
                    {
                        s.dead = true;

                        // A Charged foe discharges as it dies: Spark kills chain.
                        if(s.charge)
                        {
                            overload(e);
                        }

                        int spread = s.burn ? _book.flashpoint_burn(s.burn) : 0;

                        if(spread)
                        {
                            int reach = 40 + _book.level(boon_id::flashpoint) * 8;
                            ++flame_probe.flashpoints;
                            _fx.spawn(fx_kind::burst, e.pos, false, 2);
                            bn::sound_items::sfx_boom.play_optional(0.35, 1.4, 0);

                            for(enemy& other : _enemies)
                            {
                                if(&other != &e && other.spawn == 0 && dist2(other.pos, e.pos) < reach * reach)
                                {
                                    add_burn(other, spread);
                                }
                            }
                        }
                    }

                    continue;
                }

                if(s.overload_cool)
                {
                    --s.overload_cool;
                }

                if(dash_charge && s.dash_mark != _dash_serial)
                {
                    int touch = radius(e.kind) + 18;

                    if(dist2(e.pos, _pos) < touch * touch)
                    {
                        s.dash_mark = uint8_t(_dash_serial);
                        add_charge(e, dash_charge);
                        ++flame_probe.dash_charges;
                        _fx.spawn(fx_kind::sparks, e.pos, false, 2);
                    }
                }

                if(s.burn && --s.burn_timer == 0)
                {
                    flame_damage(e, _book.burn_damage(s.burn), 4, true);
                    --s.burn;
                    ++flame_probe.burn_ticks;
                    s.burn_timer = uint8_t(_book.burn_period());
                    _fx.spawn(fx_kind::sparks, e.pos, false, 3);

                    if(firestorm)
                    {
                        add_charge(e, 1);
                    }
                }

                if(s.charge >= overload_charge && e.hp > 0 && overloads < 2)
                {
                    ++overloads;
                    overload(e);
                }
            }
        }

        // ------------------------------------------------------------- powerups

        void sync_flock_and_spores()
        {
            int want_birds = (_flock_lvl == 0) ? 0 : (_flock_lvl == 1 ? 3 : 5);
            while(_birds.size() > want_birds) _birds.pop_back();
            while(_birds.size() < want_birds)
            {
                if(auto spr = bn::sprite_items::vfx_nature.create_sprite_optional(project(_pos, 22), 0))
                {
                    spr->set_camera(_camera);
                    spr->set_z_order(depth_z(_pos) - 4);
                    _birds.push_back(flock_bird_obj{ bn::move(*spr), _pos, bn::fixed_point(0, 0), 0, 0 });
                }
                else break;
            }

            int want_spores = (_spore_lvl > 0) ? 6 : 0;
            while(_spore_motes.size() > want_spores) _spore_motes.pop_back();
            while(_spore_motes.size() < want_spores)
            {
                if(auto spr = bn::sprite_items::vfx_nature.create_sprite_optional(project(_pos, 8), 2))
                {
                    spr->set_camera(_camera);
                    spr->set_z_order(depth_z(_pos) + 1);
                    spr->set_blending_enabled(true);
                    _spore_motes.push_back(bn::move(*spr));
                }
                else break;
            }
        }

        // Orbiting knives before the extra ones.
        [[nodiscard]] int base_knives() const
        {
            return _knife_lvl > 0 ? bn::min(1 + _knife_lvl, 4) : 0;
        }

        void sync_knives()
        {
            int want = _knife_lvl > 0 ? base_knives() + _cards.projectiles : 0;
            while(_knives.size() < want && fx_room(bn::sprite_items::vfx_knife))
            {
                bn::sprite_ptr spr = bn::sprite_items::vfx_knife.create_sprite(project(_pos, 14), 0);
                spr.set_camera(_camera);
                spr.set_z_order(depth_z(_pos) - 2);
                _knives.push_back(phantom_knife{ bn::move(spr), _pos, bn::fixed_point(), 0, 0, 0 });
            }
        }

        void spawn_lightning_at(enemy& target)
        {
            if(knight_armored(target)) return;
            if(_bolts.full())
            {
                return;
            }
            target.hp -= 2 * (1 + _lightning_lvl);
            target.flash = 8;
            add_burn(target, _book.level(boon_id::firestorm));
            if(fx_room(bn::sprite_items::vfx_lightning))
            {
                bn::sprite_ptr spr = bn::sprite_items::vfx_lightning.create_sprite(project(target.pos, 28), 0);
                spr.set_camera(_camera);
                spr.set_z_order(depth_z(target.pos) - 5);
                _bolts.push_back(lightning_bolt{ bn::move(spr), target.pos, 12 });
            }
            _shake = bn::max(_shake, 4);
            bn::sound_items::sfx_boom.play_optional(0.45, 1.9, 0);
        }

        void trigger_stormcall(const bn::fixed_point& origin, const enemy* skip)
        {
            if(_lightning_lvl <= 0 || _lightning_cd > 0)
            {
                return;
            }
            _lightning_cd = bn::max(26 - _lightning_lvl * 5, 10);

            int max_strikes = bn::min(1 + _lightning_lvl, 3);
            const enemy* hit_list[3] = { nullptr, nullptr, nullptr };
            int hits = 0;

            for(int s = 0; s < max_strikes; ++s)
            {
                enemy* best = nullptr;
                bn::fixed best_d2 = 88 * 88;
                for(enemy& e : _enemies)
                {
                    if(e.spawn > 0 || e.hp <= 0 || &e == skip)
                    {
                        continue;
                    }
                    bool already = false;
                    for(int h = 0; h < hits; ++h)
                    {
                        if(hit_list[h] == &e)
                        {
                            already = true;
                            break;
                        }
                    }
                    if(already)
                    {
                        continue;
                    }
                    bn::fixed d2 = dist2(origin, e.pos);
                    if(d2 < best_d2)
                    {
                        best_d2 = d2;
                        best = &e;
                    }
                }
                if(! best)
                {
                    break;
                }
                hit_list[hits++] = best;
                spawn_lightning_at(*best);
            }
        }

        void update_powerups()
        {
            if(_lightning_cd > 0)
            {
                --_lightning_cd;
            }
            if(_knife_launch_cd > 0)
            {
                --_knife_launch_cd;
            }
            if(_flame_drop_cd > 0)
            {
                --_flame_drop_cd;
            }

            // 1) Dash triggers: Stormcall dash strike + Ember Wake fire trail
            if(_motor.dashing())
            {
                if(_lightning_lvl > 0 && _lightning_cd == 0)
                {
                    trigger_stormcall(_pos, nullptr);
                }
                if(_flame_lvl > 0 && _flame_drop_cd == 0 && ! _flames.full() &&
                   fx_room(bn::sprite_items::vfx_flame))
                {
                    _flame_drop_cd = 4;
                    bn::sprite_ptr spr = bn::sprite_items::vfx_flame.create_sprite(project(_pos, 4), 0);
                    spr.set_camera(_camera);
                    spr.set_z_order(992);
                    _flames.push_back(ember_pool{ bn::move(spr), _pos, 105 + _flame_lvl * 30, 0 });
                }
            }

            // 2) Update active Stormcall lightning bolts (3-frame animation)
            for(auto it = _bolts.begin(); it != _bolts.end();)
            {
                --it->timer;
                int frame = it->timer > 8 ? 0 : it->timer > 4 ? 1 : 2;
                set_frame(it->sprite, bn::sprite_items::vfx_lightning, frame);
                if(it->timer <= 0)
                {
                    it = _bolts.erase(it);
                }
                else
                {
                    ++it;
                }
            }

            // 3) Update orbiting & auto-seeking Phantom Knives
            int n_knives = _knives.size();
            if(n_knives > 0)
            {
                bn::fixed base_ang = bn::fixed((_walk_tick * 5) % 360);
                for(int i = 0; i < n_knives; ++i)
                {
                    phantom_knife& k = _knives[i];
                    if(k.state == 0)
                    {
                        bn::fixed ang = base_ang + bn::fixed(i * (360 / n_knives));
                        if(ang >= 360)
                        {
                            ang -= 360;
                        }
                        bn::fixed_point off = from_angle(ang, 18);
                        k.pos = _pos + off;
                        k.sprite.set_position(project(k.pos, 14));
                        set_frame(k.sprite, bn::sprite_items::vfx_knife, 0);
                        fly_z(k.sprite, depth_z(k.pos) - 2);
                        bn::fixed rot = ang + 90;
                        if(rot >= 360)
                        {
                            rot -= 360;
                        }
                        k.sprite.set_rotation_angle(rot);

                        // Auto-launch at nearest enemy within 104 world units
                        if(_knife_launch_cd == 0)
                        {
                            enemy* best = nullptr;
                            bn::fixed best_d2 = 104 * 104;
                            for(enemy& e : _enemies)
                            {
                                if(e.spawn > 0 || e.hp <= 0)
                                {
                                    continue;
                                }
                                bn::fixed d2 = dist2(k.pos, e.pos);
                                if(d2 < best_d2)
                                {
                                    best_d2 = d2;
                                    best = &e;
                                }
                            }
                            if(best)
                            {
                                bn::fixed to_e = angle_between(k.pos, best->pos);
                                k.vel = from_angle(to_e, bn::fixed(4.2));
                                k.state = 1;
                                k.timer = 26;
                                _knife_launch_cd = bn::max(38 - _knife_lvl * 7, 14);
                                bn::fixed_point s0 = project(k.pos, 14);
                                bn::fixed_point s1 = project(best->pos, 14);
                                bn::fixed sang = bn::degrees_atan2(-(s1.y() - s0.y()).round_integer(), (s1.x() - s0.x()).round_integer());
                                if(sang < 0) sang += 360;
                                if(sang >= 360) sang = 0;
                                k.sprite.set_rotation_angle(sang);
                                set_frame(k.sprite, bn::sprite_items::vfx_knife, 1);
                                bn::sound_items::sfx_slash.play_optional(0.35, 1.8, 0);
                            }
                        }
                    }
                    else
                    {
                        k.pos += k.vel;
                        --k.timer;
                        k.sprite.set_position(project(k.pos, 14));
                        fly_z(k.sprite, depth_z(k.pos) - 2);

                        bool hit = _room.blocks_projectile(k.pos);
                        for(enemy& e : _enemies)
                        {
                            if(e.spawn > 0 || e.hp <= 0)
                            {
                                continue;
                            }
                            if(within(k.pos, e.pos, radius(e.kind) + 8))
                            {
                                if(knight_armored(e)) continue;
                                e.hp -= shot_hit(2 + _knife_lvl, i >= base_knives());
                                e.flash = 6;
                                bn::sound_items::sfx_hit.play_optional(0.45, 1.4, 0);
                                hit = true;
                                break;
                            }
                        }
                        if(hit || k.timer <= 0)
                        {
                            k.state = 0;
                        }
                    }
                }
            }

            extra_probe.knives = n_knives;
            extra_probe.bonus = _cards.projectiles;
            extra_probe.damage_pct = _gear[gear_stat::knife];
            extra_probe.peak_bombs = bn::max(extra_probe.peak_bombs, _bombs.size());
            extra_probe.peak_boomerangs = bn::max(extra_probe.peak_boomerangs, _boomerangs.size());

            // 4) Update Ember Wake ground flame pools
            for(auto it = _flames.begin(); it != _flames.end();)
            {
                --it->life;
                if(it->tick_cd > 0)
                {
                    --it->tick_cd;
                }
                set_frame(it->sprite, bn::sprite_items::vfx_flame, (it->life / 6) % 2);
                if(it->tick_cd == 0)
                {
                    for(enemy& e : _enemies)
                    {
                        if(e.spawn > 0 || e.hp <= 0)
                        {
                            continue;
                        }
                        if(within(it->pos, e.pos, 16))
                        {
                            if(knight_armored(e)) continue;
                            e.hp -= 2;
                            add_burn(e, _flame_lvl + 1);
                            e.flash = 5;
                            it->tick_cd = 18;
                            bn::sound_items::sfx_hit.play_optional(0.35, 1.2, 0);
                            break;
                        }
                    }
                }
                if(it->life <= 0)
                {
                    it = _flames.erase(it);
                }
                else
                {
                    ++it;
                }
            }

            // 5) Cinder Bomb: periodically auto-lobs arcing burning grenades at enemy clusters!
            if(_bomb_cd > 0) --_bomb_cd;
            if(_bomb_lvl > 0 && _bomb_cd == 0 && ! _bombs.full())
            {
                enemy* best = nullptr;
                bn::fixed best_d2 = 160 * 160;
                for(enemy& e : _enemies)
                {
                    if(e.spawn > 0 || e.hp <= 0) continue;
                    bn::fixed d2 = dist2(_pos, e.pos);
                    if(d2 < best_d2)
                    {
                        best_d2 = d2;
                        best = &e;
                    }
                }
                if(best)
                {
                    int toss_count = (_bomb_lvl >= 3) ? 2 : 1;
                    for(int n = 0; n < toss_count + _cards.projectiles && ! _bombs.full(); ++n)
                    {
                        // Extras give way when sprites run low.
                        if(n >= toss_count && ! fx_room(bn::sprite_items::vfx_gadgets, 2)) break;
                        bn::fixed_point tgt = best->pos;
                        if(n > 0)
                        {
                            tgt += from_angle(bn::fixed(_rng.get_int(360)), bn::fixed(24));
                        }
                        if(auto spr = bn::sprite_items::vfx_gadgets.create_sprite_optional(project(_pos, 16), 0))
                        {
                            if(auto sh = bn::sprite_items::shadow.create_sprite_optional(project(_pos, 2)))
                            {
                                spr->set_camera(_camera);
                                spr->set_z_order(depth_z(_pos) - 4);
                                sh->set_camera(_camera);
                                sh->set_z_order(998);
                                sh->set_blending_enabled(true);
                                _bombs.push_back(cinder_bomb_obj{ bn::move(*spr), bn::move(*sh), _pos, tgt, _pos, 0, 30, 16, n >= toss_count });
                            }
                        }
                    }
                    _bomb_cd = bn::max(140 - (_bomb_lvl - 1) * 26, 84);
                    bn::sound_items::sfx_slash.play_optional(0.35, 0.85, 0);
                }
            }
            for(auto it = _bombs.begin(); it != _bombs.end();)
            {
                ++it->tick;
                if(it->tick <= it->flight)
                {
                    bn::fixed t = bn::fixed(it->tick) / it->flight;
                    it->pos = it->start + (it->target - it->start) * t;
                    bn::fixed arc_z = bn::fixed(4 * 26) * t * (bn::fixed(1) - t);
                    it->sprite.set_position(project(it->pos, 8 + arc_z.round_integer()));
                    it->shadow.set_position(project(it->pos, 2));
                    fly_z(it->sprite, depth_z(it->pos) - 4);
                    set_frame(it->sprite, bn::sprite_items::vfx_gadgets, (it->tick / 6) % 2);
                    ++it;
                }
                else if(it->tick <= it->flight + it->fuse)
                {
                    it->pos = it->target;
                    it->sprite.set_position(project(it->pos, 8));
                    it->shadow.set_position(project(it->pos, 2));
                    it->sprite.set_z_order(depth_z(it->pos) - 2);
                    // Rapid sizzling hot-amber flash before detonation
                    set_frame(it->sprite, bn::sprite_items::vfx_gadgets, (it->tick / 3) % 2);
                    ++it;
                }
                else
                {
                    // BOOM! Fiery AoE blast with Burn + knockback
                    int blast_r = 40 + _bomb_lvl * 6;
                    int blast_dmg = 4 + _bomb_lvl;
                    for(enemy& e : _enemies)
                    {
                        if(e.spawn > 0 || e.hp <= 0) continue;
                        if(e.kind == enemy_kind::thornhide && e.state == 8) continue;
                        if(dist2(it->pos, e.pos) <= blast_r * blast_r)
                        {
                            if(knight_armored(e)) continue;
                            e.hp -= shot_hit(blast_dmg, it->half);
                            e.flash = 8;
                            add_burn(e, 2 + _bomb_lvl);
                            if(! is_boss(e.kind))
                            {
                                e.knock = from_angle(angle_between(it->pos, e.pos), bn::fixed(3.4));
                            }
                        }
                    }
                    _fx.spawn(fx_kind::burst, it->pos, false, 4);
                    if(! _flames.full())
                    {
                        if(auto fl = bn::sprite_items::vfx_flame.create_sprite_optional(project(it->pos, 8), 0))
                        {
                            fl->set_camera(_camera);
                            fl->set_z_order(depth_z(it->pos) + 1);
                            _flames.push_back(ember_pool{ bn::move(*fl), it->pos, 72, 10 });
                        }
                    }
                    bn::sound_items::sfx_boom.play_optional(0.75, 1.1, 0);
                    _shake = bn::max(_shake, 5);
                    it = _bombs.erase(it);
                }
            }

            // 6) Volt Boomerang: whips out crackling boomerangs that STUN + Charge and return to you!
            if(_boom_cd > 0) --_boom_cd;
            if(_boom_lvl > 0 && _boom_cd == 0 && ! _boomerangs.full())
            {
                enemy* best = nullptr;
                bn::fixed best_d2 = 160 * 160;
                for(enemy& e : _enemies)
                {
                    if(e.spawn > 0 || e.hp <= 0) continue;
                    bn::fixed d2 = dist2(_pos, e.pos);
                    if(d2 < best_d2)
                    {
                        best_d2 = d2;
                        best = &e;
                    }
                }
                if(best)
                {
                    bn::fixed base_ang = angle_between(_pos, best->pos);
                    int count = bn::min(_boom_lvl, 3);
                    // The last ones listed are the extras, so they fly widest.
                    static constexpr int spreads[5][5] = {
                        { 0, 0, 0, 0, 0 },
                        { -16, 16, 0, 0, 0 },
                        { 0, -24, 24, 0, 0 },
                        { -12, 12, -36, 36, 0 },
                        { 0, -24, 24, -48, 48 },
                    };
                    int total = count + _cards.projectiles;
                    for(int n = 0; n < total && ! _boomerangs.full(); ++n)
                    {
                        // Extras give way when sprites run low.
                        if(n >= count && ! fx_room(bn::sprite_items::vfx_gadgets, 1)) break;
                        bn::fixed ang = base_ang + spreads[total - 1][n];
                        if(ang < 0) ang += 360;
                        if(ang >= 360) ang -= 360;
                        if(auto spr = bn::sprite_items::vfx_gadgets.create_sprite_optional(project(_pos, 14), 2))
                        {
                            spr->set_camera(_camera);
                            spr->set_z_order(depth_z(_pos) - 3);
                            _boomerangs.push_back(volt_boomerang_obj{
                                bn::move(*spr), _pos, from_angle(ang, bn::fixed(4.5)), 0, false, ++_boom_pass_serial, n >= count });
                        }
                    }
                    _boom_cd = bn::max(125 - (_boom_lvl - 1) * 24, 76);
                    bn::sound_items::sfx_slash.play_optional(0.45, 1.6, 0);
                }
            }
            for(auto it = _boomerangs.begin(); it != _boomerangs.end();)
            {
                ++it->tick;
                if(! it->returning)
                {
                    it->pos += it->vel;
                    if(it->tick >= 24 || _room.blocks_projectile(it->pos))
                    {
                        it->returning = true;
                        it->pass_id = ++_boom_pass_serial;  // fresh pass can hit enemies again on return!
                    }
                }
                else
                {
                    bn::fixed to_hero = angle_between(it->pos, _pos);
                    bn::fixed_point desired = from_angle(to_hero, bn::fixed(4.8));
                    it->vel = bn::fixed_point(
                        it->vel.x() + (desired.x() - it->vel.x()) / 4,
                        it->vel.y() + (desired.y() - it->vel.y()) / 4);
                    it->pos += it->vel;
                }

                it->sprite.set_position(project(it->pos, 14));
                fly_z(it->sprite, depth_z(it->pos) - 3);
                set_frame(it->sprite, bn::sprite_items::vfx_gadgets, 2 + ((it->tick / 3) % 4));

                for(enemy& e : _enemies)
                {
                    if(e.spawn > 0 || e.hp <= 0) continue;
                    if(e.kind == enemy_kind::thornhide && e.state == 8) continue;
                    int r = radius(e.kind) + 10;
                    if(within(it->pos, e.pos, r))
                    {
                        // Several can overlap one foe, so remember the last 32
                        // passes, not just the newest.
                        int advance = it->pass_id - e.status.boom_pass;
                        if(advance > 0)
                        {
                            e.status.boom_hits = advance >= 32 ? 0 : e.status.boom_hits << advance;
                            e.status.boom_pass = it->pass_id;
                        }
                        int old = e.status.boom_pass - it->pass_id;
                        if(old >= 32 || (e.status.boom_hits >> old & 1)) continue;
                        e.status.boom_hits |= 1u << old;
                        if(knight_armored(e)) continue;
                        e.hp -= shot_hit(2 + _boom_lvl, it->half);
                        e.flash = 8;
                        add_charge(e, 1);
                        if(! is_boss(e.kind))
                        {
                            int stun = 42 + _boom_lvl * 12;
                            if(stun > e.status.stun_timer)
                            {
                                e.status.stun_timer = uint8_t(bn::min(stun, 120));
                            }
                        }
                        bn::sound_items::sfx_hit.play_optional(0.5, 1.5, 0);
                    }
                }

                bool caught = it->returning && (dist2(it->pos, _pos) <= 16 * 16 || it->tick >= 76);
                if(caught)
                {
                    it = _boomerangs.erase(it);
                }
                else
                {
                    ++it;
                }
            }

            // 7) Ember Flock: V-formation of glowing birds that follow behind you & swoop random foes!
            ++_nature_anim;
            if(! _birds.empty())
            {
                if(_motor.face_x() != 0 || _motor.face_y() != 0)
                {
                    bn::fixed target_h = bn::degrees_atan2(_motor.face_y(), _motor.face_x());
                    if(target_h < 0) target_h += 360;
                    bn::fixed diff = target_h - _flock_heading;
                    if(diff > 180) diff -= 360;
                    if(diff < -180) diff += 360;
                    _flock_heading += diff / 8;
                    if(_flock_heading < 0) _flock_heading += 360;
                    if(_flock_heading >= 360) _flock_heading -= 360;
                }

                if(_flock_cd > 0) --_flock_cd;
                if(_flock_cd == 0)
                {
                    // Pick a random living enemy in range
                    enemy* targets[12];
                    int t_count = 0;
                    for(enemy& e : _enemies)
                    {
                        if(e.spawn > 0 || e.hp <= 0) continue;
                        if(e.kind == enemy_kind::thornhide && e.state == 8) continue;
                        if(dist2(_pos, e.pos) <= 140 * 140 && t_count < 12)
                        {
                            targets[t_count++] = &e;
                        }
                    }
                    if(t_count > 0)
                    {
                        int launch_want = (_flock_lvl >= 3) ? 2 : 1;
                        int launched = 0;
                        for(flock_bird_obj& b : _birds)
                        {
                            if(b.state == 0 && launched < launch_want)
                            {
                                enemy* pick = targets[_rng.get_int(t_count)];
                                bn::fixed ang = angle_between(b.pos, pick->pos);
                                b.vel = from_angle(ang, bn::fixed(4.6));
                                b.state = 1;
                                b.timer = 32;
                                ++launched;
                            }
                        }
                        if(launched > 0)
                        {
                            _flock_cd = bn::max(68 - (_flock_lvl - 1) * 16, 34);
                            bn::sound_items::sfx_slash.play_optional(0.3, 1.9, 0);
                        }
                    }
                }

                bn::fixed back_ang = _flock_heading + 180;
                if(back_ang >= 360) back_ang -= 360;
                bn::fixed right_ang = _flock_heading + 90;
                if(right_ang >= 360) right_ang -= 360;
                bn::fixed_point back_dir = from_angle(back_ang, bn::fixed(1));
                bn::fixed_point side_dir = from_angle(right_ang, bn::fixed(1));

                for(int idx = 0; idx < _birds.size(); ++idx)
                {
                    flock_bird_obj& b = _birds[idx];
                    if(b.state == 0)
                    {
                        // True V-formation: idx 0 = apex behind hero, 1/2 = inner wings, 3/4 = outer wings
                        int rank = (idx == 0) ? 1 : ((idx + 1) / 2) + 1;
                        int side = (idx == 0) ? 0 : ((idx & 1) ? -1 : 1);
                        bn::fixed_point slot = _pos
                            + back_dir * (12 + rank * 12)
                            + side_dir * (side * (10 + (rank - 1) * 11));
                        bn::fixed_point prev_b = b.pos;
                        b.pos = bn::fixed_point(
                            b.pos.x() + (slot.x() - b.pos.x()) / 7,
                            b.pos.y() + (slot.y() - b.pos.y()) / 7);
                        bn::fixed_point scr_vel = project(b.pos) - project(prev_b);
                        if(bn::abs(scr_vel.x()) > bn::fixed(0.15))
                        {
                            b.sprite.set_horizontal_flip(scr_vel.x() < 0);
                        }
                        int flap = ((_nature_anim + idx * 5) / 8) % 2;
                        int bob = flap ? 2 : 0;
                        b.sprite.set_position(project(b.pos, 22 + bob));
                        fly_z(b.sprite, depth_z(b.pos) - 4);
                        set_frame(b.sprite, bn::sprite_items::vfx_nature, flap);
                    }
                    else
                    {
                        b.pos += b.vel;
                        --b.timer;
                        bn::fixed_point scr_vel = project(b.pos + b.vel) - project(b.pos);
                        if(bn::abs(scr_vel.x()) > bn::fixed(0.1))
                        {
                            b.sprite.set_horizontal_flip(scr_vel.x() < 0);
                        }
                        int flap = ((_nature_anim + idx * 3) / 4) % 2;
                        b.sprite.set_position(project(b.pos, 18));
                        fly_z(b.sprite, depth_z(b.pos) - 4);
                        set_frame(b.sprite, bn::sprite_items::vfx_nature, flap);

                        bool hit = _room.blocks_projectile(b.pos);
                        for(enemy& e : _enemies)
                        {
                            if(e.spawn > 0 || e.hp <= 0) continue;
                            if(e.kind == enemy_kind::thornhide && e.state == 8) continue;
                            int r = radius(e.kind) + 9;
                            if(within(b.pos, e.pos, r))
                            {
                                if(knight_armored(e)) continue;
                                e.hp -= shot_hit(2 + _flock_lvl);
                                e.flash = 6;
                                if(_flock_lvl >= 3) add_burn(e, 2);
                                bn::sound_items::sfx_hit.play_optional(0.4, 1.6, 0);
                                hit = true;
                                break;
                            }
                        }
                        if(hit || b.timer <= 0)
                        {
                            b.state = 0;  // bank smoothly back into V-formation!
                        }
                    }
                }
            }

            // 8) Spore Ring: bioluminescent mushroom aura that slows & ticks enemies inside!
            if(! _spore_motes.empty())
            {
                _spore_angle += bn::fixed(1.6);
                if(_spore_angle >= 360) _spore_angle -= 360;
                int spore_r = 40 + _spore_lvl * 10;  // 50 / 60 / 70 world units
                for(int i = 0; i < _spore_motes.size(); ++i)
                {
                    bn::fixed ang = _spore_angle + i * 60;
                    if(ang >= 360) ang -= 360;
                    bn::fixed_point mp = _pos + from_angle(ang, bn::fixed(spore_r));
                    _spore_motes[i].set_position(project(mp, 6 + (((_nature_anim / 10) + i) % 2)));
                    fly_z(_spore_motes[i], depth_z(mp) + 1);
                    set_frame(_spore_motes[i], bn::sprite_items::vfx_nature, 2 + (((_nature_anim / 12) + i) % 2));
                }

                if(_spore_tick_cd > 0) --_spore_tick_cd;
                bool do_tick = (_spore_tick_cd == 0);
                bool hit_any = false;
                for(enemy& e : _enemies)
                {
                    if(e.spawn > 0 || e.hp <= 0) continue;
                    if(dist2(_pos, e.pos) <= spore_r * spore_r)
                    {
                        e.status.slow_timer = 18;
                        if(do_tick && ! (e.kind == enemy_kind::thornhide && e.state == 8) && ! knight_armored(e))
                        {
                            e.hp -= (_spore_lvl >= 3) ? 2 : 1;
                            e.flash = 4;
                            hit_any = true;
                        }
                    }
                }
                if(do_tick && hit_any)
                {
                    _spore_tick_cd = bn::max(44 - _spore_lvl * 8, 20);
                }
            }
        }

        // ----------------------------------------------------------------- hero

#include "dof_run_tor.inc"

        bool sai_hero() const { return _save.active_hero == sai_art::variant; }
        bool rose_hero() const { return _save.active_hero == rose_art::variant; }
        bool wren_hero() const { return _save.active_hero == wren_art::variant; }

        void clear_bow()
        {
            _bow_arrows.clear();_bow_flashes.clear();_bow_fx_age=-1;
            if(wren_hero()) {_swing_tick=-1;_swing_stage=0;_attack_queued=false;}
            wren_art::probe.arrows=0;wren_art::probe.fx_parts=0;
        }

        void launch_bow(bool fan)
        {
            const dpad_dir& facing=dpad(_attack_x,_attack_y);
            bn::fixed_point dir(facing.wx,facing.wy);
            if(const enemy* target=throw_target(facing.screen_angle))
                if(angle_gap(screen_angle_of(target->pos-_pos),facing.screen_angle)<=20)
                    dir=from_angle(angle_between(_pos,target->pos),1);
            bn::fixed angle=angle_between(bn::fixed_point(),dir);
            int volley=++_bow_volley;
            constexpr int spread[]={-24,-12,0,12,24};
            // Extra arrows fly between the others, each its own volley so it can
            // hit a foe the main ones hit too.
            int main_count=fan?5:1;
            for(int i=0;i<main_count+_cards.projectiles;++i)
            {
                if(_bow_arrows.full()) break;
                int extra=i-main_count;
                bn::fixed turn=extra>=0?(extra?-7:7):fan?spread[i]:0;
                bn::fixed way=angle+turn;
                if(way<0) way+=360;
                if(way>=360) way-=360;
                bn::fixed_point velocity=from_angle(way,5);
                int sprite_angle=screen_angle_of(velocity);
                int frame=((sprite_angle*64+180)/360)%64;
                if(!fx_fits(bn::sprite_items::wren_arrow,1,decor_reserve_tiles,frame)) break;
                auto made=bn::sprite_items::wren_arrow.create_sprite_optional(0,0,frame);
                if(!made) break;
                made->set_camera(_camera);
                int lift=fan?24:16;
                bn::fixed_point origin=_pos+dir*8;
                made->set_position(project(origin,lift));
                _bow_arrows.push_back({bn::move(*made),origin,velocity,extra>=0?++_bow_volley:volley,20,lift,extra>=0});
                ++wren_art::probe.launched;
                if(extra>=0) ++extra_probe.arrows;
            }
            if(fan) ++wren_art::probe.fans;else ++wren_art::probe.singles;
            _bow_flashes.clear();_bow_fx_age=0;_bow_fx_origin=_pos;_bow_fx_fan=fan;
            constexpr int indices[]={0,1,2,3,4,4,5,6,7};
            _bow_fx_dir=indices[(_attack_y+1)*3+_attack_x+1];
            bn::sound_items::sfx_slash.play_optional(fan?0.65:0.4,fan?1.3:1.6,0);
        }

        void update_bow_projectiles()
        {
            for(auto it=_bow_arrows.begin();it!=_bow_arrows.end();)
            {
                bool consumed=--it->life<0;
                // Two swept samples per tick keep fast arrows from crossing
                // small victims or narrow walls between collision checks.
                for(int sample=0;sample<2 && !consumed;++sample)
                {
                    it->pos+=it->velocity/2;
                    if(_room.blocks_projectile(it->pos))
                    {consumed=true;++wren_art::probe.wall_hits;break;}
                    for(destructible_prop& prop:_destructibles)
                        if(prop.state==0 && dist2(it->pos,prop.pos)<10*10)
                        {shatter_destructible(prop);consumed=true;break;}
                    if(consumed) break;
                    for(arena_prop& prop:_props)
                        if(!prop.destroyed && dist2(it->pos,prop.pos)<(prop_radius+2)*(prop_radius+2))
                        {
                            if(prop.hp>0 || prop.is_rune_switch) hit_arena_prop(prop);
                            consumed=true;break;
                        }
                    if(consumed) break;
                    for(enemy& e:_enemies)
                    {
                        int r=radius(e.kind)+3;
                        if(e.spawn>0 || e.hp<=0 || dist2(it->pos,e.pos)>r*r) continue;
                        consumed=true;
                        // A rolling history also rejects an old fan arrow
                        // arriving after a newer single has already hit.
                        int advance=it->volley-e.last_wren_volley;
                        if(advance>0)
                        {
                            e.wren_volley_hits=advance>=32?0:e.wren_volley_hits<<advance;
                            e.last_wren_volley=it->volley;
                        }
                        int age=e.last_wren_volley-it->volley;
                        if(age>=32 || (e.wren_volley_hits&(1u<<age))) {++wren_art::probe.duplicate_blocks;break;}
                        e.wren_volley_hits|=1u<<age;
                        if(block_knight(e,it->pos,true)) {++wren_art::probe.armor_blocks;break;}
                        int damage=bn::max(1,(_damage+1)/2);
                        e.hp-=hero_hit(damage,_gear[gear_stat::damage]+_gear[gear_stat::knife],it->half);
                        wren_art::probe.last_damage=_last_hit_damage;
                        if(it->half) {++extra_probe.hits;extra_probe.last_damage=_last_hit_damage;}
                        ++wren_art::probe.hits;++combat_probe.hits;
                        strike_feedback(e,impact_beat::ranged,it->volley,4);
                        e.flash=6;
                        if(!is_boss(e.kind)) e.knock=it->velocity/3;
                        on_strike_hit(e);trigger_stormcall(e.pos,nullptr);
                        bn::sound_items::sfx_hit.play_optional(0.45,1.5,0);
                        break;
                    }
                }
                if(consumed) it=_bow_arrows.erase(it);
                else
                {
                    it->sprite.set_position(project(it->pos,it->lift));
                    fly_z(it->sprite,depth_z(it->pos)-2);++it;
                }
            }
            wren_art::probe.arrows=_bow_arrows.size();
            wren_art::probe.peak_arrows=bn::max(wren_art::probe.peak_arrows,_bow_arrows.size());
            if(_bow_fx_age>=0)
            {
                int lifetime=_bow_fx_fan?11:7;
                if(_bow_fx_age>=lifetime) {_bow_flashes.clear();_bow_fx_age=-1;}
                else
                {
                    int pose=_bow_fx_fan?combat_art::pose_at(_bow_fx_age,wren_art::fan_fx_ticks):
                                              combat_art::pose_at(_bow_fx_age,wren_art::single_fx_ticks);
                    int frame=(_bow_fx_fan?48:0)+_bow_fx_dir*6+pose;
                    const bn::sprite_item* items[]={&bn::sprite_items::wren_snap_0,&bn::sprite_items::wren_snap_1};
                    bool fits=fx_fits(*items[0],2,decor_reserve_tiles,frame);
                    if(!fits) {_bow_flashes.clear();++wren_art::probe.fx_skipped;}
                    else
                    {
                        while(_bow_flashes.size()<2)
                        {
                            auto made=items[_bow_flashes.size()]->create_sprite_optional(0,0,frame);
                            if(!made) {_bow_flashes.clear();break;}
                            made->set_camera(_camera);_bow_flashes.push_back(bn::move(*made));
                        }
                        constexpr int angles[]={153,90,27,180,0,207,270,333};
                        int angle=angles[_bow_fx_dir];
                        int travel=(_bow_fx_fan?-3:9)+_bow_fx_age*(_bow_fx_fan?3:2);
                        bn::fixed_point center=project(_bow_fx_origin,_bow_fx_fan?24:16)+
                            bn::fixed_point(bn::degrees_lut_cos(angle)*travel,-bn::degrees_lut_sin(angle)*travel);
                        for(int i=0;i<_bow_flashes.size();++i)
                        {
                            if(auto tiles=items[i]->tiles_item().create_tiles_optional(frame)) _bow_flashes[i].set_tiles(*tiles);
                            _bow_flashes[i].set_position(center+bn::fixed_point(0,i?16:-16));
                            _bow_flashes[i].set_z_order(depth_z(_bow_fx_origin)-1);
                        }
                    }
                    ++_bow_fx_age;
                }
            }
            wren_art::probe.fx_parts=_bow_flashes.size();
        }

        void update_wren_combat()
        {
            if(_motor.dash_started())
            {
                if(_swing_tick>=0) ++wren_art::probe.cancels;
                cancel_combo();_swing_tick=-1;_bow_flashes.clear();_bow_fx_age=-1;
                bn::sound_items::sfx_dash.play_optional(0.45);
            }
            if(_combo_window>0 && --_combo_window==0) _combo_stage=0;
            // R is an alternate bow trigger until a distinct secondary is designed.
            if((pressed(1)||pressed(4)) && _hp>0 && !_motor.dashing()) _attack_queued=true;
            if(_attack_queued && _hp>0 && !_motor.dashing() && _swing_tick<0)
            {
                _attack_queued=false;
                _combo_stage=_combo_stage>=1 && _combo_stage<4?_combo_stage+1:1;
                _swing_stage=_combo_stage;_swing_tick=0;
                _attack_x=_motor.face_x();_attack_y=_motor.face_y();
                ++_swing_id;
                if(_combo_stage==4) ++combo_probe.finishers;else ++combo_probe.normals;
                _combo_window=wren_art::duration(_swing_stage==4)+combo_grace_ticks;
            }
            if(_invuln>0) --_invuln;
            if(_hit_flash>0) --_hit_flash;
            if(_swing_tick==wren_art::release(_swing_stage==4)) launch_bow(_swing_stage==4);
            update_bow_projectiles();
            bool blink=_invuln>0 && !_motor.dashing() && (_invuln/3)%2;
            _avatar.update(_motor,_tuning.dash_charges,_hit_flash>0,blink,_swing_tick,_attack_x,_attack_y,
                           -1,0,-1,-1,_swing_stage);
            combat_probe.body_frame=_avatar.frame_index();combat_probe.hp=_hp;combat_probe.parts=_bow_flashes.size();
            combat_probe.active=_swing_tick>=0;combat_probe.tick=_swing_tick;
            combo_probe.stage=_combo_stage;combo_probe.queued=_attack_queued;
            wren_art::probe.shot_tick=_swing_tick;wren_art::probe.stage=_swing_stage;
            wren_art::probe.free_tiles=bn::sprite_tiles::available_tiles_count();
            wren_art::probe.min_free_tiles=bn::min(wren_art::probe.min_free_tiles,wren_art::probe.free_tiles);
            int bow_dur = bn::max(wren_art::release(_swing_stage==4) + 2,
                wren_art::duration(_swing_stage==4) - hero_sub_rank(_save, hero_sub_stat::atk_speed));
            if(_swing_tick>=0 && ++_swing_tick>=bow_dur)
            {
                _swing_tick=-1;
                if(_swing_stage==4) {_combo_stage=0;_combo_window=0;}
            }
        }
        int hero_landing_tick() const { return rose_hero() ? rose_art::landing_tick : sai_hero() ? sai_art::landing_tick : combo_art::landing_tick; }
        int hero_spin_duration() const { return rose_hero() ? rose_art::spin_duration : sai_hero() ? sai_art::spin_duration : combo_art::duration; }
        int hero_spin_travel(int tick) const
        {
            if(tick < 0) return 0;
            if(rose_hero()) return rose_art::travel[bn::min(tick,18)];
            return sai_hero() ? sai_art::travel[bn::min(tick,16)] : combo_art::travel[tick];
        }
        int hero_normal_duration() const
        {
            int base = rose_hero() ? rose_art::attack_duration(_swing_stage) : sai_hero() ? sai_art::attack_duration(_swing_stage) : combat_art::attack_duration;
            int spd = hero_sub_rank(_save, hero_sub_stat::atk_speed);
            return spd > 0 ? bn::max(combat_art::active_end + 1, base - spd) : base;
        }
        int hero_link_tick() const
        {
            int base = rose_hero() ? rose_art::link_tick(_swing_stage) : sai_hero() ? sai_art::link_tick(_swing_stage) : combo_art::normal_link_tick;
            int lnk = hero_sub_rank(_save, hero_sub_stat::atk_link);
            return lnk > 0 ? bn::max(combat_art::active_start + 3, base - lnk) : base;
        }

        int hero_rest() const
        {
            int base = sai_hero() ? combo_rest_ticks_sai : combo_rest_ticks;
            int rec = hero_sub_rank(_save, hero_sub_stat::atk_rest) * 2;
            return rec > 0 ? bn::max(4, base - rec) : base;
        }

        // An empty pip over the hero while the blade rests; it fills when ready.
        void update_combo_rest()
        {
            if(_combo_rest > 0 && --_combo_rest == 0) _combo_ready = combo_ready_ticks;
            else if(_combo_ready > 0) --_combo_ready;
            combo_probe.rest = _combo_rest;

            bool resting = _combo_rest > 0 && _spin_tick < 0 && ! _lunge;
            if(_hp <= 0 || (! resting && _combo_ready == 0))
            {
                _rest_mark.reset();
                return;
            }

            if(! _rest_mark)
            {
                _rest_mark = bn::sprite_items::pip.create_sprite_optional(0, 0);
                if(! _rest_mark) return;
                _rest_mark->set_camera(_camera);
                _rest_mark->set_z_order(-900);
            }
            _rest_mark->set_position(project(_pos, 32));
            _rest_mark->set_tiles(bn::sprite_items::pip.tiles_item(), resting ? 1 : 0);
        }

        void cancel_combo()
        {
            _spin_tick = -1;
            _combo_stage = 0;
            _combo_window = 0;
            _lunge = false;
            _attack_queued = false;
            _cyclone_fx.clear();
            _cyclone_fx_skipped = false;
            combo_probe.stage = 0;
            combo_probe.tick = -1;
            combo_probe.queued = 0;
            combo_probe.parts = 0;
            combo_probe.pose = -1;
            combo_probe.lift = 0;
        }

        void update_cyclone()
        {
            if(sai_hero() || rose_hero())
            {
                _cyclone_fx.clear();
                combo_probe.tick = _spin_tick;
                combo_probe.parts = _spin_tick >= 0 ? sai_art::probe.ring_parts : 0;
                combo_probe.pose = _spin_tick >= 0 ? (rose_hero() ? combat_art::pose_at(_spin_tick,rose_art::spin_ticks) : combat_art::pose_at(_spin_tick, sai_art::spin_ticks)) : -1;
                combo_probe.lift = _spin_tick >= 0 && sai_hero() ? sai_art::hop[combo_probe.pose] : 0;
                combo_probe.fx_tiles = combo_probe.parts * 32;
                combo_probe.tiles = bn::sprite_tiles::used_tiles_count();
                combo_probe.peak_tiles = bn::max(combo_probe.peak_tiles, combo_probe.tiles);
                if(_spin_tick < 0) return;
                combat_probe.parts = combo_probe.parts;
                combat_probe.active = _spin_tick >= 4 && _spin_tick < hero_landing_tick();
                if(_spin_tick == hero_landing_tick()) _fx.spawn(fx_kind::step_dust, _pos, _attack_x < 0, 3);
                if(!combat_probe.active) return;
                for(enemy& e : _enemies)
                {
                    if(e.spawn > 0 || e.hp <= 0 || e.last_swing == _swing_id) continue;
                    bn::fixed_point delta = project(e.pos) - project(_pos);
                    bn::fixed dx = delta.x(), dy = delta.y()*2;
                    int reach = (rose_hero() ? 34 : 30) * (5 + bn::min(_book.level(boon_id::wide_arc),2)) / 5 + radius(e.kind);
                    if(bn::abs(dx) > reach || bn::abs(dy) > reach || dx*dx+dy*dy > reach*reach) continue;
                    e.last_swing = _swing_id;
                    if(block_knight(e,_pos)) continue;
                    e.hp -= hero_hit(_damage*2, _gear[gear_stat::damage]);
                    e.flash = 6;
                    ++combo_probe.hits;
                    ++combat_probe.hits;
                    strike_feedback(e, impact_beat::spin, _swing_id, 0, !_spin_impacted);
                    _spin_impacted = true;
                    on_strike_hit(e);
                    trigger_stormcall(e.pos, nullptr);
                    bn::sound_items::sfx_hit.play_optional(0.7);
                    _shake = bn::max(_shake,3);
                }
                return;
            }
            if(_spin_tick < 0)
            {
                _cyclone_fx.clear();
                combo_probe.tick = -1;
                combo_probe.parts = 0;
                combo_probe.pose = -1;
                combo_probe.lift = 0;
                combo_probe.fx_tiles = 0;
                return;
            }
            const bn::sprite_item* items[] = {
                &bn::sprite_items::cyclone_fx0, &bn::sprite_items::cyclone_fx1,
                &bn::sprite_items::cyclone_fx2, &bn::sprite_items::cyclone_fx3
            };
            if(_cyclone_fx.empty() && ! _cyclone_fx_skipped)
            {
                // Four 32-tile pieces, leaving 128 tiles for enemy frames,
                // pickups and hit effects that can appear during the spin.
                if(bn::sprite_tiles::available_tiles_count() < 256) _cyclone_fx_skipped = true;
                else
                {
                    for(int i = 0; i < 4; ++i)
                    {
                        auto sprite = items[i]->create_sprite_optional(0, 0, _spin_tick);
                        if(! sprite)
                        {
                            _cyclone_fx.clear();
                            _cyclone_fx_skipped = true;
                            break;
                        }
                        sprite->set_camera(_camera);
                        _cyclone_fx.push_back(bn::move(*sprite));
                    }
                }
                if(_cyclone_fx_skipped) ++combo_probe.fx_skipped;
            }
            bn::fixed_point center = project(_pos, 14 + combo_art::lift[_spin_tick]);
            int fx_tiles = 0;
            for(int i = 0; i < _cyclone_fx.size(); ++i)
            {
                int dx = i % 2 ? 32 : -32;
                if(_attack_x < 0) dx = -dx;
                bn::sprite_tiles_ptr tiles = _cyclone_fx[i].tiles();
                tiles.set_tiles_ref(items[i]->tiles_item(), _spin_tick);
                fx_tiles += tiles.tiles_count();
                combo_probe.fx_tile_ids[i] = tiles.id();
                _cyclone_fx[i].set_horizontal_flip(_attack_x < 0);
                _cyclone_fx[i].set_position(center + bn::fixed_point(dx, i < 2 ? -16 : 16));
                _cyclone_fx[i].set_z_order(depth_z(_pos) + (i < 2 ? 1 : -1));
            }
            combo_probe.parts = _cyclone_fx.size();
            combo_probe.fx_tiles = fx_tiles;
            combo_probe.tiles = bn::sprite_tiles::used_tiles_count();
            combo_probe.peak_tiles = bn::max(combo_probe.peak_tiles, combo_probe.tiles);
            combo_probe.pose = combat_art::pose_at(_spin_tick, combo_art::ticks);
            combo_probe.lift = combo_art::lift[_spin_tick];
            combo_probe.tick = _spin_tick;
            combat_probe.parts = _cyclone_fx.size();
            combat_probe.active = _spin_tick >= combo_art::active_start && _spin_tick < combo_art::active_end;
            if(_spin_tick == combo_art::landing_tick) _fx.spawn(fx_kind::step_dust, _pos, _attack_x < 0, 3);
            if(! combat_probe.active) return;
            for(enemy& e : _enemies)
            {
                if(e.spawn > 0 || e.hp <= 0 || e.last_swing == _swing_id) continue;
                bn::fixed_point delta = project(e.pos) - project(_pos);
                bn::fixed dx = delta.x();
                bn::fixed dy = delta.y() * 2;
                int reach = 52 + radius(e.kind);
                if(bn::abs(dx) > reach || bn::abs(dy) > reach) continue;
                if(dx * dx + dy * dy <= reach * reach)
                {
                    e.last_swing = _swing_id;
                    if(block_knight(e,_pos)) continue;
                    e.hp -= hero_hit(_damage * 2, _gear[gear_stat::damage]);
                    e.flash = 6;
                    ++combo_probe.hits;
                    ++combat_probe.hits;
                    // One crisp impact for the whole orbit, rather than a
                    // fresh freeze each time the chain crosses another foe.
                    strike_feedback(e, impact_beat::spin, _swing_id, 0, !_spin_impacted);
                    _spin_impacted = true;
                    on_strike_hit(e);
                    trigger_stormcall(e.pos, nullptr);
                    bn::sound_items::sfx_hit.play_optional(0.7);
                    _shake = bn::max(_shake, 3);
                }
            }
        }

        void update_hero()
        {
            if(_fall_tick >= 0)
            {
                update_fall();
                return;
            }

            motor_input input;

            if(_hp > 0)
            {
                bool spinning = (_spin_tick >= 0 && _spin_tick < hero_landing_tick()) || (tor_spinning() && tor_age()<32);
                input.dx = spinning ? 0 : int(bn::keypad::right_held()) - int(bn::keypad::left_held());
                input.dy = spinning ? 0 : int(bn::keypad::down_held()) - int(bn::keypad::up_held());
                input.dash_pressed = pressed(2);
            }

            bn::fixed_point prev_pos = _pos;
            motor_tuning tuned = _tuning;
            tuned.run_speed_x100 = tuned.run_speed_x100 * (100 + _gear[gear_stat::move]) / 100;
            tuned.recharge_frames = bn::max(tuned.recharge_frames * (100 - _gear[gear_stat::dash_recharge]) / 100, 6);
            tuned.dash_distance = tuned.dash_distance * (100 + _cards.dash_length) / 100;
            tuned.dash_frames = bn::max(tuned.dash_frames * (100 - _cards.dash_speed) / 100, 4);
            _motor.update(input, tuned, 4, run_arena_r);
            bn::fixed_point next_pos = _motor.pos();
            bool allow_pit = _motor.dashing();

            // Slide along walls and pit ledges (dashes cross ledges).
            next_pos = _room.move(prev_pos, next_pos, hero_radius, allow_pit);
            if(_spin_tick >= 0 && _spin_tick < hero_landing_tick() && ! _motor.dashing())
            {
                int before = hero_spin_travel(_spin_tick - 1);
                int step = hero_spin_travel(_spin_tick) - before;
                const dpad_dir& aim = dpad(_attack_x, _attack_y);
                next_pos = _room.move(prev_pos, prev_pos + bn::fixed_point(aim.wx * step, aim.wy * step), hero_radius, false);
            }

            // A dash that ends over a pit, water or lava gets help before the
            // hero falls (see update_fall). Ground close ahead (or just
            // behind): they're carried onto it. Otherwise they hang for a
            // moment, and a dash in that moment still carries them across.
            ledge_probe.state = 0;
            if(_motor.dash_started() && _ledge_hang > 0)
            {
                ++ledge_probe.saves;
                _ledge_hang = 0;
            }
            if(!allow_pit && !_room.can_stand(next_pos, false))
            {
                int reach = ledge_landing(prev_pos);
                if(reach != 0)
                {
                    const dpad_dir& d = dpad(_motor.dash_x(), _motor.dash_y());
                    int step = bn::clamp(reach, -ledge_glide, ledge_glide);
                    next_pos = prev_pos + bn::fixed_point(d.wx * step, d.wy * step);
                    if(_ledge_hang == 0) ++ledge_probe.nudges;
                    _ledge_hang = -1;
                    ledge_probe.state = 1;
                }
                else if(_ledge_hang >= 0 && _ledge_hang < ledge_hang_frames && _motor.charges() > 0)
                {
                    if(_ledge_hang == 0)
                    {
                        ++ledge_probe.hangs;
                        _fx.spawn(fx_kind::step_dust, prev_pos, false, 2);
                    }
                    ++_ledge_hang;
                    next_pos = prev_pos;
                    ledge_probe.state = 2;
                }
                else
                {
                    _ledge_hang = 0;
                    start_fall();
                }
            }
            else if(! allow_pit)
            {
                _ledge_hang = 0;
            }
            if(!allow_pit && ledge_probe.state == 0 && _fall_tick < 0 && !allow_pit && _room.can_stand(next_pos, false) &&
                    _room.can_stand(next_pos + bn::fixed_point(6,0), false) &&
                    _room.can_stand(next_pos - bn::fixed_point(6,0), false) &&
                    _room.can_stand(next_pos + bn::fixed_point(0,6), false) &&
                    _room.can_stand(next_pos - bn::fixed_point(0,6), false))
            {
                // A dash brushing the lip of a pit is not a recovery point.
                _last_safe_pos = next_pos;
            }

            _pos = next_pos;
            _motor.set_pos(_pos);

            if(_fall_tick >= 0)
            {
                _avatar.set_hero_variant(_save.active_hero);
            _avatar.update(_motor, _tuning.dash_charges);
                combat_probe.body_frame = _avatar.frame_index();
                return;
            }

            if(wren_hero()) {update_wren_combat();return;}
            if(tor_hero()) {update_tor_combat();return;}

            bool lunge = _motor.dash_started() && _spin_tick < 0 && _combo_window > 0 &&
                         (_combo_stage == 2 || _combo_stage == 3);
            if(lunge)
            {
                // A A Dash: the dash becomes a lunge that cuts through
                // everything it passes, keeping the dash's invulnerability.
                cancel_combo();
                _lunge = true;
                _combo_rest = lunge_ticks + hero_rest();
                _attack_queued = false;
                _attack_x = _motor.dash_x();
                _attack_y = _motor.dash_y();
                ++_swing_id;
                _swing_stage = 0;
                _swing_tick = combat_art::active_start;
                _slashes.clear();
                ++combo_probe.lunges;
                bn::sound_items::sfx_slash.play_optional(0.8, 1.2, 0);
                bn::sound_items::sfx_dash.play_optional(0.5, 1.1, 0);
                _fx.spawn(fx_kind::sparks, _pos, _attack_x < 0, 2);
            }
            else if(_motor.dash_started())
            {
                if(_spin_tick >= 0) ++combo_probe.cancels;
                cancel_combo();
                _swing_tick = -1;
                _slashes.clear();
                if(_throw_tick >= 0)
                {
                    _throw_tick = -1;
                    _throw_cd = 12;
                    ++throw_probe.cancels;
                }
                bn::sound_items::sfx_dash.play_optional(_motor.chained() ? 0.6 : 0.45, _motor.chained() ? 1.25 : 1, 0);
            }

            if(_throw_cd > 0) --_throw_cd;
            if(_hp > 0 && ! _motor.dashing() && pressed(4) &&
                    _throw_tick < 0 && ! _return_knife && _throw_cd == 0 && _swing_tick < 0 && _spin_tick < 0)
            {
                _throw_tick = 0;
                _throw_x = _motor.face_x();
                _throw_y = _motor.face_y();
                ++_throw_id;
                _throw_aim_facing = dpad(_throw_x, _throw_y).screen_angle;

                // Turn the throw pose toward an aim-assist target, if there is one.
                if(const enemy* target = throw_target(_throw_aim_facing))
                {
                    int want = screen_angle_of(target->pos - _pos);
                    int best_gap = 360;
                    for(int fy = -1; fy <= 1; ++fy)
                    {
                        for(int fx = -1; fx <= 1; ++fx)
                        {
                            int gap = angle_gap(dpad(fx, fy).screen_angle, want);
                            if((fx || fy) && gap < best_gap)
                            {
                                best_gap = gap;
                                _throw_x = fx;
                                _throw_y = fy;
                            }
                        }
                    }
                }
            }

            if(_combo_window > 0 && --_combo_window == 0 && _spin_tick < 0) _combo_stage = 0;
            update_combo_rest();
            if(pressed(1) && _hp > 0 && ! _motor.dashing() && _throw_tick < 0 && _combo_rest <= combo_rest_buffer)
                _attack_queued = true;
            // Store one follow-up press during a swing, including hitstop.
            // Link immediately after the normal attack's active cut.
            if(_attack_queued && _hp > 0 && ! _motor.dashing() && _throw_tick < 0 && _combo_rest == 0 &&
                    _spin_tick < 0 && (_swing_tick < 0 || _swing_tick >= hero_link_tick()))
            {
                _attack_queued = false;
                _attack_x = _motor.face_x();
                _attack_y = _motor.face_y();
                ++_swing_id;
                if(_combo_stage == (sai_hero() ? 2 : 3))
                {
                    _combo_stage = 4;
                    _spin_tick = 0;
                    // Counted from the start, so dashing out of the spin doesn't skip it.
                    _combo_rest = hero_spin_duration() + hero_rest();
                    _spin_impacted = false;
                    _cyclone_fx_skipped = false;
                    _swing_tick = -1;
                    _slashes.clear();
                    _return_knife.reset();
                    _extra_throws.clear();
                    _knife_chain.clear();
                    ++combo_probe.finishers;
                    bn::sound_items::sfx_slash.play_optional(0.8, 0.8, 0);
                }
                else
                {
                    _combo_stage = _combo_stage >= 1 && _combo_stage <= 2 ? _combo_stage + 1 : 1;
                    _swing_stage = _combo_stage;
                    _swing_tick = 0;
                    ++combo_probe.normals;
                    bn::sound_items::sfx_slash.play_optional(_swing_stage == 3 ? 0.75 : 0.6,
                                                             _swing_stage == 3 ? 0.85 : _swing_stage == 2 ? 1.1 : 1, 0);
                }
                // The chain carries on only if the next press comes soon
                // after this swing ends: a quarter second, then it resets.
                _combo_window = hero_normal_duration() + combo_grace_ticks;
            }

            if(_invuln > 0)
            {
                --_invuln;
            }

            if(_hit_flash > 0)
            {
                --_hit_flash;
            }

            ++_walk_tick;
            update_return_knife();
            bool blink = _invuln > 0 && ! _motor.dashing() && (_invuln / 3) % 2;
            _avatar.update(_motor, _tuning.dash_charges, _hit_flash > 0, blink, _swing_tick, _attack_x, _attack_y,
                           _throw_tick, _throw_x, _throw_y, _spin_tick, _swing_stage, _book.level(boon_id::wide_arc));
            update_slash();
            update_cyclone();
            combo_probe.stage = _combo_stage;
            combo_probe.queued = _attack_queued;
            if(_spin_tick >= 0 && ++_spin_tick >= hero_spin_duration())
            {
                _spin_tick = -1;
                _combo_stage = 0;
                _combo_window = 0;
            }
            if(_lunge && _motor.dashing())
            {
                // The arc stays out in front for the whole lunge.
                _swing_tick = combat_art::active_start + 1;
            }
            else if(_lunge)
            {
                _lunge = false;
            }
            combo_probe.lunging = _lunge;
            combo_probe.swing = _swing_tick >= 0 ? (_lunge ? 4 : _swing_stage) : 0;
            if(_swing_tick >= 0 && ++_swing_tick >= hero_normal_duration())
            {
                _swing_tick = -1;
            }
            if(_throw_tick >= 0 && ! (_return_knife && _throw_tick == throw_art::wait_tick))
            {
                if(++_throw_tick >= throw_art::duration) _throw_tick = -1;
            }
        }

        // Falling into a pit: the hero sinks where they landed, then comes back
        // on the last safe ground with 1 health less. Nothing can hit them meanwhile.
        static constexpr int ledge_reach = 16;      // world units of help ahead (half a dash)
        static constexpr int ledge_back = 8;        // and behind, for a dash that only clipped the edge
        static constexpr int ledge_glide = 4;       // units per frame while being carried
        static constexpr int ledge_hang_frames = 10;

        // How far along the last dash's line, from p, solid ground starts:
        // positive ahead, negative behind, 0 if there's none within reach.
        int ledge_landing(const bn::fixed_point& p) const
        {
            const dpad_dir& d = dpad(_motor.dash_x(), _motor.dash_y());
            bn::fixed_point dir(d.wx, d.wy);
            auto solid = [&](int at)
            {
                // Land with a little ground to spare, not on the lip.
                return _room.can_stand(p + dir * at, false) && _room.can_stand(p + dir * (at + (at > 0 ? 5 : -5)), false);
            };
            for(int at = 2; at <= ledge_reach; at += 2)
            {
                if(solid(at)) return at + 2;
            }
            for(int at = -2; at >= -ledge_back; at -= 2)
            {
                if(solid(at)) return at - 2;
            }
            return 0;
        }

        void start_fall()
        {
            clear_tor();
            clear_bow();
            cancel_combo();
            _fall_tick = 0;
            _invuln = hero_avatar::fall_frames + 1;
            _swing_tick = -1;
            _slashes.clear();
            _throw_tick = -1;
            _avatar.set_fall(0);
            _return_knife.reset();
            _extra_throws.clear();
            _knife_chain.clear();
            throw_probe.stage = 0;
            throw_probe.chain_segments = 0;
            bn::sound_items::sfx_dash.play_optional(0.5, 0.6, 0);
        }

        void update_fall()
        {
            if(++_fall_tick < hero_avatar::fall_frames)
            {
                _avatar.set_fall(_fall_tick);
            }
            else
            {
                _fall_tick = -1;
                _avatar.set_fall(-1);
                _pos = _last_safe_pos;
                _motor.reset(_pos, _motor.face_x(), _motor.face_y());
                hurt_hero(14, true);
                ++fall_probe;
            }

            if(_throw_cd > 0) --_throw_cd;
            if(_hit_flash > 0) --_hit_flash;
            update_return_knife();
            _avatar.update(_motor, _tuning.dash_charges, _hit_flash > 0, false);
            combat_probe.body_frame = _avatar.frame_index();
        }

        // The nearest live enemy the hero is facing (see throw_aim_cone), or null.
        [[nodiscard]] const enemy* throw_target(int facing) const
        {
            const enemy* best = nullptr;
            bn::fixed best_d2 = throw_aim_range * throw_aim_range;
            for(const enemy& e : _enemies)
            {
                if(e.spawn != 0 || e.hp <= 0) continue;
                bn::fixed_point w = e.pos - _pos;
                if(bn::abs(w.x()) > throw_aim_range || bn::abs(w.y()) > throw_aim_range) continue;
                bn::fixed d2 = w.x() * w.x() + w.y() * w.y();
                if(d2 >= best_d2 || d2 < 4) continue;
                if(angle_gap(screen_angle_of(w), facing) > throw_aim_cone) continue;
                best = &e;
                best_d2 = d2;
            }
            return best;
        }

        void update_return_knife()
        {
            if(_throw_tick == throw_art::release_tick)
            {
                const dpad_dir& d = dpad(_throw_x, _throw_y);
                bn::fixed_point dir(d.wx, d.wy);
                // Aim assist: straight at the nearest enemy in front, else along the facing.
                if(const enemy* target = throw_target(_throw_aim_facing))
                {
                    dir = from_angle(angle_between(_pos, target->pos), 1);
                    ++throw_probe.aimed;
                    int flight = screen_angle_of(dir * 16);
                    throw_probe.aim_facing_error = angle_gap(flight, _throw_aim_facing);
                    throw_probe.aim_target_error = angle_gap(flight, screen_angle_of(target->pos - _pos));
                }
                _throw_origin = _pos;
                _throw_pos = _pos + dir * 8;
                _throw_velocity = dir * 4;
                _throw_age = 0;
                _throw_returning = false;
                _return_knife = (rose_hero() ? bn::sprite_items::rose_weapon : sai_hero() ? bn::sprite_items::sai_weapon : bn::sprite_items::thief_knife).create_sprite(project(_throw_pos, 14), 1);
                _return_knife->set_camera(_camera);
                launch_extra_throws(dir);
                ++throw_probe.launches;
                bn::sound_items::sfx_slash.play_optional(0.5, 1.7, 0);
            }
            if(_return_knife)
            {
                if(_throw_returning)
                {
                    // Recall follows her current position, including after a dash.
                    if(dist2(_throw_pos, _pos) <= 8 * 8 &&
                            (_throw_tick < 0 || (_throw_tick >= throw_art::wait_tick && _throw_age >= 12)))
                    {
                        _return_knife.reset();
                        _throw_cd = 12;
                        if(_throw_tick >= 0) _throw_tick = throw_art::catch_tick;
                        ++throw_probe.catches;
                        bn::sound_items::sfx_hit.play_optional(0.2, 1.8, 0);
                    }
                    else if(dist2(_throw_pos, _pos) > 8 * 8)
                    {
                        _throw_pos += from_angle(angle_between(_throw_pos, _pos), 6);
                    }
                }
                else
                {
                    bn::fixed_point next = _throw_pos + _throw_velocity;
                    if(_room.blocks_projectile(next))
                    {
                        _throw_returning = true;
                        ++throw_probe.obstacle_returns;
                    }
                    else _throw_pos = next;
                }
                if(_return_knife)
                {
                    for(enemy& e : _enemies)
                    {
                        int& last = _throw_returning ? e.last_throw_back : e.last_throw_out;
                        int r = radius(e.kind) + 5;
                        if(e.spawn == 0 && e.hp > 0 && last != _throw_id && dist2(_throw_pos, e.pos) < r * r)
                        {
                            last = _throw_id;
                            if(block_knight(e,_throw_pos,true)) continue;
                            e.hp -= hero_hit(_damage, _gear[gear_stat::damage] + _gear[gear_stat::knife]);
                            strike_feedback(e, impact_beat::ranged, _throw_id, _throw_returning ? 2 : 1);
                            e.flash = 6;
                            if(_throw_returning) ++throw_probe.return_hits;
                            else ++throw_probe.outward_hits;
                            bn::sound_items::sfx_hit.play_optional(0.5, 1.4, 0);
                            _shake = bn::max(_shake, 2);
                            trigger_stormcall(e.pos, nullptr);
                        }
                    }
                    for(destructible_prop& prop : _destructibles)
                    {
                        if(prop.state == 0 && dist2(_throw_pos, prop.pos) < 14 * 14)
                        {
                            shatter_destructible(prop);
                            if(! _throw_returning) ++throw_probe.obstacle_returns;
                            _throw_returning = true;
                        }
                    }
                    for(arena_prop& pr : _props)
                    {
                        if(! pr.destroyed && (pr.hp > 0 || pr.is_rune_switch) && dist2(_throw_pos, pr.pos) < 18 * 18)
                        {
                            hit_arena_prop(pr);
                            if(! _throw_returning) ++throw_probe.obstacle_returns;
                            _throw_returning = true;
                        }
                    }
                    ++_throw_age;
                    bn::fixed_point travelled = _throw_pos - _throw_origin;
                    int distance = bn::max(bn::abs(travelled.x()).round_integer(), bn::abs(travelled.y()).round_integer());
                    throw_probe.max_distance = bn::max(throw_probe.max_distance, distance);
                    _return_knife->set_position(project(_throw_pos, 14));
                    _return_knife->set_z_order(depth_z(_throw_pos) - 2);
                    _return_knife->set_rotation_angle((_throw_age * 30) % 360);
                    // 28 outward ticks: 112 world units, then a faster homing recall.
                    if(_throw_age >= 28) _throw_returning = true;
                    throw_probe.x = _throw_pos.x().data();
                    throw_probe.y = _throw_pos.y().data();
                }
            }
            update_extra_throws();
            throw_probe.tick = _throw_tick;
            throw_probe.body_pose = _throw_tick >= 0 ? combat_art::pose_at(_throw_tick, throw_art::ticks) : -1;
            throw_probe.stage = _return_knife ? (_throw_returning ? 3 : 2) :
                    _throw_tick >= throw_art::catch_tick ? 4 : _throw_tick >= 0 ? 1 : 0;
            throw_probe.face_x = _throw_x;
            throw_probe.face_y = _throw_y;
            update_knife_chain();
        }

        // Sure Throw's extra weapons: a little to each side, half damage, no
        // chain. They turn back like the main one and vanish at the hero.
        void launch_extra_throws(const bn::fixed_point& dir)
        {
            _extra_throws.clear();
            bn::fixed base = angle_between(bn::fixed_point(), dir * 16);
            const bn::sprite_item& item = rose_hero() ? bn::sprite_items::rose_weapon :
                    sai_hero() ? bn::sprite_items::sai_weapon : bn::sprite_items::thief_knife;
            for(int n = 0; n < _cards.projectiles; ++n)
            {
                bn::fixed angle = base + (n ? -12 : 12);
                if(angle < 0) angle += 360;
                if(angle >= 360) angle -= 360;
                if(! fx_fits(item, 1, decor_reserve_tiles, 1)) return;
                bn::fixed_point at = _pos + from_angle(angle, 8);
                bn::optional<bn::sprite_ptr> made = item.create_sprite_optional(project(at, 14), 1);
                if(! made) return;
                made->set_camera(_camera);
                _extra_throws.push_back(extra_throw{ bn::move(*made), at, from_angle(angle, 4), 0, n });
                ++extra_probe.throws;
            }
        }

        void update_extra_throws()
        {
            for(int n = 0; n < _extra_throws.size();)
            {
                extra_throw& t = _extra_throws[n];
                ++t.age;
                if(t.returning)
                {
                    if(within(t.pos, _pos, 9) || t.age > 150)
                    {
                        _extra_throws.erase(_extra_throws.begin() + n);
                        continue;
                    }
                    t.pos += from_angle(angle_between(t.pos, _pos), 6);
                }
                else
                {
                    bn::fixed_point next = t.pos + t.velocity;
                    if(t.age >= 28 || _room.blocks_projectile(next)) t.returning = true;
                    else t.pos = next;
                }
                int bit = t.slot * 2 + (t.returning ? 1 : 0);
                for(enemy& e : _enemies)
                {
                    if(e.spawn != 0 || e.hp <= 0 || ! within(t.pos, e.pos, radius(e.kind) + 5)) continue;
                    if(! first_extra_hit(e, _throw_id, bit)) continue;
                    if(block_knight(e, t.pos, true)) continue;
                    e.hp -= hero_hit(_damage, _gear[gear_stat::damage] + _gear[gear_stat::knife], true);
                    extra_probe.last_damage = _last_hit_damage;
                    ++extra_probe.hits;
                    strike_feedback(e, impact_beat::ranged, _throw_id, 6 + bit, false);
                    e.flash = 6;
                    bn::sound_items::sfx_hit.play_optional(0.4, 1.6, 0);
                }
                for(destructible_prop& prop : _destructibles)
                {
                    if(prop.state == 0 && within(t.pos, prop.pos, 14))
                    {
                        shatter_destructible(prop);
                        t.returning = true;
                    }
                }
                for(arena_prop& pr : _props)
                {
                    if(! pr.destroyed && (pr.hp > 0 || pr.is_rune_switch) && within(t.pos, pr.pos, 18))
                    {
                        // On the way back it only passes by.
                        if(! t.returning) hit_arena_prop(pr);
                        t.returning = true;
                    }
                }
                t.sprite.set_position(project(t.pos, 14));
                fly_z(t.sprite, depth_z(t.pos) - 2);
                t.sprite.set_rotation_angle((t.age * 30) % 360);
                ++n;
            }
        }

        void update_knife_chain()
        {
            throw_probe.chain_segments = 0;
            throw_probe.chain_length = 0;
            throw_probe.chain_bend = 0;
            if(! _return_knife)
            {
                _knife_chain.clear();
                return;
            }
            int fx = _throw_tick >= 0 ? _throw_x : _motor.face_x();
            int fy = _throw_tick >= 0 ? _throw_y : _motor.face_y();
            bn::fixed_point start = project(_pos, 14) + bn::fixed_point(fx < 0 ? -5 : 5, fy < 0 ? -3 : 1);
            bn::fixed_point delta = project(_throw_pos, 14) - start;
            int dx = delta.x().round_integer(), dy = delta.y().round_integer();
            int length = bn::sqrt(dx * dx + dy * dy);
            int count = bn::max(1, (length + 21) / 22);
            bn::fixed sag = _throw_returning ? bn::min(bn::fixed(5), bn::fixed(length) / 16) : bn::fixed(0);
            int visible = 0;
            for(int i = 0; i < count; ++i)
            {
                bn::fixed t = bn::fixed(i * 2 + 1) / (count * 2);
                bn::fixed_point p = start + delta * t + bn::fixed_point(0, 4 * sag * t * (1 - t));
                // Only the visible span needs sprite slots, even after a long dash.
                bn::fixed_point screen = p - _camera.position();
                if(bn::abs(screen.x()) > 140 || bn::abs(screen.y()) > 100) continue;
                if(visible == _knife_chain.max_size()) break;
                bn::fixed angle = bn::degrees_atan2(-(delta.y() + 4 * sag * (1 - 2 * t)).round_integer(), dx);
                if(angle < 0) angle += 360;
                int frame = ((angle * 64 / 360).round_integer()) % 64;
                if(visible == _knife_chain.size())
                {
                    if(! fx_room(bn::sprite_items::vfx_chain))
                    {
                        break;      // a shorter chain this frame
                    }
                    auto sprite = bn::sprite_items::vfx_chain.create_sprite(p, frame);
                    sprite.set_camera(_camera);
                    _knife_chain.push_back(bn::move(sprite));
                }
                auto& sprite = _knife_chain[visible++];
                sprite.set_position(p.x().round_integer(), p.y().round_integer());
                set_frame(sprite, bn::sprite_items::vfx_chain, frame);
                sprite.set_z_order(depth_z(_pos + (_throw_pos - _pos) * t) + 1);
            }
            while(_knife_chain.size() > visible) _knife_chain.pop_back();
            throw_probe.chain_segments = visible;
            throw_probe.chain_length = length;
            throw_probe.chain_bend = sag.round_integer();
            throw_probe.chain_peak_length = bn::max(throw_probe.chain_peak_length, length);
        }

        void update_slash()
        {
            // The emulator can sample RAM during a tile allocation. Publish
            // the tick and its sprite observations together after the work,
            // rather than exposing a new tick with the previous arc's fields.
            struct observation
            {
                combat_probe_t value;
                ~observation() { dof::combat_probe=value; }
            } snapshot{dof::combat_probe};
            snapshot.value.body_frame=_avatar.frame_index();
            bool sai = sai_hero();
            int slash_level = _book.level(boon_id::wide_arc);
            bn::fixed scale = sai ? 1 + bn::fixed(bn::min(slash_level,2))/5 : bn::fixed(combat_art::slash_scale_x100(slash_level)) / 100;
            bool heavy = _swing_stage == 3 && ! _lunge;
            if(heavy) scale = scale * 6 / 5;       // the third cut reaches further
            snapshot.value.slash_tier = slash_level;
            snapshot.value.scale_x100 = combat_art::slash_scale_x100(slash_level);
            snapshot.value.reach = (combat_art::reach * scale).round_integer();
            snapshot.value.half_width = (combat_art::half_width * scale).round_integer();
            snapshot.value.tick = _swing_tick;
            snapshot.value.slash_frame = -1;
            snapshot.value.active = 0;
            snapshot.value.hp = _hp;
            snapshot.value.face = (_attack_y + 1) * 3 + _attack_x + 1;
            snapshot.value.swing_id = _swing_id;
            snapshot.value.parts = 0;
            if(_swing_tick < (sai ? (_swing_stage == 2 ? 0 : 2) : combat_art::slash_start_tick))
            {
                _slashes.clear();
                return;
            }

            int frame = combat_art::pose_at(_swing_tick - combat_art::slash_start_tick, combat_art::slash_ticks);
            const dpad_dir& direction = dpad(_attack_x, _attack_y);
            bn::fixed_point dir(direction.wx, direction.wy);
            int angle = direction.screen_angle;
            bn::fixed ux = bn::degrees_lut_cos(angle);
            bn::fixed uy = -bn::degrees_lut_sin(angle);
            bn::fixed_point origin = project(_pos, 12) + bn::fixed_point(ux * bn::fixed(6.7), uy * bn::fixed(6.7));
            if(sai) origin = project(_pos,10) + bn::fixed_point(_attack_x*8,_attack_y*4);
            if(!sai)
            {
            bool padded = scale > bn::fixed(1.7);
            const bn::sprite_item* const* items = padded ? slash_padded : slash_small;
            if(_slashes.empty() || padded != _slash_is_padded)
            {
                _slashes.clear();
                _slash_is_padded = padded;
                // The arc is drawn only if it fits; the hit counts either way.
                for(int i = 0; i < 4; ++i)
                {
                    bn::optional<bn::sprite_ptr> made = items[i]->create_sprite_optional(origin, frame);
                    if(! made)
                    {
                        ++palette_probe.decor_skipped;
                        _slashes.clear();       // all four quarters or none
                        break;
                    }
                    bn::sprite_ptr sprite = bn::move(*made);
                    sprite.set_camera(_camera);
                    sprite.set_affine_mat(_slash_mat);
                    sprite.set_double_size_mode(bn::sprite_double_size_mode::ENABLED);
                    _slashes.push_back(bn::move(sprite));
                }
            }
            _slash_mat.set_rotation_angle(angle);
            _slash_mat.set_scale(scale);
            _slash_mat.set_vertical_flip(_swing_stage == 2 && ! _lunge);   // backhand
            for(int i = 0; i < _slashes.size(); ++i)
            {
                bn::fixed dx = (i % 2 * 32 + 16 - 12) * scale;
                bn::fixed dy = (i / 2 * 32 + 16 - 32) * scale;
                bn::fixed_point p = origin + bn::fixed_point(ux * dx - uy * dy, uy * dx + ux * dy);
                _slashes[i].set_position(p.x().round_integer(), p.y().round_integer());
                set_frame(_slashes[i], *items[i], frame);
                _slashes[i].set_z_order(depth_z(_pos) - 1);
            }
            }
            else _slashes.clear();
            snapshot.value.slash_frame = frame;
            snapshot.value.parts = sai ? sai_art::probe.ring_parts : _slashes.size();
            snapshot.value.scale_x100 = (scale * 100).round_integer();
            if(_swing_tick < (sai ? sai_art::active_start(_swing_stage) : combat_art::active_start) ||
               _swing_tick >= (sai ? sai_art::active_end(_swing_stage) : combat_art::active_end))
            {
                return;
            }
            snapshot.value.active = 1;
            int reach = ((sai ? 28 : combat_art::reach) * scale).round_integer();
            int width = ((sai ? 26 : combat_art::half_width) * scale).round_integer();
            snapshot.value.reach = reach;
            snapshot.value.half_width = width;
            auto in_sweep = [&](const bn::fixed_point& world, int r)
            {
                bn::fixed_point delta = project(world, 12) - origin;
                if(sai)
                {
                    delta = project(world,10) - origin;
                    bn::fixed sx = _attack_x, sy = _attack_y;
                    if(_attack_x && _attack_y) { sx *= bn::fixed(0.7071); sy *= bn::fixed(0.7071); }
                    return combat_art::contains((delta.x()*sx + delta.y()*2*sy).round_integer(),
                                               (-delta.x()*sy + delta.y()*2*sx).round_integer(), r, reach, width);
                }
                return combat_art::contains((delta.x() * ux + delta.y() * uy).round_integer(),
                                            (-delta.x() * uy + delta.y() * ux).round_integer(),
                                            r, reach, width);
            };

            for(enemy& e : _enemies)
            {
                if(e.spawn > 0 || e.hp <= 0 || e.last_swing == _swing_id)
                {
                    continue;
                }

                if(in_sweep(e.pos, radius(e.kind)))
                {
                    e.last_swing = _swing_id;
                    if(block_knight(e,_pos)) continue;
                    // Heavy third cut and the lunge hit half again as hard.
                    int damage = heavy || _lunge ? _damage + (_damage + 1) / 2 : _damage;
                    e.hp -= hero_hit(damage, _gear[gear_stat::damage]);
                    ++snapshot.value.hits;
                    if(_lunge) ++combo_probe.lunge_hits;
                    strike_feedback(e, _lunge ? impact_beat::lunge : heavy ? impact_beat::heavy : impact_beat::normal, _swing_id);
                    e.flash = 6;

                    if(e.kind != enemy_kind::warden)
                    {
                        int knock = heavy || _lunge ? 5 : 3;
                        e.knock = bn::fixed_point(dir.x() * knock, dir.y() * knock);
                    }

                    bn::sound_items::sfx_hit.play_optional(0.7);
                    _shake = bn::max(_shake, 3);
                    on_strike_hit(e);
                    trigger_stormcall(e.pos, nullptr);
                }
            }

            // Sword slash also smashes destructible barrels & urns in the swing arc
            for(destructible_prop& d : _destructibles)
            {
                if(d.state != 0)
                {
                    continue;
                }
                if(in_sweep(d.pos, 14))
                {
                    shatter_destructible(d);
                }
            }

            // Sword slash also cracks/collapses destructible pillars, barricades, and triggers Rune Switches!
            for(arena_prop& pr : _props)
            {
                if(! pr.destroyed && (pr.hp > 0 || pr.is_rune_switch) && in_sweep(pr.pos, 22))
                {
                    hit_arena_prop(pr);
                }
            }

            // Sword slash can also pop open an unlocked treasure chest!
            if(_chest && _chest->state == 1 && in_sweep(_chest->pos, 18))
            {
                open_chest();
            }
        }

        // A fall always costs health, even mid-dash or just after a hit.
        // Gear on a kill: heal every N kills, and a small chance to drop gear.
        void award_xp(int base_xp)
        {
            if(base_xp <= 0) return;
            int pct = 100 + camp_xp_pct(_save);
            int gained = bn::max(1, (base_xp * pct + 50) / 100);
            _run_xp += gained;
            int prev_lv = _hero_lv_live;
            _hero_xp_live = bn::min(999999, _hero_xp_live + gained);
            int cap = hero_level_cap(_save);
            int next_lv = bn::min(hero_level_from_xp(_hero_xp_live), cap);
            if(next_lv > prev_lv)
            {
                int lv_up = next_lv - prev_lv;
                _hero_lv_live = next_lv;
                _run_levels += lv_up;
                int hp_gain = lv_up * 8;
                _max_hp = bn::min(999, _max_hp + hp_gain);
                _hp = bn::min(_hp + hp_gain, _max_hp);
                _hp_display = bn::max(_hp_display, _hp);
                int atk_delta = hero_atk_bonus(next_lv) - hero_atk_bonus(prev_lv);
                if(atk_delta > 0) _damage += atk_delta;
                bn::sound_items::sfx_ember.play_optional(0.95, 1.35, 0);
                bn::string<36> msg;
                if(next_lv >= cap && int(_save.hero_ascension) < max_hero_ascension)
                {
                    msg = "LEVEL CAP! Ascend at Camp!";
                }
                else
                {
                    msg = "LEVEL UP! Lv ";
                    msg += bn::to_string<4>(next_lv);
                    msg += "  +";
                    msg += bn::to_string<4>(lv_up * 2);
                    msg += " SP";
                }
                show_banner(msg);
                _toast_timer = 115;
                refresh_hud();
            }
        }

        int player_damage_for(enemy_kind kind) const
        {
            int base = 10;
            switch(kind)
            {
            case enemy_kind::imp:
            case enemy_kind::wraith:
            case enemy_kind::glob:
                base = 10;
                break;
            case enemy_kind::bramble:
            case enemy_kind::sir_scrape:
                base = 14;
                break;
            case enemy_kind::mauler:
            case enemy_kind::hurler:
            case enemy_kind::brood_glob:
                base = 18;
                break;
            default:  // Bosses (Thornhide, Briarbill, Warden)
                base = 22;
                break;
            }
            return base + act_of_room(_current_room_num) * 2 + _save.heat * 2;
        }

        void on_kill(const bn::fixed_point& at, enemy_kind kind, bool champion)
        {
            ++_kills;
            kill_streak.kill();
            rebuild_kill_streak();
            int base_xp = is_boss(kind) ? 65 :
                          champion ? 35 :
                          (kind == enemy_kind::mauler || kind == enemy_kind::hurler || kind == enemy_kind::brood_glob) ? 18 :
                          (kind == enemy_kind::bramble || kind == enemy_kind::sir_scrape) ? 12 : 8;
            award_xp(base_xp + act_of_room(_current_room_num) * 2);
            if(champion) _run_camp_xp += 8;

            int every = _gear[gear_stat::heal_kills];
            if(every > 0 && _kills % every == 0 && _hp < _max_hp)
            {
                _hp = bn::min(_hp + 8, _max_hp);
                _hp_display = bn::max(_hp_display, _hp);
                bn::sound_items::sfx_ember.play_optional(0.6, 1.4, 0);
                refresh_hud();
            }
            if(_gear_rng.get_int(1000) < 8)   // 0.8%: a card
            {
                drop_card(at, bn::fixed(_gear_rng.get_int(360)));
            }
        }

        void rebuild_kill_streak()
        {
            _streak_sprites.clear();
            if(kill_streak.visible())
            {
                bn::string<8> value = bn::to_string<4>(kill_streak.count);
                value += "X!";
                for(char c : value)
                {
                    if(! fx_room(bn::sprite_items::kill_streak))
                    {
                        _streak_sprites.clear();    // all of it or none
                        break;
                    }
                    int frame = c == 'X' ? 10 : c == '!' ? 11 : c - '0';
                    bn::sprite_ptr sprite = bn::sprite_items::kill_streak.create_sprite(0, 0, frame);
                    sprite.set_bg_priority(0);
                    sprite.set_z_order(-20);
                    _streak_sprites.push_back(bn::move(sprite));
                }
            }
            kill_streak.glyphs = _streak_sprites.size();
        }

        void update_kill_streak()
        {
            if(! kill_streak.visible())
            {
                _streak_sprites.clear();
                kill_streak.glyphs = 0;
                return;
            }
            bn::string<8> value = bn::to_string<4>(kill_streak.count);
            value += "X!";
            int width = 2;
            int frames[5];
            for(int i = 0; i < value.size(); ++i)
            {
                char c = value[i];
                frames[i] = c == 'X' ? 10 : c == '!' ? 11 : c - '0';
                width += streak_art::widths[frames[i]] - 2;
            }
            bn::fixed_point screen = project(_pos) - _cam_pos;
            int bounce = kill_streak.age < 10 ? (kill_streak.age < 3 ? 2 : kill_streak.age < 7 ? 4 : 2) : 0;
            // Keep the small pop on screen, below the permanent HUD.
            int x = bn::clamp(screen.x().round_integer() + 29 - width / 2, -116, 116 - width);
            int y = bn::clamp(screen.y().round_integer() - 45 - bounce, -58, 76 - streak_art::height);
            for(int i = 0; i < _streak_sprites.size(); ++i)
            {
                _streak_sprites[i].set_position(x + 16, y + 16);
                x += streak_art::widths[frames[i]] - 2;
            }
        }

        void hurt_hero(int raw_dmg = 12, bool fall = false)
        {
            if(_hp <= 0 || (! fall && (_invuln > 0 || _motor.invulnerable())))
            {
                return;
            }

            int block = _gear[gear_stat::defence] + hero_sub_rank(_save, hero_sub_stat::def_guard) * 3;
            if(! fall && block > 0 && _gear_rng.get_int(100) < block)
            {
                // Shrugged off: a short grace instead of damage.
                ++gear_probe.blocks;
                _invuln = 20;
                bn::sound_items::sfx_hit.play_optional(0.5, 0.7, 0);
                return;
            }

            int sub_arm = hero_sub_rank(_save, hero_sub_stat::def_armor);
            int sub_grc = hero_sub_rank(_save, hero_sub_stat::def_grace);
            int def = fall ? 0 : (hero_def_bonus(_hero_lv_live) + sub_arm * 2);
            int dmg = bn::max(3, raw_dmg - def);
            _hp = bn::max(0, _hp - dmg);
            _hp_drain_hold = 14;
            _invuln = 60 + sub_grc * 6;
            _hit_flash = 8;
            _shake = 8;
            bn::sound_items::sfx_hurt.play_optional(0.8);
            refresh_hud();
        }

        // -------------------------------------------------------------- enemies

        bool launch_stone(const bn::fixed_point& from, const bn::fixed_point& target, int flight = 0,
                          int lift = 24, int peak = 30, int delay = 0, bool debris = false)
        {
            if(_stones.full() || ! fx_fits(bn::sprite_items::cairn_stone, 3, 0)) return false;
            _stones.push_back(thrown_stone{
                bn::sprite_items::cairn_stone.create_sprite(project(from, lift)),
                bn::sprite_items::mauler_mark.create_sprite(project(target)),
                bn::sprite_items::shadow.create_sprite(project(from)), from, target, 0,
                flight > 0 ? flight : enemy_art::hurler::flight_ticks, lift, peak, delay, debris });
            auto& stone = _stones.back();
            stone.sprite.set_visible(delay == 0);
            stone.shadow.set_visible(delay == 0);
            stone.sprite.set_camera(_camera);
            stone.marker.set_camera(_camera);
            stone.marker.set_z_order(900);
            stone.shadow.set_camera(_camera);
            stone.shadow.set_z_order(1000);
            stone.shadow.set_blending_enabled(true);
            if(! debris) ++enemy_probe.stones_thrown;
            if(delay == 0) bn::sound_items::sfx_slash.play_optional(0.35, 0.65, 0);
            return true;
        }

        // More stones after the first: one ahead of a hero on the move, and
        // from a fierce thrower one to each side as well.
        void follow_up_stone(const enemy& e, int number)
        {
            if(number > (fierce(e) ? 3 : 1)) return;
            bn::fixed_point lead(_motor.vel().x() * 26, _motor.vel().y() * 26);
            bn::fixed_point dir = from_angle(angle_between(e.pos, _pos), 1);
            bn::fixed_point side(-dir.y() * 28, dir.x() * 28);
            bn::fixed_point target = _pos + lead;
            if(number == 2) target += side;
            if(number == 3) target -= side;
            launch_stone(e.pos, clamp_to_arena(target, 4), 36, 24, 34, 2 + number * 5, true);
        }

        // Rubble rolls out from a slam: room to slip between, or dash through.
        void roll_stones(const bn::fixed_point& from, int count)
        {
            bn::fixed step = bn::fixed(360) / count;
            bn::fixed offset = angle_between(from, _pos) + step / 2;
            for(int i = 0; i < count && ! _projectiles.full(); ++i)
            {
                bn::fixed angle = offset + step * i;
                while(angle >= 360) angle -= 360;
                bn::optional<bn::sprite_ptr> sprite =
                        bn::sprite_items::cairn_stone.create_sprite_optional(project(from, 5));
                if(! sprite) return;
                sprite->set_camera(_camera);
                _projectiles.push_back(projectile{ bn::move(*sprite), from + from_angle(angle, 14),
                                                   from_angle(angle, enemy_speed(1.25)), 50, true });
            }
        }

        void clear_stones()
        {
            _stones.clear();
            _thorns.clear();
            boss_probe.thorns_active = 0;
            enemy_probe.stones_active = 0;
            enemy_probe.stone_age = -1;
            enemy_probe.stone_lift = 0;
        }

        void update_stones()
        {
            enemy_probe.stone_age = -1;
            enemy_probe.stone_lift = 0;
            for(auto it = _stones.begin(); it != _stones.end();)
            {
                if(it->debris) ++boss_probe.debris_active;
                if(it->delay > 0)
                {
                    // Waiting its turn in a volley: the landing mark already blinks.
                    if(--it->delay == 0)
                    {
                        it->sprite.set_visible(true);
                        it->shadow.set_visible(true);
                        bn::sound_items::sfx_slash.play_optional(0.4, 0.55, 0);
                    }
                    set_frame(it->marker, bn::sprite_items::mauler_mark, (it->delay / 5) % 2);
                    ++it;
                    continue;
                }
                ++it->age;
                bn::fixed t = bn::fixed(bn::min(it->age, it->flight)) / it->flight;
                bn::fixed_point pos = it->start + (it->target - it->start) * t;
                int lift = ((1 - t) * it->lift + 4 * it->peak * t * (1 - t)).round_integer();
                bool airborne = it->age < it->flight;
                it->sprite.set_position(project(pos, lift));
                it->sprite.set_z_order(depth_z(pos) - 2);
                set_frame(it->sprite, bn::sprite_items::cairn_stone, (it->age / 4) % 4);
                it->sprite.set_visible(airborne);
                it->shadow.set_position(project(pos));
                it->shadow.set_visible(airborne);
                set_frame(it->marker, bn::sprite_items::mauler_mark, airborne ? (it->age / 5) % 2 : 2);
                if(it->age == it->flight)
                {
                    int old_hp = _hp;
                    int radius = enemy_art::hurler::splash_radius + hero_radius;
                    if(dist2(it->target, _pos) < radius * radius) hurt_hero();
                    if(it->debris)
                    {
                        if(_hp < old_hp) ++boss_probe.debris_hits;
                        _shake = bn::max(_shake, 2);
                    }
                    else
                    {
                        ++enemy_probe.stones_landed;
                        if(_hp < old_hp) enemy_probe.stone_damage_age = it->age;
                    }
                    _fx.spawn(fx_kind::step_dust, it->target, false, 2);
                    bn::sound_items::sfx_boom.play_optional(0.35, 1.2, 0);
                }
                if(! it->debris)
                {
                    enemy_probe.stone_age = it->age;
                    enemy_probe.stone_lift = lift;
                    enemy_probe.stone_target_x = it->target.x().data();
                    enemy_probe.stone_target_y = it->target.y().data();
                }
                if(it->age >= it->flight + 6) it = _stones.erase(it);
                else ++it;
            }
            enemy_probe.stones_active = _stones.size();
        }

        void fire(const bn::fixed_point& from, bn::fixed angle, bn::fixed speed, int delay = 0)
        {
            while(angle >= 360) angle -= 360;
            while(angle < 0) angle += 360;
            if(_projectiles.full())
            {
                return;
            }

            bn::optional<bn::sprite_ptr> sprite =
                    bn::sprite_items::fireball.create_sprite_optional(project(from, fireball_lift));
            if(! sprite)
            {
                return;
            }
            sprite->set_visible(delay == 0);
            _projectiles.push_back(projectile{ bn::move(*sprite), from, from_angle(angle, speed), 300, false, delay });
            _projectiles.back().sprite.set_camera(_camera);
        }

        void crash_debris(const enemy& e)
        {
            // The impact tears up stones and Thornhide flings them at the hero:
            // a volley of high lobs, one after another, each landing on a
            // blinking mark. The first lands where the hero stands, the rest
            // to either side, and in phase two one where they're heading, so
            // standing still or running straight on gets hit: dash out.
            bool two = e.boss_phase == 2;
            int count = two ? 5 : 3;
            int flight = two ? 30 : 34;
            int gap = two ? 5 : 7;
            bn::fixed_point dir = from_angle(angle_between(e.pos, _pos), 1);   // one world unit
            bn::fixed_point side(-dir.y(), dir.x());
            bn::fixed_point lead(_motor.vel().x() * flight / 2, _motor.vel().y() * flight / 2);
            const bn::fixed_point offsets[5] = {
                bn::fixed_point(0, 0),
                side * 26,
                side * -26,
                lead + dir * 6,
                dir * 30,
            };
            bn::fixed_point hand = e.pos + dir * 10;
            for(int i = 0; i < count; ++i)
            {
                bn::fixed_point target = clamp_to_arena(_pos + offsets[i], 4);
                if(launch_stone(hand, target, flight, 30, 44, i * gap, true))
                {
                    if(two) ++boss_probe.phase_two_debris;
                    else ++boss_probe.phase_one_debris;
                }
            }
            ++boss_probe.debris_bursts;
        }

        void drop_embers(const bn::fixed_point& at, int count)
        {
            for(int i = 0; i < count && ! _pickups.full(); ++i)
            {
                bn::fixed_point p = clamp_to_arena(bn::fixed_point(at.x() + _rng.get_int(-6, 7),
                                                                   at.y() + _rng.get_int(-6, 7)), 2);
                if(! fx_room(bn::sprite_items::ember))
                {
                    add_embers(1);      // no room to drop it: straight to the purse
                    continue;
                }
                _pickups.push_back(pickup{ bn::sprite_items::ember.create_sprite(project(p, 3)), p, 1 });
                _pickups.back().sprite.set_camera(_camera);
                _pickups.back().sprite.set_z_order(500);
            }
        }

        void spawn_mini_globs_from(const bn::fixed_point& origin, int want_count)
        {
            // Cap active mini Ember Globs at 4 so the Brood Glob creates exciting
            // swarm pressure without ever flooding the arena or overflowing sprites.
            int active_globs = 0;
            for(const enemy& other : _enemies)
            {
                if(other.kind == enemy_kind::glob && other.hp > 0)
                {
                    ++active_globs;
                }
            }
            int can_spawn = bn::min(want_count, bn::max(0, bn::min(4 - active_globs, crowd_limit + 1 - alive_enemies())));
            static constexpr int off_x[4] = { -22, 22, 0, 0 };
            static constexpr int off_y[4] = { 0, 0, -20, 20 };
            int spawned = 0;
            for(int k = 0; k < 4 && spawned < can_spawn && ! _enemies.full(); ++k)
            {
                bn::fixed_point p(origin.x() + off_x[k], origin.y() + off_y[k]);
                if(! _room.can_stand(p, false))
                {
                    p = origin;
                }
                p = _room.push_out_of_solids(p, 8, false);
                add_enemy(enemy_kind::glob, p);
                if(! _enemies.empty())
                {
                    // Snappy pop-in right out of the Brood Glob's splash!
                    _enemies.back().spawn = 14;
                    _enemies.back().sprite.set_visible(true);
                    _enemies.back().timer = 32;
                    _fx.spawn(fx_kind::burst, p, false, 2);
                }
                ++spawned;
            }
        }

        void spawn_boss_miniboss(const bn::fixed_point& boss_pos, enemy_kind kind)
        {
            if(_enemies.full() || ! fx_fits(enemy_item(kind), 1, 0))
            {
                return;
            }
            // Pick a clean open floor spot flanking the mega-boss
            bn::fixed side = angle_between(boss_pos, _pos) + (_rng.get_int(2) == 0 ? 85 : -85);
            bn::fixed_point p = boss_pos;
            for(int r = 56; r >= 24; r -= 8)
            {
                bn::fixed_point q = clamp_to_arena(boss_pos + from_angle(side, r), 16);
                if(_room.can_stand(q, false))
                {
                    p = _room.push_out_of_solids(q, 12, false);
                    break;
                }
            }
            add_enemy(kind, p);
            if(! _enemies.empty())
            {
                _enemies.back().spawn = spawn_reveal;
                _enemies.back().sprite.set_visible(true);
            }
            _fx.spawn(fx_kind::burst, p, false, 4);
            _fx.spawn(fx_kind::step_dust, p, false, 2);
            bn::sound_items::sfx_boom.play_optional(0.7, 0.85, 0);
            _shake = bn::max(_shake, 8);
            const char* label = kind == enemy_kind::brood_glob ? "Brood Glob Summoned!" :
                                kind == enemy_kind::hurler ? "Cairn Hurler Summoned!" :
                                "Mauler Summoned!";
            show_banner(label);
            _toast_timer = 75;
        }

        void update_knight(enemy& e, bn::fixed d2, bn::fixed to_hero)
        {
            knight_probe.tick=e.attack_tick;
            if(e.attack_tick<0)
            {
                if(e.timer>0) --e.timer;
                if(e.state==1 && e.timer>knight_art::cooldown-12)
                {
                    e.pos-=from_angle(e.attack_angle,bn::fixed(0.35));
                    e.facing_left=project(e.attack_target).x()>=project(e.pos).x();
                }
                else
                {
                    e.state=0;
                    if(d2>24*24) e.pos+=from_angle(to_hero,chase(0.45));
                    else if(d2<14*14) e.pos-=from_angle(to_hero,bn::fixed(0.2));
                }
                if(e.timer==0 && d2<42*42)
                {
                    // Never begin an invisible attack if its essential reticle
                    // cannot be allocated. Retry after room resources settle.
                    e.attack_marker=bn::sprite_items::mauler_mark.create_sprite_optional(project(e.pos));
                    if(!e.attack_marker) { e.timer=12; return; }
                    e.attack_marker->set_camera(_camera);
                    e.attack_marker->set_z_order(900);
                    e.attack_tick=0;
                    e.knock=bn::fixed_point();
                }
            }
            if(e.attack_tick>=0)
            {
                e.knock=bn::fixed_point(); // planted feet through lock and impact
                if(e.attack_tick<knight_art::lock_tick)
                {
                    e.attack_angle=angle_between(e.pos,_pos);
                    e.attack_target=dist2(e.pos,_pos)<=knight_art::reach*knight_art::reach ?
                        _pos : e.pos+from_angle(e.attack_angle,knight_art::reach);
                    e.facing_left=project(e.attack_target).x()<project(e.pos).x();
                }
                if(e.attack_marker)
                {
                    if(e.attack_tick>knight_art::impact_tick) e.attack_marker.reset();
                    else
                    {
                        e.attack_marker->set_position(project(e.attack_target));
                        set_frame(*e.attack_marker,bn::sprite_items::mauler_mark,
                            e.attack_tick==knight_art::impact_tick ? 2 : e.attack_tick>=knight_art::lock_tick ? 1 : 0);
                    }
                }
                if(e.attack_tick==knight_art::impact_tick)
                {
                    knight_probe.last_slam_tick=e.attack_tick;
                    ++knight_probe.slams;
                    _fx.spawn(fx_kind::step_dust,e.attack_target,e.facing_left,2);
                    bn::sound_items::sfx_boom.play_optional(0.5,0.7,0);
                    _quake=quake_frames;
                }
            }
        }

        void update_enemies()
        {
            bn::vector<bn::fixed_point, 4> brood_spawns;
            int brood_spawn_counts[4] = { 0, 0, 0, 0 };
            bn::vector<bn::fixed_point, 2> boss_miniboss_pos;
            enemy_kind boss_miniboss_kind[2] = { enemy_kind::hurler, enemy_kind::brood_glob };
            int nearest_target = 2147483647;
            enemy_probe.target_kind = -1;
            knight_probe.active=0;
            if(_spawn_sfx_wait > 0)
            {
                --_spawn_sfx_wait;
            }

            for(enemy& e : _enemies)
            {
                ++e.anim;
                if(e.block_cooldown>0) --e.block_cooldown;
                if(e.block_jolt>0) --e.block_jolt;
                if(e.kind==enemy_kind::sir_scrape && e.hp>0) ++knight_probe.active;

                if(e.spawn > 0)
                {
                    --e.spawn;

                    if(e.spawn > spawn_reveal)
                    {
                        // Telegraph: only the scorch mark shows, flickering faster as it nears.
                        int rate = e.spawn > spawn_reveal + 16 ? 8 : 4;
                        e.shadow.set_visible((e.spawn / rate) % 2 == 0);
                        place_enemy(e);
                        continue;
                    }

                    if(e.spawn == spawn_reveal)
                    {
                        e.sprite.set_visible(true);
                        e.shadow.set_visible(true);
                        _fx.spawn(fx_kind::burst, e.pos, _rng.get_int(2) == 0, 3);

                        if(e.kind == enemy_kind::warden)
                        {
                            _shake = bn::max(_shake, 10);
                            bn::sound_items::sfx_boom.play_optional(0.8);
                        }
                        else if(_spawn_sfx_wait == 0)
                        {
                            bn::sound_items::sfx_boom.play_optional(0.3, 1.6, 0);
                            _spawn_sfx_wait = 6;
                        }
                    }

                    int flash_frame = e.kind == enemy_kind::imp ? enemy_art::hound::flash_frame :
                            e.kind == enemy_kind::sir_scrape ? knight_art::flash_frame :
                            e.kind == enemy_kind::wraith ? enemy_art::wisp::flash_frame :
                            e.kind == enemy_kind::glob ? enemy_art::glob::flash_frame :
                            e.kind == enemy_kind::brood_glob ? enemy_art::brood_glob::flash_frame :
                            e.kind == enemy_kind::briarbill ? 13 :
                            e.kind == enemy_kind::bramble ? enemy_art::bramble::flash_frame :
                            e.kind == enemy_kind::mauler ? enemy_art::mauler::flash_frame :
                            e.kind == enemy_kind::hurler ? enemy_art::hurler::flash_frame :
                            e.kind == enemy_kind::thornhide ? boss_art::flash_frame : 4;
                    const bn::sprite_item& item = enemy_item(e.kind);
                    show_enemy_frame(e, item, (e.spawn / 3) % 2 ? flash_frame : 0);
                    if(e.body_part) e.body_part->set_tiles(bn::sprite_items::thornhide_r.tiles_item(), (e.spawn / 3) % 2 ? flash_frame : 0);
                    place_enemy(e);
                    if(e.spawn == 0 && e.kind == enemy_kind::glob) e.anim = 0;
                    continue;
                }

                if(e.hp <= 0)
                {
                    if(e.kind != enemy_kind::warden)
                    {
                        if(e.death_tick < 0)
                        {
                            if(e.kind == enemy_kind::thornhide)
                            {
                                // Its summoned Bramblebeaks fall with it.
                                for(enemy& other : _enemies)
                                {
                                    if(&other != &e && ! is_boss(other.kind) && other.hp > 0) other.hp = 0;
                                }
                                // Nothing it threw lands after it falls.
                                for(auto st = _stones.begin(); st != _stones.end();)
                                {
                                    if(st->debris) st = _stones.erase(st);
                                    else ++st;
                                }
                                for(auto pr = _projectiles.begin(); pr != _projectiles.end();)
                                {
                                    if(pr->thorn || pr->debris) pr = _projectiles.erase(pr);
                                    else ++pr;
                                }
                            }
                            e.death_tick = 0;
                            if(e.kind==enemy_kind::sir_scrape) ++knight_probe.deaths;
                            if(material_of(e.kind) == impact_material::stone)
                                _impacts.submit({e.generation, 0, 3, _save.active_hero,
                                    material_of(e.kind), impact_beat::normal, e.pos, _avatar.palette(),
                                    e.sprite.palette(), false, true, false, 0});
                            e.attack_tick = -1;
                            e.knock = bn::fixed_point();
                            e.flash = 0;
                            e.shadow.set_visible(false);
                            e.attack_marker.reset();
                            if(e.kind == enemy_kind::mauler) enemy_probe.mauler_marker = 0;
                            if(! is_boss(e.kind))
                            {
                                // Rooms are long, so every other small foe drops one.
                                drop_embers(e.pos, e.kind == enemy_kind::brood_glob ? 3 :
                                                   e.kind == enemy_kind::mauler || e.kind == enemy_kind::hurler ? 2 :
                                                   e.kind == enemy_kind::wraith ? 1 : _kills % 2);
                                if(e.kind == enemy_kind::brood_glob)
                                {
                                    // Giant Brood Glob splits into 2 final mini Ember Globs on death!
                                    if(! brood_spawns.full())
                                    {
                                        brood_spawn_counts[brood_spawns.size()] = 2;
                                        brood_spawns.push_back(e.pos);
                                    }
                                    _fx.spawn(fx_kind::burst, e.pos, false, 4);
                                    bn::sound_items::sfx_boom.play_optional(0.75, 0.9, 0);
                                    _shake = bn::max(_shake, 8);
                                }
                                ++enemy_probe.deaths_started;
                                if(e.elite)
                                {
                                    e.crest.reset();
                                    drop_embers(e.pos, 4);
                                    // One elite in five drops a card; a mini-boss always does, Uncommon or better.
                                    if(e.champion || _gear_rng.get_int(100) < 20)
                                    {
                                        drop_card(e.pos, bn::fixed(_gear_rng.get_int(360)), e.champion ? 1 : 0);
                                    }
                                    ++pressure_probe.elite_kills;
                                    // Elites carry a gem: kept at once, even if you burn out.
                                    find_gems(1);
                                    hit_pause(8);
                                    _shake = bn::max(_shake, 6);
                                }
                                on_kill(e.pos, e.kind, e.champion);
                            }
                        }
                        else ++e.death_tick;
                        update_enemy_sprite(e);
                    }
                    continue;
                }

                // Volt Boomerang / shock stun: enemy freezes in place with a crackling flash
                if(e.status.stun_timer > 0)
                {
                    --e.status.stun_timer;
                    e.flash = ((e.status.stun_timer / 4) % 2) ? 2 : 0;
                    place_enemy(e);
                    update_enemy_sprite(e);
                    continue;
                }

                bn::fixed_point prev_epos = e.pos;
                int tx = (e.pos.x() - _pos.x()).round_integer();
                int ty = (e.pos.y() - _pos.y()).round_integer();
                int target_distance = tx * tx + ty * ty;
                if(target_distance < nearest_target)
                {
                    nearest_target = target_distance;
                    enemy_probe.target_x = e.pos.x().data();
                    enemy_probe.target_y = e.pos.y().data();
                    enemy_probe.target_kind = int(e.kind);
                }
                bn::fixed d2 = dist2(e.pos, _pos);
                // Walkers head round corners and over bridges; floaters go straight.
                if(e.kind != enemy_kind::wraith && --e.route_wait <= 0)
                {
                    // Every few frames is plenty, and foes take turns.
                    e.route = _room.steer(e.pos, _pos);
                    e.route_direct = e.route == _pos;
                    e.route_wait = pace::route_every();
                }
                bn::fixed to_hero = angle_between(e.pos, e.route_direct ? _pos : e.route);
                if(e.attack_tick < 0 && (e.kind != enemy_kind::thornhide || e.state == 0))
                {
                    e.facing_left = project(_pos).x() < project(e.pos).x();
                    e.facing_back = project(_pos).y() < project(e.pos).y();
                }

                switch(e.kind)
                {
                case enemy_kind::sir_scrape:
                    update_knight(e,d2,to_hero);
                    break;
                case enemy_kind::thornhide:
                    update_thornhide(e, d2, to_hero);
                    break;
                case enemy_kind::briarbill:
                    update_briarbill(e, d2, to_hero, boss_miniboss_pos, boss_miniboss_kind);
                    break;
                case enemy_kind::hurler:
                    if(e.attack_tick < 0)
                    {
                        if(d2 > 95 * 95) e.pos += from_angle(to_hero, chase(0.5));
                        else if(d2 < 65 * 65) e.pos -= from_angle(to_hero, chase(0.55));
                        if(e.timer > 0) --e.timer;
                        if(e.flash == 6) e.timer -= 14;         // cut it and it answers sooner
                        if(e.timer <= 0 && d2 < 150 * 150)
                        {
                            e.attack_tick = 0;
                            e.attack_angle = to_hero;
                            e.attack_target = _pos;
                            if(! e.attack_marker)
                            {
                                e.attack_marker = bn::sprite_items::mauler_mark.create_sprite(project(e.attack_target));
                                e.attack_marker->set_camera(_camera);
                                e.attack_marker->set_z_order(900);
                            }
                        }
                    }
                    if(e.attack_marker)
                    {
                        e.attack_marker->set_visible(e.attack_tick >= 0 && e.attack_tick < enemy_art::hurler::release_tick);
                        e.attack_marker->set_position(project(e.attack_target));
                        set_frame(*e.attack_marker, bn::sprite_items::mauler_mark, (_walk_tick / 5) % 2);
                    }
                    if(e.attack_tick == enemy_art::hurler::release_tick)
                    {
                        launch_stone(e.pos, e.attack_target);
                    }
                    else if(e.attack_tick > enemy_art::hurler::release_tick)
                    {
                        // One a frame: launching them together would drop a frame.
                        follow_up_stone(e, e.attack_tick - enemy_art::hurler::release_tick);
                    }
                    enemy_probe.hurler_attack_tick = e.attack_tick;
                    enemy_probe.hurler_target_x = e.attack_target.x().data();
                    enemy_probe.hurler_target_y = e.attack_target.y().data();
                    break;

                case enemy_kind::bramble:
                    if(e.attack_tick < 0)
                    {
                        if(e.timer > 0) --e.timer;
                        e.pos += from_angle(to_hero, chase(0.9));
                        if(e.timer <= 0 && d2 < 52 * 52)
                        {
                            e.attack_tick = 0;
                            e.attack_angle = to_hero;
                        }
                    }
                    else if(e.attack_tick >= enemy_art::bramble::active_start && e.attack_tick < enemy_art::bramble::active_end)
                    {
                        e.pos += from_angle(e.attack_angle, enemy_speed(3.5));
                        if(e.attack_tick == enemy_art::bramble::active_start)
                        {
                            ++enemy_probe.bramble_rushes;
                            bn::sound_items::sfx_dash.play_optional(0.3, 1.5, 0);
                        }
                    }
                    enemy_probe.bramble_attack_tick = e.attack_tick;
                    enemy_probe.bramble_attack_angle = e.attack_angle.data();
                    break;

                case enemy_kind::mauler:
                    if(e.attack_tick < 0)
                    {
                        if(e.timer > 0) --e.timer;
                        if(e.flash == 6) e.timer -= 14;         // cut it and it answers sooner
                        e.pos += from_angle(to_hero, chase(0.6));
                        if(e.timer <= 0 && d2 < 58 * 58)
                        {
                            // It slams where the hero is heading, as far as its arms reach.
                            bn::fixed_point aim = _pos + bn::fixed_point(_motor.vel().x() * 14, _motor.vel().y() * 14);
                            e.attack_tick = 0;
                            e.attack_angle = angle_between(e.pos, aim);
                            e.attack_target = dist2(e.pos, aim) < 46 * 46 ? aim : e.pos + from_angle(e.attack_angle, 46);
                            if(! e.attack_marker)
                            {
                                e.attack_marker = bn::sprite_items::mauler_mark.create_sprite(project(e.attack_target));
                                e.attack_marker->set_camera(_camera);
                                e.attack_marker->set_z_order(900);
                            }
                        }
                    }
                    if(e.attack_marker)
                    {
                        bool shown = e.attack_tick >= 0 && e.attack_tick < enemy_art::mauler::active_end;
                        e.attack_marker->set_visible(shown);
                        e.attack_marker->set_position(project(e.attack_target));
                        set_frame(*e.attack_marker, bn::sprite_items::mauler_mark, e.attack_tick >= enemy_art::mauler::impact_tick ? 2 : (_walk_tick / 5) % 2);
                        enemy_probe.mauler_marker = int(shown);
                        if(shown && e.attack_tick < enemy_art::mauler::impact_tick) ++enemy_probe.mauler_warning_frames;
                    }
                    if(e.attack_tick == enemy_art::mauler::impact_tick)
                    {
                        ++enemy_probe.mauler_slams;
                        bn::sound_items::sfx_boom.play_optional(0.5, 0.8, 0);
                        _shake = bn::max(_shake, 5);
                        _fx.spawn(fx_kind::step_dust, e.attack_target, false, 2);
                        if(fierce(e)) roll_stones(e.attack_target, e.champion && _current_room_num > rooms_per_act ? 8 : 6);
                    }
                    enemy_probe.mauler_attack_tick = e.attack_tick;
                    enemy_probe.mauler_attack_angle = e.attack_angle.data();
                    enemy_probe.mauler_target_x = e.attack_target.x().data();
                    enemy_probe.mauler_target_y = e.attack_target.y().data();
                    break;

                case enemy_kind::glob:
                    if(e.attack_tick < 0)
                    {
                        if(e.timer > 0) --e.timer;
                        int phase = combat_art::pose_at(e.anim % enemy_art::glob::move_duration, enemy_art::glob::move_ticks);
                        if(phase == 0 || phase >= 4) e.attack_angle = to_hero;
                        if(e.timer <= 0 && d2 < 30 * 30 && (phase == 0 || phase >= 4))
                        {
                            e.attack_tick = 0;
                            e.attack_angle = to_hero;
                        }
                        else if(phase >= 1 && phase <= 3)
                        {
                            e.pos += from_angle(e.attack_angle, enemy_speed(1.0));
                        }
                    }
                    else
                    {
                        int phase = combat_art::pose_at(e.attack_tick, enemy_art::glob::attack_ticks);
                        if(phase == 1 || phase == 2) e.pos += from_angle(e.attack_angle, enemy_speed(1.4));
                        if(e.attack_tick == enemy_art::glob::active_start)
                        {
                            ++enemy_probe.glob_landings;
                            bn::sound_items::sfx_boom.play_optional(0.25, 1.3, 0);
                        }
                    }
                    break;

                case enemy_kind::brood_glob:
                    if(e.attack_tick < 0)
                    {
                        if(e.timer > 0) --e.timer;
                        int phase = combat_art::pose_at(e.anim % enemy_art::brood_glob::move_duration, enemy_art::brood_glob::move_ticks);
                        if(phase == 2)
                        {
                            // Heavy forward hop toward the hero
                            e.pos += from_angle(to_hero, enemy_speed(0.85));
                        }
                        else if(phase == 1)
                        {
                            e.attack_angle = to_hero;
                        }
                        if(e.timer <= 0 && (d2 < 120 * 120 || e.timer <= -30))
                        {
                            e.attack_tick = 0;
                            e.attack_angle = to_hero;
                        }
                    }
                    else
                    {
                        // It leaps as it swells, and lands where the hero was.
                        if(e.attack_tick >= 12 && e.attack_tick < enemy_art::brood_glob::impact_tick && d2 > 6 * 6)
                        {
                            e.pos += from_angle(e.attack_angle, chase(e.elite ? bn::fixed(3.2) : bn::fixed(2.2)));
                        }
                        if(e.attack_tick == 12)
                        {
                            // Windup swell telegraph dust
                            _fx.spawn(fx_kind::step_dust, e.pos, false, 2);
                        }
                        if(e.attack_tick == enemy_art::brood_glob::impact_tick)
                        {
                            // Brood Slam! Shockwave + spawn 2 mini Ember Globs!
                            if(e.elite)
                            {
                                for(int i = 0; i < 8; ++i) fire(e.pos, bn::fixed(45 * i) + e.attack_angle / 8, enemy_speed(0.95));
                            }
                            _fx.spawn(fx_kind::burst, e.pos, false, 3);
                            _fx.spawn(fx_kind::step_dust, e.pos, false, 2);
                            bn::sound_items::sfx_boom.play_optional(0.65, 0.95, 0);
                            _shake = bn::max(_shake, 6);
                            if(! brood_spawns.full())
                            {
                                brood_spawn_counts[brood_spawns.size()] = 2;
                                brood_spawns.push_back(e.pos);
                            }
                            // Biome Mega-Bosses (Mire Matriarch, Crystal Behemoth, Glacier Sovereign)
                            // summon a mini-boss lieutenant at 50% HP!
                            if(e.elite && is_boss_room_num(_current_room_num) && e.boss_phase == 0 && e.hp * 2 <= e.max_hp)
                            {
                                e.boss_phase = 1;
                                if(! boss_miniboss_pos.full())
                                {
                                    enemy_kind mb = _current_room_num == 4 * rooms_per_act ? enemy_kind::mauler : enemy_kind::hurler;
                                    boss_miniboss_kind[boss_miniboss_pos.size()] = mb;
                                    boss_miniboss_pos.push_back(e.pos);
                                }
                            }
                        }
                    }
                    break;

                case enemy_kind::imp:
                    if(e.attack_tick < 0)
                    {
                        if(e.timer > 0) --e.timer;
                        e.pos += from_angle(to_hero, chase(0.72));
                        if(e.timer <= 0 && d2 < 26 * 26)
                        {
                            e.attack_tick = 0;
                            e.attack_angle = to_hero;
                        }
                    }
                    else if(e.attack_tick >= enemy_art::hound::active_start &&
                            e.attack_tick < enemy_art::hound::active_end)
                    {
                        e.pos += from_angle(e.attack_angle, enemy_speed(1.5));
                    }
                    break;

                case enemy_kind::wraith:
                    if(e.attack_tick < 0 && d2 > 70 * 70)
                    {
                        e.pos += from_angle(to_hero, enemy_speed(0.3));
                    }
                    else if(e.attack_tick < 0 && d2 < 45 * 45)
                    {
                        e.pos -= from_angle(to_hero, enemy_speed(0.3));
                    }

                    if(e.attack_tick < 0 && --e.timer <= 0)
                    {
                        e.attack_tick = 0;
                        e.attack_angle = to_hero;
                    }
                    if(e.attack_tick == enemy_art::wisp::release_tick)
                    {
                        if(! _projectiles.full())
                        {
                            fire(e.pos, e.attack_angle, enemy_speed(1.0));
                            ++enemy_probe.casts;
                        }
                    }
                    break;

                default:
                    update_warden(e, d2, to_hero);
                    // Mega-Boss (Sunstone Warden / The Warden) summons mini-bosses at 65% & 35% HP!
                    if(e.kind == enemy_kind::warden && e.hp > 0)
                    {
                        if(e.boss_phase == 0 && e.hp * 100 <= e.max_hp * 65)
                        {
                            e.boss_phase = 1;
                            if(! boss_miniboss_pos.full())
                            {
                                enemy_kind mb = _current_room_num == 3 * rooms_per_act ? enemy_kind::hurler : enemy_kind::brood_glob;
                                boss_miniboss_kind[boss_miniboss_pos.size()] = mb;
                                boss_miniboss_pos.push_back(e.pos);
                            }
                        }
                        else if(e.boss_phase == 1 && e.hp * 100 <= e.max_hp * 35)
                        {
                            e.boss_phase = 2;
                            if(! boss_miniboss_pos.full())
                            {
                                enemy_kind mb = _current_room_num == 3 * rooms_per_act ? enemy_kind::brood_glob : enemy_kind::hurler;
                                boss_miniboss_kind[boss_miniboss_pos.size()] = mb;
                                boss_miniboss_pos.push_back(e.pos);
                            }
                        }
                    }
                    break;
                }

                if(e.elite && e.attack_tick < 0) e.pos += (e.pos - prev_epos) / 3;
                if(e.status.slow_timer > 0)
                {
                    --e.status.slow_timer;
                    if(! is_boss(e.kind))
                    {
                        e.pos = prev_epos + (e.pos - prev_epos) / 2;
                    }
                }
                if(e.kind==enemy_kind::sir_scrape && e.attack_tick>=0) e.knock=bn::fixed_point();
                if(e.kind==enemy_kind::sir_scrape && (bn::abs(e.knock.x())+bn::abs(e.knock.y()))>bn::fixed(0.1)) ++knight_probe.push_frames;
                if(e.kind != enemy_kind::thornhide && e.kind != enemy_kind::briarbill) e.pos += (e.kind == enemy_kind::mauler || e.kind == enemy_kind::hurler || e.kind == enemy_kind::brood_glob) ? e.knock / 4 : e.knock;
                e.knock = bn::fixed_point(e.knock.x() * bn::fixed(0.75), e.knock.y() * bn::fixed(0.75));
                bool can_float = e.kind == enemy_kind::wraith || (e.kind == enemy_kind::briarbill && e.state == 2);
                bn::fixed_point desired = e.pos;
                e.pos = _room.move(prev_epos, e.pos, e.kind == enemy_kind::thornhide ? 18 : bn::min(radius(e.kind), 10), can_float);
                if(e.kind == enemy_kind::thornhide && e.state == 2 && dist2(e.pos, desired) > 1)
                {
                    e.state = 5;
                    e.timer = 54;
                    e.boss_combo = 0;
                    ++boss_probe.wall_staggers;
                    crash_debris(e);
                    _shake = bn::max(_shake, 8);
                    bn::sound_items::sfx_boom.play_optional(0.65, 0.8, 0);
                }

                bool hound_active = e.kind == enemy_kind::imp &&
                        e.attack_tick >= enemy_art::hound::active_start && e.attack_tick < enemy_art::hound::active_end;
                if(hound_active)
                {
                    bn::fixed_point facing = from_angle(e.attack_angle, 1);
                    bn::fixed_point delta = _pos - e.pos;
                    hound_active = delta.x() * facing.x() + delta.y() * facing.y() >= -4;
                }
                int touch = radius(e.kind) + 4 + (hound_active ? 8 : 0);
                bool glob_active = e.kind == enemy_kind::glob && e.attack_tick >= enemy_art::glob::active_start &&
                                   e.attack_tick < enemy_art::glob::active_end;
                bool brood_active = e.kind == enemy_kind::brood_glob && e.attack_tick >= enemy_art::brood_glob::active_start &&
                                    e.attack_tick < enemy_art::brood_glob::active_end;
                if(e.kind == enemy_kind::glob) touch = enemy_art::glob::splash_radius + 4;
                if(e.kind == enemy_kind::brood_glob) touch = brood_active ? enemy_art::brood_glob::splash_radius + 4 : radius(e.kind) + 2;
                bool can_hurt = e.kind == enemy_kind::imp ? hound_active :
                                e.kind == enemy_kind::glob ? glob_active :
                                e.kind == enemy_kind::brood_glob ? (brood_active || e.attack_tick < 0) : true;
                if(e.kind == enemy_kind::bramble)
                {
                    can_hurt = e.attack_tick >= enemy_art::bramble::active_start && e.attack_tick < enemy_art::bramble::active_end;
                    touch += 4;
                }
                bool mauler_hit = e.kind == enemy_kind::mauler &&
                        e.attack_tick >= enemy_art::mauler::active_start && e.attack_tick < enemy_art::mauler::active_end &&
                        dist2(e.attack_target, _pos) < (enemy_art::mauler::splash_radius + 4) * (enemy_art::mauler::splash_radius + 4);
                if(e.kind == enemy_kind::mauler || e.kind == enemy_kind::hurler || e.kind==enemy_kind::sir_scrape) can_hurt = false;
                bool knight_hit=e.kind==enemy_kind::sir_scrape && e.attack_tick==knight_art::impact_tick &&
                    dist2(e.attack_target,_pos)<(knight_art::impact_radius+hero_radius)*(knight_art::impact_radius+hero_radius);
                bool boar_hit = false;
                if(e.kind == enemy_kind::thornhide)
                {
                    can_hurt = false;
                    if(e.state == 2) boar_hit = dist2(e.pos + from_angle(e.attack_angle, 8), _pos) < 23 * 23;
                    int age = 36 - e.timer;
                    if(e.state == 4 && age >= 18 && age < 26)
                    {
                        bn::fixed_point delta = project(_pos) - project(e.pos);
                        bn::fixed_point direction = from_angle(e.attack_angle, 100);
                        bn::fixed_point projected(direction.x() - direction.y(), (direction.x() + direction.y()) / 2);
                        bn::fixed angle = bn::degrees_atan2(-projected.y().round_integer(), projected.x().round_integer());
                        if(angle < 0) angle += 360;
                        bn::fixed ux = bn::degrees_lut_cos(angle), uy = -bn::degrees_lut_sin(angle);
                        boar_hit = combat_art::contains((delta.x()*ux+delta.y()*uy).round_integer(),
                                                       (-delta.x()*uy+delta.y()*ux).round_integer(),4,46,24);
                    }
                }

                if(e.kind == enemy_kind::briarbill)
                {
                    // Airborne during dive-bomb (state 2) = no contact damage; beak-plunge impact (state 3) = wide slam!
                    can_hurt = (e.state != 2);
                    if(e.state == 3 && e.timer > 20)
                    {
                        touch = 30;
                    }
                }
                if((can_hurt && dist2(e.pos, _pos) < touch * touch) || mauler_hit || boar_hit || knight_hit)
                {
                    int old_hp = _hp;
                    hurt_hero(player_damage_for(e.kind));
                    if(e.kind==enemy_kind::sir_scrape && _hp<old_hp) knight_probe.hero_damage_tick=e.attack_tick;
                    if(e.kind == enemy_kind::imp && _hp < old_hp) enemy_probe.hound_damage_tick = e.attack_tick;
                    if(e.kind == enemy_kind::glob && _hp < old_hp) enemy_probe.glob_damage_tick = e.attack_tick;
                    if(e.kind == enemy_kind::bramble && _hp < old_hp) enemy_probe.bramble_damage_tick = e.attack_tick;
                    if(e.kind == enemy_kind::mauler && _hp < old_hp) enemy_probe.mauler_damage_tick = e.attack_tick;
                    if(e.kind == enemy_kind::thornhide && _hp < old_hp) boss_probe.damage_state = e.state;
                }

                if(e.flash > 0)
                {
                    --e.flash;
                }

                update_enemy_sprite(e);
                if(e.attack_tick >= 0)
                {
                    int duration = enemy_attack_duration(e.kind);
                    if(e.kind == enemy_kind::mauler && fierce(e) && e.anim % 3 == 0 &&
                       e.attack_tick < enemy_art::mauler::active_start - 4)
                    {
                        ++e.attack_tick;        // a quicker wind-up
                    }
                    if(++e.attack_tick >= duration)
                    {
                        e.attack_tick = -1;
                        e.timer = e.kind == enemy_kind::imp ? bn::max(16, 30 - heat() * 2) :
                                e.kind == enemy_kind::glob ? bn::max(14, 26 - heat() * 2) :
                                e.kind == enemy_kind::brood_glob ? bn::max(50, 80 - heat() * 4) :
                                e.kind == enemy_kind::bramble ? bn::max(24, 38 - heat() * 2) :
                                e.kind == enemy_kind::mauler ? bn::max(20, 36 - heat() * 2) :
                                e.kind == enemy_kind::hurler ? bn::max(30, 50 - heat() * 2) :
                                e.kind == enemy_kind::sir_scrape ? knight_art::cooldown :
                                bn::max(45, 100 - heat() * 8) + _rng.get_int(40);
                        if(e.kind == enemy_kind::mauler && fierce(e))
                        {
                            // Slams come in twos, then it draws breath.
                            e.boss_combo = 1 - e.boss_combo;
                            if(e.boss_combo) e.timer = 5;
                        }
                        if(e.elite) e.timer = e.timer * 3 / 5;
                        if(e.kind==enemy_kind::sir_scrape) { e.state=1; e.anim=0; }
                        if(e.kind == enemy_kind::glob || e.kind == enemy_kind::brood_glob) e.anim = 0;
                    }
                }
            }

            // Spawn any mini Ember Globs released by Brood Glob slams or death splits
            for(int bi = 0; bi < brood_spawns.size(); ++bi)
            {
                spawn_mini_globs_from(brood_spawns[bi], brood_spawn_counts[bi]);
            }
            // Spawn any mini-bosses summoned by Mega-Boss phase transitions
            for(int mi = 0; mi < boss_miniboss_pos.size(); ++mi)
            {
                spawn_boss_miniboss(boss_miniboss_pos[mi], boss_miniboss_kind[mi]);
            }

            for(auto it = _enemies.begin(); it != _enemies.end();)
            {
                int death_duration = enemy_death_duration(it->kind);
                if(it->hp <= 0 && it->spawn == 0 &&
                        (it->kind == enemy_kind::warden || it->death_tick >= death_duration))
                {
                    if(is_boss(it->kind))
                    {
                        bn::sound_items::sfx_boom.play_optional(1);
                        _shake = 30;
                        if(it->kind == enemy_kind::warden || it->kind == enemy_kind::briarbill)
                        {
                            // Summoned mini-bosses / adds fall when the Mega-Boss is defeated!
                            for(enemy& other : _enemies)
                            {
                                if(&other != &(*it) && ! is_boss(other.kind) && other.hp > 0)
                                {
                                    other.hp = 0;
                                }
                            }
                        }
                        if(it->kind == enemy_kind::thornhide)
                        {
                            ++boss_probe.defeats;
                            boss_probe.active = 0;
                            boss_probe.body_parts = 0;
                        }
                    }
                    else ++enemy_probe.deaths_finished;
                    it = _enemies.erase(it);
                }
                else
                {
                    ++it;
                }
            }

            update_boss_bar();
        }

        void aim_thornhide(enemy& e, bn::fixed angle)
        {
            e.attack_angle = angle;
            bn::fixed_point d = from_angle(angle, 100);
            e.facing_left = d.x() - d.y() < 0;
            e.facing_back = d.x() + d.y() < 0;
        }

        void update_thornhide(enemy& e, bn::fixed d2, bn::fixed to_hero)
        {
            if(e.boss_phase == 1 && e.hp * 2 <= e.max_hp)
            {
                // Half health: a roar that changes the fight (Hades-style
                // phase change). Thornhide can't be hurt while it roars.
                e.boss_phase = 2;
                e.state = 8;
                e.timer = roar_ticks;
                e.boss_combo = 0;
                _boss_roar_hp = e.hp;
                ++boss_probe.roars;
                bn::sound_items::sfx_boom.play_optional(0.9, 0.55, 0);
                _shake = bn::max(_shake, 12);
            }
            bool two = e.boss_phase == 2;
            int rest = two ? 18 : 28;      // stalk between attacks
            switch(e.state)
            {
            case 0: // Slow stalk, followed by a committed attack.
                e.pos += from_angle(to_hero, enemy_speed(two ? 0.5 : 0.38));
                if(--e.timer <= 0)
                {
                    aim_thornhide(e, to_hero);
                    // Pick by distance and never repeat the last move:
                    // close, sweep (else stomp); middle, stomp (else
                    // charge); far, charge (else stomp).
                    int move = d2 < 42 * 42 ? (_boss_last_move == 0 ? 2 : 0) :
                               d2 < 96 * 96 ? (_boss_last_move == 2 ? 1 : 2) :
                                              (_boss_last_move == 1 ? 2 : 1);
                    _boss_last_move = move;
                    if(move == 0)
                    {
                        e.state = 4;
                        e.timer = 36;
                        ++boss_probe.sweeps;
                    }
                    else if(move == 1)
                    {
                        e.state = 1;
                        e.boss_windup = two ? 22 : 28;
                        e.timer = e.boss_windup;
                        e.boss_combo = two ? 2 : 0;
                    }
                    else
                    {
                        e.state = 7;
                        e.timer = stomp_ticks;
                        bn::sound_items::sfx_dash.play_optional(0.5, 0.6, 0);
                    }
                }
                break;
            case 1: // Brace and lower the head; no tracking after commitment.
                if(--e.timer <= 0)
                {
                    e.state = 2;
                    e.timer = 36;
                    ++boss_probe.charges;
                    bn::sound_items::sfx_dash.play_optional(0.65, 0.75, 0);
                }
                break;
            case 2:
                e.pos += from_angle(e.attack_angle, enemy_speed(e.boss_phase == 2 ? bn::fixed(3.6) : bn::fixed(3.2)));
                if(--e.timer <= 0)
                {
                    // Dig in and skid even when the charge misses the boundary.
                    crash_debris(e);
                    _shake = bn::max(_shake, 5);
                    bn::sound_items::sfx_boom.play_optional(0.5, 0.9, 0);
                    if(e.boss_combo > 0)
                    {
                        --e.boss_combo;
                        ++boss_probe.double_charges;
                        e.state = 1;
                        e.boss_windup = 20;
                        e.timer = e.boss_windup;
                        aim_thornhide(e, to_hero);
                    }
                    else
                    {
                        e.state = 3;
                        e.timer = 44;
                    }
                }
                break;
            case 3: // Brake and breathe: a long safe punish window.
            case 5: // Wall collision: even longer stagger, cancels a combo.
                if(--e.timer <= 0)
                {
                    e.state = 0;
                    e.timer = rest;
                }
                break;
            case 4:
                if(--e.timer <= 0)
                {
                    e.state = 0;
                    e.timer = rest;
                }
                break;
            case 7: // Stomp: rear up, slam, a ring of thorns rolls out.
            {
                int age = stomp_ticks - e.timer;
                if(age == stomp_slam_tick)
                {
                    stomp_ring(e, to_hero, 0);
                    if(two) stomp_ring(e, to_hero, 14);    // a second ring closes the gaps
                    _shake = bn::max(_shake, 7);
                    bn::sound_items::sfx_boom.play_optional(0.7, 0.7, 0);
                    _fx.spawn(fx_kind::step_dust, e.pos, false, 2);
                    _fx.spawn(fx_kind::step_dust, e.pos + bn::fixed_point(14, 0), true, 2);
                    _fx.spawn(fx_kind::step_dust, e.pos - bn::fixed_point(14, 0), false, 2);
                }
                if(--e.timer <= 0)
                {
                    e.state = 0;
                    e.timer = rest;
                }
                break;
            }
            case 8: // Roar: thorns crack the floor, then Bramblebeaks answer.
            {
                int age = roar_ticks - e.timer;
                if(e.hp < _boss_roar_hp)
                {
                    boss_probe.roar_guard += _boss_roar_hp - e.hp;
                    e.hp = _boss_roar_hp;
                }
                if(age % 18 == 0) _shake = bn::max(_shake, 6);
                if(age == 6) sprout_thorns(e);
                if(age == 30) summon_adds(e);
                if(--e.timer <= 0)
                {
                    e.state = 0;
                    e.timer = 20;
                }
                break;
            }
            default:
                break;
            }
        }

        static constexpr int stomp_ticks = 44;
        static constexpr int stomp_slam_tick = 20;
        static constexpr int roar_ticks = 72;

        // A ring of thorn shards from Thornhide's feet. The hero sits in a
        // gap between two shards; a delayed second ring is turned half a
        // step, so in phase two the way out is to dash through.
        void stomp_ring(const enemy& e, bn::fixed to_hero, int delay)
        {
            int count = e.boss_phase == 2 ? 10 : 12;
            bn::fixed step = bn::fixed(360) / count;
            bn::fixed offset = to_hero + step / 2 + (delay > 0 ? step / 2 : bn::fixed(0));
            for(int i = 0; i < count && ! _projectiles.full(); ++i)
            {
                bn::fixed angle = offset + step * i;
                while(angle >= 360) angle -= 360;
                bn::fixed_point origin = e.pos + from_angle(angle, 14);
                bn::optional<bn::sprite_ptr> sprite =
                        bn::sprite_items::thorn_shard.create_sprite_optional(project(origin, 6));
                if(! sprite)
                {
                    continue;
                }
                sprite->set_camera(_camera);
                sprite->set_visible(delay == 0);
                _projectiles.push_back(projectile{ bn::move(*sprite), origin,
                                                   from_angle(angle, enemy_speed(1.05)), 90, false, delay, true });
            }
            ++boss_probe.stomps;
        }

        void sprout_thorns(const enemy& e)
        {
            bn::fixed_point center = _room.boss_spawn();
            bn::fixed base = angle_between(center, _pos) + 60;
            for(int i = 0; i < 3 && ! _thorns.full(); ++i)
            {
                bn::fixed angle = base + 120 * i;
                while(angle >= 360) angle -= 360;
                // Pull in from the ring's edge until it's on open floor
                // with room around it, and never under Thornhide itself.
                bn::fixed_point p = center;
                for(int r = 46; r >= 28; r -= 6)
                {
                    bn::fixed_point q = clamp_to_arena(center + from_angle(angle, r), 16);
                    if(_room.can_stand(q, false) && _room.can_stand(q + bn::fixed_point(8, 8), false) &&
                       _room.can_stand(q - bn::fixed_point(8, 8), false))
                    {
                        p = q;
                        break;
                    }
                }
                if(p == center || dist2(p, e.pos) < 30 * 30)
                {
                    continue;
                }
                bn::optional<bn::sprite_ptr> sprite =
                        bn::sprite_items::thorn_patch.create_sprite_optional(project(p, 8), 0);
                if(! sprite)
                {
                    continue;
                }
                sprite->set_camera(_camera);
                sprite->set_z_order(depth_z(p) + 1);
                _thorns.push_back(thorn_patch{ bn::move(*sprite), p, 0 });
            }
        }

        void summon_adds(const enemy& e)
        {
            if(! fx_fits(bn::sprite_items::bramblebeak, 2, 0))
            {
                return;     // no room on screen: Thornhide fights alone
            }
            bn::fixed_point center = _room.boss_spawn();
            bn::fixed side = angle_between(e.pos, _pos) + 90;
            for(int sign = -1; sign <= 1; sign += 2)
            {
                bn::fixed angle = side + (sign > 0 ? 0 : 180);
                while(angle >= 360) angle -= 360;
                bn::fixed_point p = center;
                for(int r = 64; r >= 24; r -= 8)
                {
                    bn::fixed_point q = clamp_to_arena(center + from_angle(angle, r), 16);
                    if(_room.can_stand(q, false))
                    {
                        p = q;
                        break;
                    }
                }
                add_enemy(enemy_kind::bramble, p);
                ++boss_probe.adds_spawned;
            }
        }

        void update_thorns()
        {
            int grown = 0;
            for(thorn_patch& t : _thorns)
            {
                ++t.age;
                int frame = t.age < thorn_warning_ticks ? 0 : t.age < thorn_warning_ticks + thorn_grow_ticks ? 1 : 2;
                set_frame(t.sprite, bn::sprite_items::thorn_patch, frame);
                t.sprite.set_visible(frame > 0 || (t.age / 4) % 2 == 0);
                if(frame == 2)
                {
                    ++grown;
                    if(_hp > 0 && dist2(t.pos, _pos) < thorn_radius * thorn_radius)
                    {
                        hurt_hero();
                    }
                }
            }
            boss_probe.thorns_active = grown;
        }

        void update_briarbill(enemy& e, bn::fixed d2, bn::fixed to_hero,
                             bn::vector<bn::fixed_point, 2>& boss_miniboss_pos, enemy_kind* boss_miniboss_kind)
        {
            --e.timer;
            bool p2 = (e.boss_phase >= 1);

            // Phase 2 transition at 50% HP: Mire Roar + summon a Jade Brood Glob mini-boss!
            if(e.boss_phase == 0 && e.hp * 2 <= e.max_hp && e.state == 0)
            {
                e.boss_phase = 1;
                e.state = 5;
                e.timer = 36;
                _shake = bn::max(_shake, 10);
                bn::sound_items::sfx_boom.play_optional(0.8, 0.75, 0);
                if(! boss_miniboss_pos.full())
                {
                    boss_miniboss_kind[boss_miniboss_pos.size()] = enemy_kind::brood_glob;
                    boss_miniboss_pos.push_back(e.pos);
                }
                return;
            }

            switch(e.state)
            {
            case 0: // Heavy Mire Hop Stalk
            {
                int hop_phase = (e.anim / 9) % 4;
                if(hop_phase == 2)
                {
                    e.pos += from_angle(to_hero, enemy_speed(p2 ? 1.3 : 1.0));
                }
                if(e.timer <= 0)
                {
                    if(d2 > 44 * 44 || _rng.get_int(2) == 0)
                    {
                        // Colossal Belly-Flop Leap!
                        e.state = 1;
                        e.timer = p2 ? 16 : 22;
                        _fx.spawn(fx_kind::step_dust, e.pos, false, 2);
                    }
                    else
                    {
                        // Throat-Sac Spore Belch Volley!
                        e.state = 4;
                        e.timer = 38;
                        e.attack_angle = angle_between(e.pos, _pos);
                    }
                }
                break;
            }

            case 1: // Belly-Flop Coiled Windup
                if(e.timer <= 0)
                {
                    e.state = 2;
                    e.timer = 36;
                    e.attack_target = _pos;
                    if(! e.attack_marker)
                    {
                        e.attack_marker = bn::sprite_items::mauler_mark.create_sprite_optional(project(e.pos), 0);
                        if(e.attack_marker)
                        {
                            e.attack_marker->set_camera(_camera);
                            e.attack_marker->set_z_order(995);
                            e.attack_marker->set_blending_enabled(true);
                        }
                    }
                    bn::sound_items::sfx_hit.play_optional(0.6, 0.7, 0);
                }
                break;

            case 2: // Skyward Leap (tracks smoothly toward hero with floor landing mark!)
            {
                bn::fixed_point delta = _pos - e.pos;
                if(e.timer > 10 && dist2(e.pos, _pos) > 8 * 8)
                {
                    e.pos += from_angle(angle_between(e.pos, _pos), enemy_speed(p2 ? 2.0 : 1.7));
                }
                if(e.timer <= 10 && ! _room.can_stand(e.pos, false))
                {
                    e.timer = 12;       // still over a pond: fly on until there's ground (it moves above 10)
                }
                if(e.attack_marker)
                {
                    e.attack_marker->set_position(project(e.pos));
                    e.attack_marker->set_visible((e.timer / 3) % 2 == 0);
                }
                (void) delta;
                if(e.timer <= 0)
                {
                    // MASSIVE BELLY-FLOP SLAM!
                    e.attack_marker.reset();
                    e.state = 3;
                    e.timer = 26;
                    _fx.spawn(fx_kind::burst, e.pos, false, 4);
                    _fx.spawn(fx_kind::step_dust, e.pos, false, 2);
                    bn::sound_items::sfx_boom.play_optional(0.85, 0.8, 0);
                    _shake = bn::max(_shake, 11);

                    int ring = p2 ? 10 : 8;
                    bn::fixed offset = _rng.get_int(45);
                    for(int i = 0; i < ring; ++i)
                    {
                        fire(e.pos, offset + bn::fixed(360 * i) / ring, enemy_speed(0.85));
                    }
                }
                break;
            }

            case 3: // Belly-Flop Slam Recovery (punish window!)
                if(e.timer <= 0 && p2 && e.boss_combo < 2)
                {
                    // Enraged, it bounds three times before it rests.
                    ++e.boss_combo;
                    e.state = 1;
                    e.timer = 12;
                }
                else if(e.timer <= 0)
                {
                    e.boss_combo = 0;
                    e.state = 0;
                    e.timer = p2 ? 30 : 38;
                }
                break;

            case 4: // Throat-Sac Spore Belch Volley
                if(e.timer == 18 || (p2 && e.timer == 6))
                {
                    int spread = e.timer == 6 ? 6 : 7;
                    for(int i = 0; i < spread; ++i)
                    {
                        fire(e.pos, e.attack_angle + (i - spread / 2) * 16, enemy_speed(0.95));
                    }
                    bn::sound_items::sfx_boom.play_optional(0.55, 1.15, 0);
                    _shake = bn::max(_shake, 4);
                }
                if(e.timer <= 0)
                {
                    e.state = 0;
                    e.timer = p2 ? 26 : 38;
                }
                break;

            default: // State 5: Phase 2 Mire Roar
                if(e.timer == 18)
                {
                    for(int i = 0; i < 8; ++i)
                    {
                        fire(e.pos, bn::fixed(45 * i), enemy_speed(0.85));
                    }
                }
                if(e.timer <= 0)
                {
                    e.state = 0;
                    e.timer = 45;
                }
                break;
            }
        }

        // Shots from range, a lunge to close in, and a slam up close. Hurt, it
        // throws wider fans, follows each ring with a second, and rests less.
        void update_warden(enemy& e, bn::fixed d2, bn::fixed to_hero)
        {
            --e.timer;
            int rage = e.hp * 100 <= e.max_hp * 35 ? 2 : e.hp * 100 <= e.max_hp * 65 ? 1 : 0;

            switch(e.state)
            {
            case 0:  // stalk
                e.pos += from_angle(to_hero, enemy_speed(0.5 + bn::fixed(0.1) * rage));

                if(e.timer <= 0)
                {
                    if(d2 < 50 * 50)
                    {
                        e.state = 1;
                        e.timer = bn::max(28 - rage * 4 - heat() * 2, 14);
                    }
                    else if(e.boss_combo >= 1)
                    {
                        // Nothing follows the hero once it has set off.
                        e.boss_combo = 0;
                        e.state = 4;
                        e.timer = 22;
                        e.attack_angle = angle_between(e.pos, _pos);
                        bn::sound_items::sfx_dash.play_optional(0.6, 0.6, 0);
                    }
                    else
                    {
                        // Straight at the hero, even while walking round something.
                        bn::fixed aim = angle_between(e.pos, _pos);
                        int spread = 5 + rage + (heat() >= 3 ? 2 : 0);

                        for(int i = 0; i < spread; ++i)
                        {
                            fire(e.pos, aim + i * 16 - (spread - 1) * 8, enemy_speed(1.15));
                        }

                        ++e.boss_combo;
                        e.timer = bn::max(50 - rage * 8 - heat() * 3, 20);
                    }
                }
                break;

            case 1:  // wind up
                if(e.timer <= 0)
                {
                    e.state = 2;
                    e.timer = 24;
                    int ring = 10 + bn::min(heat(), 4);
                    bn::fixed offset = _rng.get_int(45);

                    for(int i = 0; i < ring; ++i)
                    {
                        bn::fixed angle = offset + bn::fixed(360 * i) / ring;
                        fire(e.pos, angle, enemy_speed(1.0));
                        if(rage) fire(e.pos, angle + bn::fixed(180) / ring, enemy_speed(1.0), 16);
                    }

                    bn::sound_items::sfx_boom.play_optional(0.7);
                    _shake = 14;
                }
                break;

            case 3:  // lunge
                e.pos += from_angle(e.attack_angle, enemy_speed(3.0));
                if(e.timer <= 0)
                {
                    e.state = 1;
                    e.timer = 14;
                }
                break;

            case 4:  // crouch before the lunge
                if(e.timer <= 0)
                {
                    e.state = 3;
                    e.timer = 24;
                }
                break;

            default:  // slam recovery
                if(e.timer <= 0)
                {
                    e.state = 0;
                    e.timer = 34 - rage * 8;
                }
                break;
            }
        }
        void place_enemy(enemy& e)
        {
            if(e.kind==enemy_kind::sir_scrape)
            {
                bn::fixed_point jolt(e.block_jolt ? (e.block_jolt%2 ? 1 : -1) : 0,0);
                e.sprite.set_position(project(e.pos,24)+jolt);
                e.sprite.set_z_order(depth_z(e.pos));
                e.shadow.set_position(project(e.pos));
                return;
            }
            if(e.kind == enemy_kind::thornhide)
            {
                bn::fixed_point center = project(e.pos, 29);
                int offset = e.facing_left ? 32 : -32;
                e.sprite.set_position(center + bn::fixed_point(offset, 0));
                e.sprite.set_z_order(depth_z(e.pos));
                if(e.body_part)
                {
                    e.body_part->set_position(center - bn::fixed_point(offset, 0));
                    e.body_part->set_z_order(depth_z(e.pos));
                    e.body_part->set_visible(e.sprite.visible());
                }
                e.shadow.set_position(project(e.pos));
                return;
            }
            int lift = e.kind == enemy_kind::warden || e.kind == enemy_kind::mauler || e.kind == enemy_kind::hurler || e.kind == enemy_kind::brood_glob || e.kind == enemy_kind::briarbill ? warden_lift :
                       e.kind == enemy_kind::wraith ? wraith_lift : imp_lift;
            if(e.kind == enemy_kind::briarbill && e.state == 2 && e.death_tick < 0)
            {
                // Parabolic skyward belly-flop arc (peaks ~92px high at mid-flight!)
                int t = 36 - e.timer;
                int arc = t * (36 - t) / 3;
                lift += bn::min(arc, 92);
            }

            e.sprite.set_position(project(e.pos, lift));
            e.sprite.set_z_order(depth_z(e.pos));
            e.shadow.set_position(project(e.pos));
            if(e.crest)
            {
                int top = e.kind == enemy_kind::mauler || e.kind == enemy_kind::hurler || e.kind == enemy_kind::brood_glob ? 44 : 30;
                e.crest->set_position(project(e.pos, top + (e.anim / 10) % 2));
                e.crest->set_z_order(depth_z(e.pos) - 1);
                e.crest->set_visible(e.sprite.visible() && e.hp > 0);
            }
        }

        void update_enemy_sprite(enemy& e)
        {
            if(e.kind == enemy_kind::thornhide)
            {
                int base = e.facing_back ? boss_art::move_ne_start : boss_art::move_se_start;
                int pose = combat_art::pose_at(e.anim % 44, boss_art::move_se_ticks);
                int* mask = &boss_probe.move_poses;
                int* back_mask = e.facing_back ? &boss_probe.back_move : nullptr;
                if(e.death_tick >= 0)
                {
                    base = boss_art::death_se_start;
                    pose = combat_art::pose_at(e.death_tick, boss_art::death_se_ticks);
                    mask = &boss_probe.death_poses;
                    back_mask = nullptr;
                }
                else if(e.state == 1 || e.state == 2 || (e.state == 3 && e.timer > 36))
                {
                    base = e.facing_back ? boss_art::charge_ne_start : boss_art::charge_se_start;
                    pose = e.state == 1 ? (e.boss_windup - e.timer < 12 ? 0 : 1) :
                           e.state == 2 ? 2 + ((36 - e.timer) / 4) % 3 : 5;
                    mask = &boss_probe.charge_poses;
                    back_mask = e.facing_back ? &boss_probe.back_charge : nullptr;
                }
                else if(e.state == 7)
                {
                    // Stomp (stand-in poses): the sweep's rear-up and slam.
                    base = e.facing_back ? boss_art::sweep_ne_start : boss_art::sweep_se_start;
                    pose = combat_art::pose_at(bn::min(35, (stomp_ticks - e.timer) * 36 / stomp_ticks), boss_art::sweep_se_ticks);
                }
                else if(e.state == 8)
                {
                    // Roar (stand-in poses): the wall stagger's rear and shake.
                    base = boss_art::stagger_se_start;
                    pose = combat_art::pose_at(bn::min(53, (roar_ticks - e.timer) * 54 / roar_ticks), boss_art::stagger_se_ticks);
                }
                else if(e.state == 4)
                {
                    base = e.facing_back ? boss_art::sweep_ne_start : boss_art::sweep_se_start;
                    pose = combat_art::pose_at(36 - e.timer, boss_art::sweep_se_ticks);
                    mask = &boss_probe.sweep_poses;
                    back_mask = e.facing_back ? &boss_probe.back_sweep : nullptr;
                }
                else if(e.state == 3 || e.state == 5)
                {
                    base = boss_art::stagger_se_start;
                    pose = e.state == 5 ? combat_art::pose_at(54 - e.timer, boss_art::stagger_se_ticks) : bn::min(5, 3 + (36 - e.timer) / 12);
                    mask = &boss_probe.stagger_poses;
                    back_mask = nullptr;
                }
                int frame = base + pose;
                if(e.flash && e.death_tick < 0) frame = e.facing_back ? boss_art::flash_back_frame : boss_art::flash_frame;
                else
                {
                    *mask |= 1 << pose;
                    if(back_mask) *back_mask |= 1 << pose;
                }
                set_frame(e.sprite, bn::sprite_items::thornhide_l, frame);
                e.sprite.set_horizontal_flip(e.facing_left);
                if(e.body_part)
                {
                    set_frame(*e.body_part, bn::sprite_items::thornhide_r, frame);
                    e.body_part->set_horizontal_flip(e.facing_left);
                }
                boss_probe.active = 1;
                boss_probe.state = e.death_tick >= 0 ? 6 : e.state;
                boss_probe.timer = e.timer;
                boss_probe.phase = e.boss_phase;
                boss_probe.hp = e.hp;
                boss_probe.max_hp = e.max_hp;
                boss_probe.x = e.pos.x().data();
                boss_probe.y = e.pos.y().data();
                boss_probe.angle = e.attack_angle.data();
                boss_probe.combo = e.boss_combo;
                boss_probe.body_parts = 2;
                place_enemy(e);
                return;
            }
            int frame = 0;
            const bn::sprite_item* item = &bn::sprite_items::kiln_hound;

            switch(e.kind)
            {
            case enemy_kind::sir_scrape:
            {
                item=&bn::sprite_items::sir_scrape;
                bool dead=e.death_tick>=0,attacking=e.attack_tick>=0;
                int pose=dead ? combat_art::pose_at(e.death_tick,knight_art::death_ticks) :
                    attacking ? combat_art::pose_at(e.attack_tick,knight_art::attack_ticks) :
                    combat_art::pose_at(e.anim%knight_art::move_duration,knight_art::move_ticks);
                frame=dead ? knight_art::death_start+pose : e.flash ? knight_art::flash_frame :
                    attacking ? knight_art::attack_start+pose : knight_art::move_start+pose;
                if(!e.flash || dead)
                {
                    int& mask=dead ? knight_probe.death_mask : attacking ? knight_probe.attack_mask : knight_probe.move_mask;
                    mask|=1<<pose;
                }
                knight_probe.state=dead ? 4 : !attacking ? 0 : e.attack_tick<48 ? 1 : e.attack_tick<54 ? 2 : 3;
                knight_probe.tick=e.attack_tick;
                knight_probe.hp=bn::max(0,e.hp);knight_probe.max_hp=e.max_hp;
                knight_probe.x=e.pos.x().data();knight_probe.y=e.pos.y().data();
                knight_probe.target_x=e.attack_target.x().data();knight_probe.target_y=e.attack_target.y().data();
                knight_probe.frame=frame;
                knight_probe.min_free_tiles=bn::min(knight_probe.min_free_tiles,bn::sprite_tiles::available_tiles_count());
                break;
            }
            case enemy_kind::hurler:
            {
                item = &bn::sprite_items::cairn_hurler;
                bool dead = e.death_tick >= 0, attacking = e.attack_tick >= 0;
                int pose = dead ? combat_art::pose_at(e.death_tick, enemy_art::hurler::death_ticks) :
                           attacking ? combat_art::pose_at(e.attack_tick, enemy_art::hurler::attack_ticks) :
                           combat_art::pose_at(e.anim % enemy_art::hurler::move_duration, enemy_art::hurler::move_ticks);
                frame = dead ? enemy_art::hurler::death_start + pose : e.flash ? enemy_art::hurler::flash_frame :
                        attacking ? (e.facing_back ? enemy_art::hurler::attack_ne_start : enemy_art::hurler::attack_start) + pose :
                        (e.facing_back ? enemy_art::hurler::move_ne_start : enemy_art::hurler::move_start) + pose;
                if(! e.flash || dead)
                {
                    int& mask = dead ? enemy_probe.hurler_death : attacking ? enemy_probe.hurler_attack : enemy_probe.hurler_move;
                    mask |= 1 << pose;
                    if(e.facing_back && ! dead)
                    {
                        int& back = attacking ? enemy_probe.hurler_back_attack : enemy_probe.hurler_back_move;
                        back |= 1 << pose;
                    }
                }
                break;
            }
            case enemy_kind::bramble:
            case enemy_kind::mauler:
            {
                bool large = e.kind == enemy_kind::mauler;
                bool dead = e.death_tick >= 0;
                bool attacking = e.attack_tick >= 0;
                int pose;
                if(large)
                {
                    item = &bn::sprite_items::mossback_mauler;
                    pose = dead ? combat_art::pose_at(e.death_tick, enemy_art::mauler::death_ticks) :
                           attacking ? combat_art::pose_at(e.attack_tick, enemy_art::mauler::attack_ticks) :
                           combat_art::pose_at(e.anim % enemy_art::mauler::move_duration, enemy_art::mauler::move_ticks);
                    frame = dead ? enemy_art::mauler::death_start + pose : e.flash ? enemy_art::mauler::flash_frame :
                            attacking ? (e.facing_back ? enemy_art::mauler::attack_ne_start : enemy_art::mauler::attack_start) + pose :
                            (e.facing_back ? enemy_art::mauler::move_ne_start : enemy_art::mauler::move_start) + pose;
                }
                else
                {
                    item = &bn::sprite_items::bramblebeak;
                    pose = dead ? combat_art::pose_at(e.death_tick, enemy_art::bramble::death_ticks) :
                           attacking ? combat_art::pose_at(e.attack_tick, enemy_art::bramble::attack_ticks) :
                           combat_art::pose_at(e.anim % enemy_art::bramble::move_duration, enemy_art::bramble::move_ticks);
                    frame = dead ? enemy_art::bramble::death_start + pose : e.flash ? enemy_art::bramble::flash_frame :
                            attacking ? (e.facing_back ? enemy_art::bramble::attack_ne_start : enemy_art::bramble::attack_start) + pose :
                            (e.facing_back ? enemy_art::bramble::move_ne_start : enemy_art::bramble::move_start) + pose;
                }
                if(! e.flash || dead)
                {
                    int& mask = large ? (dead ? enemy_probe.mauler_death : attacking ? enemy_probe.mauler_attack : enemy_probe.mauler_move) :
                                        (dead ? enemy_probe.bramble_death : attacking ? enemy_probe.bramble_attack : enemy_probe.bramble_move);
                    mask |= 1 << pose;
                    if(e.facing_back && ! dead)
                    {
                        int& back = large ? (attacking ? enemy_probe.mauler_back_attack : enemy_probe.mauler_back_move) :
                                            (attacking ? enemy_probe.bramble_back_attack : enemy_probe.bramble_back_move);
                        back |= 1 << pose;
                    }
                }
                break;
            }
            case enemy_kind::glob:
                item = &bn::sprite_items::ember_glob;
                frame = e.death_tick >= 0 ? enemy_art::glob::death_start + combat_art::pose_at(e.death_tick, enemy_art::glob::death_ticks) :
                        e.flash ? enemy_art::glob::flash_frame :
                        e.attack_tick >= 0 ? enemy_art::glob::attack_start + combat_art::pose_at(e.attack_tick, enemy_art::glob::attack_ticks) :
                        enemy_art::glob::move_start + combat_art::pose_at(e.anim % enemy_art::glob::move_duration, enemy_art::glob::move_ticks);
                break;

            case enemy_kind::brood_glob:
                item = &bn::sprite_items::brood_glob;
                frame = e.death_tick >= 0 ? enemy_art::brood_glob::death_start + combat_art::pose_at(e.death_tick, enemy_art::brood_glob::death_ticks) :
                        e.flash ? enemy_art::brood_glob::flash_frame :
                        e.attack_tick >= 0 ? enemy_art::brood_glob::attack_start + combat_art::pose_at(e.attack_tick, enemy_art::brood_glob::attack_ticks) :
                        enemy_art::brood_glob::move_start + combat_art::pose_at(e.anim % enemy_art::brood_glob::move_duration, enemy_art::brood_glob::move_ticks);
                break;

            case enemy_kind::imp:
                frame = e.death_tick >= 0 ? enemy_art::hound::death_start + combat_art::pose_at(e.death_tick, enemy_art::hound::death_ticks) :
                        e.flash ? enemy_art::hound::flash_frame :
                        e.attack_tick >= 0 ? enemy_art::hound::attack_start + combat_art::pose_at(e.attack_tick, enemy_art::hound::attack_ticks) :
                        enemy_art::hound::move_start + combat_art::pose_at(e.anim % enemy_art::hound::move_duration, enemy_art::hound::move_ticks);
                break;

            case enemy_kind::wraith:
                item = &bn::sprite_items::censer_wisp;
                frame = e.death_tick >= 0 ? enemy_art::wisp::death_start + combat_art::pose_at(e.death_tick, enemy_art::wisp::death_ticks) :
                        e.flash ? enemy_art::wisp::flash_frame :
                        e.attack_tick >= 0 ? enemy_art::wisp::attack_start + combat_art::pose_at(e.attack_tick, enemy_art::wisp::attack_ticks) :
                        enemy_art::wisp::move_start + combat_art::pose_at(e.anim % enemy_art::wisp::move_duration, enemy_art::wisp::move_ticks);
                break;

            case enemy_kind::briarbill:
                item = &bn::sprite_items::briarbill;
                if(e.death_tick >= 0)
                {
                    frame = 10 + bn::min(2, e.death_tick / 12);
                }
                else if(e.flash)
                {
                    frame = 13;
                }
                else if(e.state == 1)
                {
                    frame = 4;
                }
                else if(e.state == 2)
                {
                    frame = 5;
                }
                else if(e.state == 3)
                {
                    frame = (e.timer > 12) ? 6 : 3;
                }
                else if(e.state == 4 || e.state == 5)
                {
                    frame = (e.timer > 20) ? 7 : (e.timer > 8) ? 8 : 9;
                }
                else
                {
                    frame = (e.anim / 9) % 4;
                }
                break;

            default:
                item = &bn::sprite_items::warden;
                frame = e.flash ? 4 : e.state == 1 || e.state == 3 || e.state == 4 ? 2 : e.state == 2 ? 3 : (e.anim / 16) % 2;
                break;
            }

            show_enemy_frame(e, *item, frame);
            if(e.kind==enemy_kind::sir_scrape)
            {
                if(e.knight_slot==0) knight_probe.tile_id0=e.sprite.tiles().id();
                else knight_probe.tile_id1=e.sprite.tiles().id();
            }
            if(e.kind != enemy_kind::warden && frame < 18)
            {
                int bit = 1 << (frame % 6);
                if(e.kind == enemy_kind::imp)
                {
                    if(frame < 6) enemy_probe.hound_move |= bit;
                    else if(frame < 12) enemy_probe.hound_attack |= bit;
                    else enemy_probe.hound_death |= bit;
                }
                else if(e.kind == enemy_kind::wraith)
                {
                    if(frame < 6) enemy_probe.wisp_move |= bit;
                    else if(frame < 12) enemy_probe.wisp_attack |= bit;
                    else enemy_probe.wisp_death |= bit;
                }
                else if(e.kind == enemy_kind::glob)
                {
                    if(frame < 6) enemy_probe.glob_move |= bit;
                    else if(frame < 12) enemy_probe.glob_attack |= bit;
                    else enemy_probe.glob_death |= bit;
                }
            }
            e.sprite.set_horizontal_flip(e.kind == enemy_kind::warden ? project(_pos).x() < project(e.pos).x() : e.facing_left);
            place_enemy(e);
        }

        void update_boss_bar()
        {
            const enemy* boss = nullptr;

            for(const enemy& e : _enemies)
            {
                // (Of a pair, the bar shows the first one standing.)
                if((is_boss(e.kind) || e.champion) && e.hp > 0 && ! boss)
                {
                    boss = &e;
                }
            }

            int bucket = boss ? (boss->hp * 10 + boss->max_hp - 1) / boss->max_hp : -1;

            if(bucket == _boss_bucket)
            {
                return;
            }

            _boss_bucket = bucket;
            _boss_bar.clear();
            _boss_name.clear();

            if(boss)
            {
                _text.set_center_alignment();
                (void) _text.generate_optional(0, 64,
                    boss->kind == enemy_kind::thornhide ? "THORNHIDE" :
                    boss->kind == enemy_kind::briarbill ? "BRIARBILL" :
                    boss->kind == enemy_kind::warden ? "WARDEN" :
                    is_boss_room_num(_current_room_num) ? boss_title_for_room(_current_room_num) :
                                                          mini_boss_for_room(_current_room_num).name, _boss_name);
            }

            for(int i = 0; i < bucket; ++i)
            {
                _boss_bar.push_back(bn::sprite_items::ember.create_sprite(-40 + i * 9, 74));
            }
        }

        // ------------------------------------------------- projectiles, pickups

        void update_projectiles()
        {
            boss_probe.debris_active = 0;
            for(auto it = _projectiles.begin(); it != _projectiles.end();)
            {
                bool airborne = it->launch_delay == 0;
                if(airborne)
                {
                    it->pos += it->vel;
                    --it->life;
                }
                else --it->launch_delay;
                it->sprite.set_position(project(it->pos, it->thorn ? 6 : it->debris ? 5 + it->launch_delay / 3 : fireball_lift));
                fly_z(it->sprite, depth_z(it->pos) - 1);
                if(it->thorn)
                {
                    it->sprite.set_visible(airborne);
                    set_frame(it->sprite, bn::sprite_items::thorn_shard, (it->life / 4) % 2);
                }
                else if(it->debris)
                    set_frame(it->sprite, bn::sprite_items::cairn_stone, (it->life / 5) % 4);
                else
                {
                    it->sprite.set_visible(airborne);
                    set_frame(it->sprite, bn::sprite_items::fireball, (it->life / 4) % 2);
                }
                bool hit_prop = false;
                for(const arena_prop& pr : _props)
                {
                    if(within(it->pos, pr.pos, 12))
                    {
                        hit_prop = true;
                        break;
                    }
                }

                bool out = hit_prop ||
                           _room.blocks_projectile(it->pos) ||
                           it->pos.x() < -run_arena_r - 4 || it->pos.x() > run_arena_r + 4 ||
                           it->pos.y() < -run_arena_r - 4 || it->pos.y() > run_arena_r + 4;

                if(airborne && _hp > 0 && within(it->pos, _pos, 6))
                {
                    int old_hp = _hp;
                    hurt_hero();
                    if(it->debris && _hp < old_hp) ++boss_probe.debris_hits;
                    out = ! _motor.invulnerable();
                }

                if(out || it->life <= 0)
                {
                    it = _projectiles.erase(it);
                }
                else
                {
                    if(it->debris) ++boss_probe.debris_active;
                    ++it;
                }
            }
        }

        void update_pickups()
        {
            for(auto it = _pickups.begin(); it != _pickups.end();)
            {
                ++it->life;
                bn::fixed d2 = dist2(it->pos, _pos);

                if(it->life > 20 && d2 < 40 * 40)
                {
                    it->pos += from_angle(angle_between(it->pos, _pos), 2);
                }

                it->sprite.set_position(project(it->pos, 3 + (it->life / 10) % 2));
                set_frame(it->sprite, bn::sprite_items::ember, (it->life / 6) % 2);

                if(it->life > 20 && d2 < 7 * 7)
                {
                    add_embers(it->value);
                    bn::sound_items::sfx_ember.play_optional(0.4);
                    it = _pickups.erase(it);
                    refresh_hud();
                }
                else
                {
                    ++it;
                }
            }
        }

        // A heavy blade hitting the ground: one hard vertical jolt that bounces
        // and settles, unlike the even jitter of _shake. Each step lasts two frames.
        static constexpr int quake_steps[] = { 5, -4, 4, -3, 2, -2, 1, -1 };
        static constexpr int quake_frames = 2 * int(sizeof(quake_steps) / sizeof(quake_steps[0]));

        int next_quake_offset()
        {
            int offset = 0;
            if(_quake > 0)
            {
                offset = quake_steps[(quake_frames - _quake) / 2];
                --_quake;
            }
            knight_probe.quake_y = offset;
            return offset;
        }

        void update_camera()
        {
            // A little lead in the direction of travel, so dashes open up space ahead.
            bn::fixed_point lead(_pos.x() + _motor.vel().x() * 6, _pos.y() + _motor.vel().y() * 6);
            bn::fixed_point target = project(lead, hero_lift);
            for(const enemy& e : _enemies)
            {
                if(e.kind == enemy_kind::thornhide && e.hp > 0)
                {
                    bn::fixed_point hero = project(_pos, hero_lift);
                    bn::fixed_point boar = project(e.pos);
                    target.set_x((bn::min(hero.x()-16,boar.x()-50) + bn::max(hero.x()+16,boar.x()+50))/2);
                    target.set_y((bn::min(hero.y()-14,boar.y()-48) + bn::max(hero.y()+14,boar.y()))/2);
                    target.set_x(bn::clamp(target.x(),hero.x()-95,hero.x()+95));
                    target.set_y(bn::clamp(target.y(),hero.y()-65,hero.y()+60));
                    break;
                }
            }
            // Clamp camera inside the active room dimensions (512x512 -> +/-136, 1024x512 -> +/-392!)
            target.set_x(bn::clamp(target.x(), bn::fixed(-_room.cam_max_x()), bn::fixed(_room.cam_max_x())));
            target.set_y(bn::clamp(target.y(), bn::fixed(-_room.cam_max_y()), bn::fixed(_room.cam_max_y())));
            _cam_pos.set_x(_cam_pos.x() + (target.x() - _cam_pos.x()) / 6);
            _cam_pos.set_y(_cam_pos.y() + (target.y() - _cam_pos.y()) / 6);

            // Kept inside the room, so a jolt at its edge never shows past the art.
            int cam_y = bn::clamp(_cam_pos.y().round_integer() + next_quake_offset(),
                                  -_room.cam_max_y(), _room.cam_max_y());
            if(_shake > 0)
            {
                --_shake;
                int m = _shake > 6 ? 3 : 2;
                _camera.set_position(
                    _cam_pos.x().round_integer() + _rng.get_int(-m, m + 1),
                    cam_y + _rng.get_int(-m, m + 1));
            }
            else
            {
                // Whole pixels, so the hero and the floor never round apart.
                _camera.set_position(_cam_pos.x().round_integer(), cam_y);
            }
            _room.update_weather(_cam_pos, _walk_tick);
            if(_hp_display > _hp)
            {
                if(_hp_drain_hold > 0)
                {
                    --_hp_drain_hold;
                }
                else
                {
                    int step = bn::max(1, (_hp_display - _hp + 5) / 6);
                    _hp_display = bn::max(_hp, _hp_display - step);
                    refresh_hud();
                }
            }
            else if(_hp_display < _hp)
            {
                _hp_display = _hp;
                refresh_hud();
            }
            if(_hud_retry)
            {
                refresh_hud();
            }
        }

        // ------------------------------------------------------------------ hud

        void refresh_hud()
        {
            _hearts.clear();

            // Crisp gilded HP bar (56x8: left cap + 5 pixel-accurate 8x8 fill segments + right cap)
            int fill_px = (_max_hp > 0 && _hp > 0) ? bn::clamp((_hp * 40 + _max_hp - 1) / _max_hp, 1, 40) : 0;
            int drain_px = (_max_hp > 0 && _hp_display > _hp)
                ? bn::clamp((_hp_display * 40 + _max_hp - 1) / _max_hp, fill_px, 40) : fill_px;

            if(auto cap_l = bn::sprite_items::hud_hp_bar.create_sprite_optional(-112, -72, 10))
            {
                cap_l->set_bg_priority(1);
                _hearts.push_back(bn::move(*cap_l));
            }
            for(int s = 0; s < 5; ++s)
            {
                int seg_fill = bn::clamp(fill_px - s * 8, 0, 8);
                int seg_drain = bn::clamp(drain_px - s * 8, 0, 8);
                int frame = (seg_fill == 0 && seg_drain > 0) ? 9 : seg_fill;
                if(auto seg = bn::sprite_items::hud_hp_bar.create_sprite_optional(-104 + s * 8, -72, frame))
                {
                    seg->set_bg_priority(1);
                    _hearts.push_back(bn::move(*seg));
                }
            }
            if(auto cap_r = bn::sprite_items::hud_hp_bar.create_sprite_optional(-64, -72, 11))
            {
                cap_r->set_bg_priority(1);
                _hearts.push_back(bn::move(*cap_r));
            }

            // Numeric HP readout right beside the bar (e.g. "60/60")
            _text.set_left_alignment();
            bn::string<12> hp_str = bn::to_string<4>(bn::max(0, _hp));
            hp_str += "/";
            hp_str += bn::to_string<4>(bn::max(1, _max_hp));
            bool hp_ok = _text.generate_optional(-57, -72, hp_str, _hearts);

            _ember_hud.clear();
            _ember_hud.push_back(bn::sprite_items::ember.create_sprite(84, -72));
            _ember_hud.back().set_bg_priority(1);
            // Butano gives the old digits' tiles back at the end of the frame,
            // so with sprite memory nearly full the new ones may not fit until
            // then: try again next frame rather than stop the game.
            bool emb_ok = _text.generate_optional(92, -72, bn::to_string<8>(_run_embers), _ember_hud);
            bn::string<8> lv_str("Lv");
            lv_str += bn::to_string<4>(_hero_lv_live);
            bool lv_ok = _text.generate_optional(82, -62, lv_str, _ember_hud);
            _hud_retry = ! (hp_ok && emb_ok && lv_ok);
        }
    };

    // Run state exceeds16KiB with streamed warrior/effect buffers. Keeping it
    // on the small IWRAM stack can overwrite globals during room generation.
    // Construct/destroy per expedition, but retain its storage in EWRAM.
    BN_DATA_EWRAM_BSS bn::optional<descent> active_descent;
}

run_result run_scene(const save_data& save, unsigned moment)
{
    descent& run=active_descent.emplace(save);
    // Starts in Sunlit Glade (L held, for the tests) stay repeatable.
    if(! bn::keypad::l_held()) run.stir(moment);
    run_result result=run.play();
    active_descent.reset();
    pace::reset();
    return result;
}

}
