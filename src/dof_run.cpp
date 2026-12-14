// One descent: a string of isometric arena rooms, a boon after each, and the Warden at the end.
//
// Everything lives in "world" floor coordinates: a square of side 2 * arena_r,
// drawn as a 2:1 isometric diamond. Positions are ground points (feet); sprites
// are drawn above them with project().

#include "dof_scenes.h"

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
#include "bn_regular_bg_ptr.h"
#include "bn_bg_palettes.h"
#include "bn_sprite_palettes.h"
#include "bn_sprite_text_generator.h"

#include "bn_regular_bg_items_arena.h"
#include "bn_sprite_items_hero.h"
#include "bn_sprite_items_shadow.h"
#include "bn_sprite_items_slash.h"
#include "bn_sprite_items_imp.h"
#include "bn_sprite_items_wraith.h"
#include "bn_sprite_items_warden.h"
#include "bn_sprite_items_fireball.h"
#include "bn_sprite_items_ember.h"
#include "bn_sprite_items_heart.h"
#include "bn_sprite_items_portal.h"
#include "bn_sprite_items_boons.h"
#include "bn_sound_items.h"

#include "common_variable_8x16_sprite_font.h"

namespace dof
{

namespace
{
    // Half size of the floor square in world units (matches scripts/make_standins.py).
    constexpr int arena_r = 56;

    // Screen y of the diamond centre, relative to the screen centre.
    constexpr int arena_screen_y = 8;

    // Hero sheet: 5 directions x (idle + 4 walk), then flash and burn-out frames.
    constexpr int hero_flash_frame = 25;
    constexpr int hero_burn_frame = 26;

    // How far above its ground point each sprite's centre is drawn.
    constexpr int hero_lift = 13;
    constexpr int imp_lift = 6;
    constexpr int wraith_lift = 16;
    constexpr int warden_lift = 29;
    constexpr int fireball_lift = 8;

    const bn::fixed_point portal_spot(-arena_r + 12, -arena_r + 12);

    enum class enemy_kind
    {
        imp,
        wraith,
        warden,
    };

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
        int anim = 0;
    };

    struct projectile
    {
        bn::sprite_ptr sprite;
        bn::fixed_point pos;
        bn::fixed_point vel;
        int life;
    };

    struct pickup
    {
        bn::sprite_ptr sprite;
        bn::fixed_point pos;
        int value;
        int life = 0;
    };

    struct boon
    {
        const char* name;
        const char* description;
    };

    constexpr boon boons[] = {
        { "Kindled Blade", "+1 slash damage" },
        { "Quickstep", "Move faster" },
        { "Hearthstone", "+1 max health, heal 1" },
        { "Tailwind", "Dash recovers faster" },
        { "Wide Arc", "Bigger slash" },
        { "Second Wind", "Heal to full" },
    };

    constexpr int boons_count = 6;

    // D-pad direction (screen) -> world direction. Diagonals run along the
    // isometric grid lines, like walls; straight presses run across them.
    struct dpad_dir
    {
        bn::fixed wx;
        bn::fixed wy;
        int slash_angle;  // screen angle of that direction, counter-clockwise from east
    };

    // Indexed [dy + 1][dx + 1].
    constexpr dpad_dir dpad_dirs[3][3] = {
        { { -1, 0, 153 }, { -0.7071, -0.7071, 90 }, { 0, -1, 27 } },
        { { -0.7071, 0.7071, 180 }, { 0, 0, 0 }, { 0.7071, -0.7071, 0 } },
        { { 0, 1, 207 }, { 0.7071, 0.7071, 270 }, { 1, 0, 333 } },
    };

    bn::fixed_point project(const bn::fixed_point& world, int lift = 0)
    {
        return bn::fixed_point(world.x() - world.y(), (world.x() + world.y()) / 2 + arena_screen_y - lift);
    }

    int depth_z(const bn::fixed_point& world)
    {
        // Nearer the viewer (bigger wx + wy) draws on top: lower z order.
        return -((world.x() + world.y()).round_integer() / 4);
    }

    bn::fixed dist2(const bn::fixed_point& a, const bn::fixed_point& b)
    {
        bn::fixed dx = a.x() - b.x();
        bn::fixed dy = a.y() - b.y();
        return dx * dx + dy * dy;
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
        bn::fixed lo = -arena_r + margin;
        bn::fixed hi = arena_r - margin;
        p.set_x(bn::clamp(p.x(), lo, hi));
        p.set_y(bn::clamp(p.y(), lo, hi));
        return p;
    }

    class descent
    {

    public:
        explicit descent(const save_data& save) :
            _save(save),
            _camera(bn::camera_ptr::create(0, 0)),
            _bg(bn::regular_bg_items::arena.create_bg(0, 0)),
            _hero(bn::sprite_items::hero.create_sprite(0, 40)),
            _hero_shadow(bn::sprite_items::shadow.create_sprite(0, 52)),
            _text(common::variable_8x16_sprite_font)
        {
            for(int i = 0; i < save.runs * 3 + save.heat; ++i)
            {
                _rng.update();
            }

            _max_hp = 3 + save.up_hp;
            _hp = _max_hp;
            _damage = 1 + save.up_damage;
            _dash_cooldown = 42 - save.up_dash * 7;

            _bg.set_camera(_camera);
            _hero.set_camera(_camera);
            _hero_shadow.set_camera(_camera);
            _hero_shadow.set_z_order(1000);
        }

        run_result play()
        {
            run_result result;

            for(int room = 1; room <= rooms_per_run; ++room)
            {
                result.room = room;

                if(! play_room(room))
                {
                    result.embers = _run_embers;
                    return result;
                }
            }

            result.won = true;
            result.embers = _run_embers;
            return result;
        }

    private:
        const save_data& _save;
        bn::random _rng;
        bn::camera_ptr _camera;
        bn::regular_bg_ptr _bg;
        bn::sprite_ptr _hero;
        bn::sprite_ptr _hero_shadow;
        bn::optional<bn::sprite_ptr> _slash;
        bn::optional<bn::sprite_ptr> _portal;
        bn::sprite_text_generator _text;
        bn::vector<enemy, 16> _enemies;
        bn::vector<projectile, 28> _projectiles;
        bn::vector<pickup, 20> _pickups;
        bn::vector<bn::sprite_ptr, 12> _hearts;
        bn::vector<bn::sprite_ptr, 8> _ember_hud;
        bn::vector<bn::sprite_ptr, 12> _boss_bar;
        bn::vector<bn::sprite_ptr, 24> _banner;

        // hero state (world coordinates)
        bn::fixed_point _pos;
        int _face_x = 0;   // last d-pad direction, screen space
        int _face_y = -1;
        int _max_hp = 3;
        int _hp = 3;
        int _damage = 1;
        bn::fixed _speed = 1.1;
        int _dash_cooldown = 42;
        bn::fixed _slash_scale = 1;
        int _walk_tick = 0;
        int _dash_timer = 0;
        int _dash_cd = 0;
        bn::fixed_point _dash_vel;
        int _attack_cd = 0;
        int _swing_timer = 0;
        int _swing_id = 0;
        int _invuln = 0;
        int _hit_flash = 0;
        int _shake = 0;
        int _run_embers = 0;
        int _boss_bucket = -1;

        bn::fixed_point facing_world() const
        {
            const dpad_dir& d = dpad_dirs[_face_y + 1][_face_x + 1];
            return bn::fixed_point(d.wx, d.wy);
        }

        int heat() const
        {
            return _save.heat;
        }

        int scaled_hp(int base) const
        {
            return (base * (4 + heat()) + 3) / 4;
        }

        bn::fixed enemy_speed(bn::fixed base) const
        {
            return base + base * heat() * bn::fixed(0.08);
        }

        static int radius(enemy_kind kind)
        {
            return kind == enemy_kind::imp ? 5 : kind == enemy_kind::wraith ? 7 : 14;
        }

        // ---------------------------------------------------------------- rooms

        bool play_room(int room)
        {
            bool boss_room = room == rooms_per_run;
            _pos = bn::fixed_point(arena_r - 14, arena_r - 14);
            _face_x = 0;
            _face_y = -1;
            _portal.reset();
            _projectiles.clear();
            _pickups.clear();
            _enemies.clear();
            _boss_bar.clear();
            _boss_bucket = -1;
            refresh_hud();
            update_hero_sprite(false);

            int waves = boss_room ? 1 : room < 3 ? 2 : 3;
            int wave = 0;
            int wave_delay = 50;
            bool cleared = false;
            bool boon_taken = false;

            show_banner(boss_room ? "The Warden" : room_label(room));
            fade_from_black();
            int banner_timer = 90;

            while(true)
            {
                if(banner_timer > 0 && --banner_timer == 0)
                {
                    _banner.clear();
                }

                if(! cleared && _enemies.empty())
                {
                    if(wave < waves)
                    {
                        if(--wave_delay <= 0)
                        {
                            spawn_wave(room, wave, boss_room);
                            ++wave;
                            wave_delay = 40;
                        }
                    }
                    else
                    {
                        cleared = true;
                        _projectiles.clear();

                        if(boss_room)
                        {
                            return finish_boss();
                        }

                        _run_embers += room * 2;
                        refresh_hud();
                    }
                }

                update_hero();
                update_enemies();
                update_projectiles();
                update_pickups();
                update_camera();

                if(_hp <= 0)
                {
                    burn_out();
                    return false;
                }

                if(cleared && ! boon_taken && _pickups.empty())
                {
                    choose_boon();
                    boon_taken = true;
                    _portal = bn::sprite_items::portal.create_sprite(project(portal_spot, 14));
                    _portal->set_camera(_camera);
                    _portal->set_z_order(depth_z(portal_spot) + 1);
                }

                if(_portal)
                {
                    _portal->set_tiles(bn::sprite_items::portal.tiles_item(), (_walk_tick / 8) % 2);

                    if(dist2(_pos, portal_spot) < 10 * 10)
                    {
                        bn::sound_items::sfx_select.play(0.6);
                        fade_to_black();
                        _banner.clear();
                        return true;
                    }
                }

                bn::core::update();
            }
        }

        static bn::string<16> room_label(int room)
        {
            bn::string<16> s = "Room ";
            s += bn::to_string<4>(room);
            return s;
        }

        void show_banner(const bn::string_view& text)
        {
            _banner.clear();
            _text.set_center_alignment();
            _text.generate(0, -20, text, _banner);
        }

        bn::fixed_point random_spawn()
        {
            bn::fixed_point p;

            for(int tries = 0; tries < 12; ++tries)
            {
                p = bn::fixed_point(_rng.get_int(-arena_r + 8, arena_r - 8), _rng.get_int(-arena_r + 8, arena_r - 8));

                if(dist2(p, _pos) > 55 * 55)
                {
                    break;
                }
            }

            return p;
        }

        void add_enemy(enemy_kind kind, const bn::fixed_point& p)
        {
            if(_enemies.full())
            {
                return;
            }

            const bn::sprite_item& item = kind == enemy_kind::imp ? bn::sprite_items::imp :
                    kind == enemy_kind::wraith ? bn::sprite_items::wraith : bn::sprite_items::warden;
            int base_hp = kind == enemy_kind::imp ? 2 : kind == enemy_kind::wraith ? 4 : 40;
            int hp = scaled_hp(base_hp);
            _enemies.push_back(enemy{ kind, item.create_sprite(project(p)), bn::sprite_items::shadow.create_sprite(project(p)),
                                      p, bn::fixed_point(), hp, hp });
            enemy& e = _enemies.back();
            e.sprite.set_camera(_camera);
            e.shadow.set_camera(_camera);
            e.shadow.set_z_order(1000);
            e.timer = kind == enemy_kind::wraith ? 90 + _rng.get_int(60) : 80;

            if(kind == enemy_kind::warden)
            {
                e.spawn = 45;
                e.shadow.set_scale(2);
            }
        }

        void spawn_wave(int room, int wave, bool boss_room)
        {
            if(boss_room)
            {
                add_enemy(enemy_kind::warden, bn::fixed_point(-16, -16));

                for(int i = 0; i < heat() / 2 && i < 3; ++i)
                {
                    add_enemy(enemy_kind::imp, random_spawn());
                }

                return;
            }

            int imps = bn::min(2 + room + heat() / 2 - (wave == 0 ? 1 : 0), 8);
            int wraiths = wave == 0 ? 0 : bn::min(room / 2 + heat() / 3, 3);

            for(int i = 0; i < imps; ++i)
            {
                add_enemy(enemy_kind::imp, random_spawn());
            }

            for(int i = 0; i < wraiths; ++i)
            {
                add_enemy(enemy_kind::wraith, random_spawn());
            }
        }

        bool finish_boss()
        {
            _boss_bar.clear();
            show_banner("The Warden falls");
            _run_embers += 10 + heat() * 3;
            refresh_hud();

            for(int i = 0; i < 120; ++i)
            {
                update_hero();
                update_pickups();
                update_camera();
                bn::core::update();
            }

            fade_to_black(30);
            _banner.clear();
            return true;
        }

        void burn_out()
        {
            bn::sound_items::sfx_boom.play(0.6);
            _slash.reset();
            _hero.set_horizontal_flip(false);

            for(int i = 0; i < 90; ++i)
            {
                int frame = i < 30 ? ((i / 4) % 2 ? 0 : hero_flash_frame) : i < 55 ? hero_burn_frame : hero_burn_frame + 1;
                _hero.set_visible(true);
                _hero.set_tiles(bn::sprite_items::hero.tiles_item(), frame);
                update_camera();
                bn::core::update();
            }

            fade_to_black(30);
        }

        // ---------------------------------------------------------------- boons

        void choose_boon()
        {
            int options[3];
            int count = 0;

            while(count < 3)
            {
                int pick = _rng.get_int(boons_count);
                bool dup = false;

                for(int i = 0; i < count; ++i)
                {
                    dup |= options[i] == pick;
                }

                if(! dup)
                {
                    options[count++] = pick;
                }
            }

            bn::bg_palettes::set_brightness(-0.5);
            bn::vector<bn::sprite_ptr, 3> icons;

            for(int i = 0; i < 3; ++i)
            {
                icons.push_back(bn::sprite_items::boons.create_sprite(-56 + i * 56, -12, options[i]));
                icons.back().set_z_order(-1000);
            }

            bn::vector<bn::sprite_ptr, 32> labels;
            bn::vector<bn::sprite_ptr, 8> title;
            _text.set_center_alignment();
            _text.generate(0, -48, "Choose a boon", title);
            int selected = 1;
            bool dirty = true;

            for(int frame = 0;; ++frame)
            {
                if(dirty)
                {
                    dirty = false;
                    labels.clear();
                    _text.generate(0, 14, boons[options[selected]].name, labels);
                    _text.generate(0, 32, boons[options[selected]].description, labels);
                }

                for(int i = 0; i < 3; ++i)
                {
                    int lift = i == selected ? ((frame / 8) % 2) * 2 + 2 : 0;
                    icons[i].set_y(-12 - lift);
                }

                if(bn::keypad::left_pressed())
                {
                    selected = (selected + 2) % 3;
                    dirty = true;
                }
                else if(bn::keypad::right_pressed())
                {
                    selected = (selected + 1) % 3;
                    dirty = true;
                }
                else if(frame > 15 && bn::keypad::a_pressed())
                {
                    apply_boon(options[selected]);
                    bn::sound_items::sfx_ember.play(0.8);
                    break;
                }

                bn::core::update();
            }

            bn::bg_palettes::set_brightness(0);
            refresh_hud();
        }

        void apply_boon(int index)
        {
            switch(index)
            {
            case 0:
                ++_damage;
                break;

            case 1:
                _speed += bn::fixed(0.18);
                break;

            case 2:
                if(_max_hp < 10)
                {
                    ++_max_hp;
                }

                _hp = bn::min(_hp + 1, _max_hp);
                break;

            case 3:
                _dash_cooldown = bn::max(_dash_cooldown * 3 / 4, 12);
                break;

            case 4:
                _slash_scale += bn::fixed(0.25);
                break;

            default:
                _hp = _max_hp;
                break;
            }
        }

        // ----------------------------------------------------------------- hero

        void update_hero()
        {
            int dx = int(bn::keypad::right_held()) - int(bn::keypad::left_held());
            int dy = int(bn::keypad::down_held()) - int(bn::keypad::up_held());
            bool walking = false;

            if(_hp > 0 && _dash_timer > 0)
            {
                --_dash_timer;
                _pos += _dash_vel;
                walking = true;
            }
            else if(_hp > 0 && (dx != 0 || dy != 0))
            {
                _face_x = dx;
                _face_y = dy;
                bn::fixed_point dir = facing_world();
                _pos += bn::fixed_point(dir.x() * _speed, dir.y() * _speed);
                walking = true;
            }

            _pos = clamp_to_arena(_pos, 4);

            if(_hp > 0 && bn::keypad::b_pressed() && _dash_cd == 0)
            {
                bn::fixed_point dir = facing_world();
                _dash_vel = bn::fixed_point(dir.x() * 3, dir.y() * 3);
                _dash_timer = 9;
                _dash_cd = _dash_cooldown;
                _invuln = bn::max(_invuln, 12);
                bn::sound_items::sfx_dash.play(0.5);
            }

            if(_hp > 0 && bn::keypad::a_pressed() && _attack_cd == 0)
            {
                _swing_timer = 12;
                _attack_cd = 16;
                ++_swing_id;
                bn::sound_items::sfx_slash.play(0.6);
            }

            if(_dash_cd > 0)
            {
                --_dash_cd;
            }

            if(_attack_cd > 0)
            {
                --_attack_cd;
            }

            if(_invuln > 0)
            {
                --_invuln;
            }

            if(_hit_flash > 0)
            {
                --_hit_flash;
            }

            if(walking)
            {
                ++_walk_tick;
            }

            update_hero_sprite(walking);
            update_slash();
        }

        void update_hero_sprite(bool walking)
        {
            int ax = _face_x < 0 ? -_face_x : _face_x;
            int dir = _face_y > 0 ? (ax ? 1 : 0) : _face_y < 0 ? (ax ? 3 : 4) : 2;
            int frame = dir * 5 + (walking ? 1 + (_walk_tick / 6) % 4 : 0);

            if(_hit_flash > 0)
            {
                frame = hero_flash_frame;
            }

            _hero.set_tiles(bn::sprite_items::hero.tiles_item(), frame);
            _hero.set_horizontal_flip(_face_x < 0);
            _hero.set_position(project(_pos, hero_lift));
            _hero.set_z_order(depth_z(_pos));
            _hero.set_visible(_invuln == 0 || _dash_timer > 0 || (_invuln / 3) % 2 == 0);
            _hero_shadow.set_position(project(_pos));
        }

        void update_slash()
        {
            if(_swing_timer <= 0)
            {
                _slash.reset();
                return;
            }

            --_swing_timer;
            int frame = (11 - _swing_timer) / 3;
            bn::fixed_point dir = facing_world();
            bn::fixed reach = 11 * _slash_scale;
            bn::fixed_point centre(_pos.x() + dir.x() * reach, _pos.y() + dir.y() * reach);

            if(! _slash)
            {
                _slash = bn::sprite_items::slash.create_sprite(project(centre, 8));
                _slash->set_camera(_camera);
            }

            _slash->set_position(project(centre, 8));
            _slash->set_tiles(bn::sprite_items::slash.tiles_item(), frame);
            _slash->set_rotation_angle(dpad_dirs[_face_y + 1][_face_x + 1].slash_angle);
            _slash->set_scale(_slash_scale);
            _slash->set_z_order(depth_z(centre) - 1);

            if(frame > 2)
            {
                return;
            }

            bn::fixed hit_radius = 12 * _slash_scale;

            for(enemy& e : _enemies)
            {
                if(e.spawn > 0 || e.hp <= 0 || e.last_swing == _swing_id)
                {
                    continue;
                }

                bn::fixed reach_sq = (hit_radius + radius(e.kind)) * (hit_radius + radius(e.kind));

                if(dist2(centre, e.pos) < reach_sq)
                {
                    e.last_swing = _swing_id;
                    e.hp -= _damage;
                    e.flash = 6;

                    if(e.kind != enemy_kind::warden)
                    {
                        e.knock = bn::fixed_point(dir.x() * 3, dir.y() * 3);
                    }

                    bn::sound_items::sfx_hit.play(0.7);
                    _shake = bn::max(_shake, 3);
                }
            }
        }

        void hurt_hero()
        {
            if(_invuln > 0 || _hp <= 0)
            {
                return;
            }

            --_hp;
            _invuln = 60;
            _hit_flash = 8;
            _shake = 8;
            bn::sound_items::sfx_hurt.play(0.8);
            refresh_hud();
        }

        // -------------------------------------------------------------- enemies

        void fire(const bn::fixed_point& from, bn::fixed angle, bn::fixed speed)
        {
            if(_projectiles.full())
            {
                return;
            }

            _projectiles.push_back(projectile{ bn::sprite_items::fireball.create_sprite(project(from, fireball_lift)), from,
                                              from_angle(angle, speed), 300 });
            _projectiles.back().sprite.set_camera(_camera);
        }

        void drop_embers(const bn::fixed_point& at, int count)
        {
            for(int i = 0; i < count && ! _pickups.full(); ++i)
            {
                bn::fixed_point p = clamp_to_arena(bn::fixed_point(at.x() + _rng.get_int(-6, 7),
                                                                   at.y() + _rng.get_int(-6, 7)), 2);
                _pickups.push_back(pickup{ bn::sprite_items::ember.create_sprite(project(p, 3)), p, 1 });
                _pickups.back().sprite.set_camera(_camera);
                _pickups.back().sprite.set_z_order(500);
            }
        }

        void update_enemies()
        {
            for(enemy& e : _enemies)
            {
                ++e.anim;

                if(e.spawn > 0)
                {
                    --e.spawn;
                    int flash_frame = e.kind == enemy_kind::imp ? 2 : e.kind == enemy_kind::wraith ? 3 : 4;
                    const bn::sprite_item& item = e.kind == enemy_kind::imp ? bn::sprite_items::imp :
                            e.kind == enemy_kind::wraith ? bn::sprite_items::wraith : bn::sprite_items::warden;
                    e.sprite.set_tiles(item.tiles_item(), (e.spawn / 3) % 2 ? flash_frame : 0);
                    place_enemy(e);
                    continue;
                }

                if(e.hp <= 0)
                {
                    continue;
                }

                bn::fixed d2 = dist2(e.pos, _pos);
                bn::fixed to_hero = angle_between(e.pos, _pos);

                switch(e.kind)
                {
                case enemy_kind::imp:
                    e.pos += from_angle(to_hero, enemy_speed(0.6));
                    break;

                case enemy_kind::wraith:
                    if(d2 > 70 * 70)
                    {
                        e.pos += from_angle(to_hero, enemy_speed(0.3));
                    }
                    else if(d2 < 45 * 45)
                    {
                        e.pos -= from_angle(to_hero, enemy_speed(0.3));
                    }

                    if(--e.timer <= 0)
                    {
                        fire(e.pos, to_hero, enemy_speed(1.0));
                        e.timer = 130 - heat() * 8 + _rng.get_int(40);
                    }
                    break;

                default:
                    update_warden(e, d2, to_hero);
                    break;
                }

                e.pos += e.knock;
                e.knock = bn::fixed_point(e.knock.x() * bn::fixed(0.75), e.knock.y() * bn::fixed(0.75));
                e.pos = clamp_to_arena(e.pos, radius(e.kind));

                int touch = radius(e.kind) + 4;

                if(d2 < touch * touch)
                {
                    hurt_hero();
                }

                if(e.flash > 0)
                {
                    --e.flash;
                }

                update_enemy_sprite(e);
            }

            for(auto it = _enemies.begin(); it != _enemies.end();)
            {
                if(it->hp <= 0 && it->spawn == 0)
                {
                    if(it->kind == enemy_kind::warden)
                    {
                        bn::sound_items::sfx_boom.play(1);
                        _shake = 30;
                    }
                    else
                    {
                        drop_embers(it->pos, it->kind == enemy_kind::imp ? 1 : 2);
                    }

                    it = _enemies.erase(it);
                }
                else
                {
                    ++it;
                }
            }

            update_boss_bar();
        }

        void update_warden(enemy& e, bn::fixed d2, bn::fixed to_hero)
        {
            --e.timer;

            switch(e.state)
            {
            case 0:  // stalk
                e.pos += from_angle(to_hero, enemy_speed(0.3));

                if(e.timer <= 0)
                {
                    if(d2 < 50 * 50)
                    {
                        e.state = 1;
                        e.timer = 36 - heat() * 2;
                    }
                    else
                    {
                        int spread = 3 + (heat() >= 3 ? 2 : 0);

                        for(int i = 0; i < spread; ++i)
                        {
                            fire(e.pos, to_hero + (i - spread / 2) * 18, enemy_speed(0.95));
                        }

                        e.timer = 90 - heat() * 4;
                    }
                }
                break;

            case 1:  // wind up
                if(e.timer <= 0)
                {
                    e.state = 2;
                    e.timer = 26;
                    int ring = 8 + heat();
                    bn::fixed offset = _rng.get_int(45);

                    for(int i = 0; i < ring; ++i)
                    {
                        fire(e.pos, offset + bn::fixed(360 * i) / ring, enemy_speed(0.85));
                    }

                    bn::sound_items::sfx_boom.play(0.7);
                    _shake = 14;
                }
                break;

            default:  // slam recovery
                if(e.timer <= 0)
                {
                    e.state = 0;
                    e.timer = 70;
                }
                break;
            }
        }

        void place_enemy(enemy& e)
        {
            int lift = e.kind == enemy_kind::imp ? imp_lift : e.kind == enemy_kind::wraith ? wraith_lift : warden_lift;

            if(e.kind == enemy_kind::wraith)
            {
                lift += (e.anim / 12) % 2;  // gentle hover
            }

            e.sprite.set_position(project(e.pos, lift));
            e.sprite.set_z_order(depth_z(e.pos));
            e.shadow.set_position(project(e.pos));
        }

        void update_enemy_sprite(enemy& e)
        {
            int frame = 0;
            const bn::sprite_item* item = &bn::sprite_items::imp;

            switch(e.kind)
            {
            case enemy_kind::imp:
                frame = e.flash ? 2 : (e.anim / 8) % 2;
                break;

            case enemy_kind::wraith:
                item = &bn::sprite_items::wraith;
                frame = e.flash ? 3 : e.timer < 24 ? 2 : (e.anim / 14) % 2;
                break;

            default:
                item = &bn::sprite_items::warden;
                frame = e.flash ? 4 : e.state == 1 ? 2 : e.state == 2 ? 3 : (e.anim / 16) % 2;
                break;
            }

            e.sprite.set_tiles(item->tiles_item(), frame);
            e.sprite.set_horizontal_flip(project(_pos).x() < project(e.pos).x() && e.kind != enemy_kind::imp);
            place_enemy(e);
        }

        void update_boss_bar()
        {
            const enemy* boss = nullptr;

            for(const enemy& e : _enemies)
            {
                if(e.kind == enemy_kind::warden)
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

            for(int i = 0; i < bucket; ++i)
            {
                _boss_bar.push_back(bn::sprite_items::ember.create_sprite(-40 + i * 9, 74));
            }
        }

        // ------------------------------------------------- projectiles, pickups

        void update_projectiles()
        {
            for(auto it = _projectiles.begin(); it != _projectiles.end();)
            {
                it->pos += it->vel;
                --it->life;
                it->sprite.set_position(project(it->pos, fireball_lift));
                it->sprite.set_z_order(depth_z(it->pos) - 1);
                it->sprite.set_tiles(bn::sprite_items::fireball.tiles_item(), (it->life / 4) % 2);
                bool out = it->pos.x() < -arena_r - 4 || it->pos.x() > arena_r + 4 ||
                           it->pos.y() < -arena_r - 4 || it->pos.y() > arena_r + 4;

                if(_hp > 0 && dist2(it->pos, _pos) < 6 * 6)
                {
                    hurt_hero();
                    out = _invuln > 0 && _dash_timer == 0;
                }

                if(out || it->life <= 0)
                {
                    it = _projectiles.erase(it);
                }
                else
                {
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
                it->sprite.set_tiles(bn::sprite_items::ember.tiles_item(), (it->life / 6) % 2);

                if(it->life > 20 && d2 < 7 * 7)
                {
                    _run_embers += it->value;
                    bn::sound_items::sfx_ember.play(0.4);
                    it = _pickups.erase(it);
                    refresh_hud();
                }
                else
                {
                    ++it;
                }
            }
        }

        void update_camera()
        {
            if(_shake > 0)
            {
                --_shake;
                int m = _shake > 6 ? 3 : 2;
                _camera.set_position(_rng.get_int(-m, m + 1), _rng.get_int(-m, m + 1));
            }
            else
            {
                _camera.set_position(0, 0);
            }
        }

        // ------------------------------------------------------------------ hud

        void refresh_hud()
        {
            _hearts.clear();

            for(int i = 0; i < _max_hp; ++i)
            {
                _hearts.push_back(bn::sprite_items::heart.create_sprite(-112 + i * 9, -72, i < _hp ? 0 : 1));
            }

            _ember_hud.clear();
            _ember_hud.push_back(bn::sprite_items::ember.create_sprite(84, -72));
            _text.set_left_alignment();
            _text.generate(92, -72, bn::to_string<8>(_run_embers), _ember_hud);
        }
    };
}

run_result run_scene(const save_data& save)
{
    descent run(save);
    return run.play();
}

}
