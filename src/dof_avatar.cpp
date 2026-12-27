#include "dof_avatar.h"

#include "bn_blending.h"
#include "bn_utility.h"
#include "bn_sprite_palette_item.h"
#include "bn_sprite_palettes.h"
#include "bn_math.h"
#include "bn_sprite_tiles_ptr.h"

#include "bn_sprite_items_hero_ash.h"
#include "bn_sprite_items_hero_sai.h"
#include "bn_sprite_items_sai_ring_back.h"
#include "bn_sprite_items_sai_ring_front.h"
#include "bn_sprite_double_size_mode.h"
#include "dof_sai_art.h"
#include "dof_rose_art.h"
#include "dof_wren_art.h"
#include "dof_tor_art.h"
#include "bn_sprite_items_hero_tor.h"
#include "bn_memory.h"
#include "bn_array.h"
#include "bn_sprite_items_hero_wren.h"
#include "bn_sprite_items_hero_rose.h"
#include "bn_sprite_items_rose_ring_back.h"
#include "bn_sprite_items_rose_ring_front.h"
#include "bn_sprite_items_hero_throw.h"
#include "bn_sprite_items_hero_fall.h"
#include "dof_throw_art.h"
#include "dof_fall_art.h"
#include "dof_fall_probe.h"
#include "bn_sprite_items_shadow.h"
#include "bn_sprite_items_pip.h"
#include "bn_sprite_items_hero_cyclone.h"
#include "dof_combo_art.h"
#include "dof_gait.h"
#include "dof_vertical_run_art.h"
#include "bn_sprite_items_hero_run_vertical.h"

#include "dof_iso.h"

namespace dof
{

palette_probe_t palette_probe;
fall_anim_probe_t fall_anim_probe;
gait_probe_t gait_probe;
sai_art::probe_t sai_art::probe;
wren_art::probe_t wren_art::probe;
tor_art::probe_t tor_art::probe;
BN_DATA_EWRAM_BSS bn::array<bn::tile,64> tor_body_buffer;
static_assert(hero_avatar::fall_frames == fall_art::total_ticks);

namespace
{
    // Dash afterimages are flat ember silhouettes: they read as a clean streak
    // whatever the hero's own palette is. One palette for all of them (it used
    // to be three heats), since the GBA only has 16 sprite palettes.
    constexpr bn::color silhouette(int r, int g, int b, int index)
    {
        return index == 0 ? bn::color(31, 0, 31) : bn::color(r, g, b);
    }

    constexpr bn::color ghost_colors[16] = {
        silhouette(0, 0, 0, 0), silhouette(31, 17, 4, 1), silhouette(31, 17, 4, 2), silhouette(31, 17, 4, 3),
        silhouette(31, 17, 4, 4), silhouette(31, 17, 4, 5), silhouette(31, 17, 4, 6), silhouette(31, 17, 4, 7),
        silhouette(31, 17, 4, 8), silhouette(31, 17, 4, 9), silhouette(31, 17, 4, 10), silhouette(31, 17, 4, 11),
        silhouette(31, 17, 4, 12), silhouette(31, 17, 4, 13), silhouette(31, 17, 4, 14), silhouette(31, 17, 4, 15),
    };

    // Whole pixels only: a sprite and the floor rounding differently makes the
    // hero shimmer against the ground while moving.
    bn::fixed_point snap(const bn::fixed_point& p)
    {
        return bn::fixed_point(p.x().round_integer(), p.y().round_integer());
    }

    constexpr int ghost_life = 9;

    // Crimson-Ember palette for playable companion hero "Kael" (variant == 1):
    // swaps Sky's teal/cyan scarf (indices 4, 12, 14) to fiery crimson-gold!
    constexpr bn::color companion_colors[16] = {
        bn::color(31,  0, 31), bn::color( 6,  4,  5), bn::color( 7,  6,  6), bn::color(11,  9,  9),
        bn::color(19,  5,  6), bn::color(17, 13,  9), bn::color(24, 17, 11), bn::color(28, 21, 14),
        bn::color(17, 12,  8), bn::color(20, 16,  6), bn::color(26, 22,  8), bn::color(13,  9,  6),
        bn::color(29, 10,  9), bn::color(18, 18, 17), bn::color(31, 22, 18), bn::color(28, 27, 23),
    };
    constexpr bn::sprite_palette_item companion_palette(companion_colors, bn::bpp_mode::BPP_4);
}

void hero_avatar::set_hero_variant(int variant)
{
    if(variant == _variant) return;
    _variant = variant;
    clear_effects();
    _spin_sprite.reset();
    _tor_shown=-1;
    if(variant==tor_art::variant)
    {
        const auto& item=bn::sprite_items::hero_tor;
        bn::memory::copy(item.tiles_item().tiles_ref()[0],64,tor_body_buffer[0]);
        bn::sprite_tiles_item tiles(bn::span<const bn::tile>(tor_body_buffer.data(),64),bn::bpp_mode::BPP_4);
        bn::sprite_item streamed(item.shape_size(),tiles,item.palette_item());
        _sprite.set_item(streamed,0);
        return;
    }
    if(variant == wren_art::variant)
    {
        _sprite.set_item(bn::sprite_items::hero_wren,0);
        _sprite.set_palette(bn::sprite_items::hero_wren.palette_item());
        return;
    }
    if(variant == sai_art::variant || variant == rose_art::variant)
    {
        const bn::sprite_item& item = variant == rose_art::variant ? bn::sprite_items::hero_rose : bn::sprite_items::hero_sai;
        _sprite.set_item(item, 0);
        _sprite.set_palette(item.palette_item());
        return;
    }
    _sprite.set_item(bn::sprite_items::hero_ash, 0);
    if(variant == 1)
    {
        _sprite.set_palette(companion_palette);
    }
    else
    {
        _sprite.set_palette(bn::sprite_items::hero_ash.palette_item());
    }
}

hero_avatar::hero_avatar(const bn::camera_ptr& camera) :
    _camera(camera),
    _sprite(bn::sprite_items::hero_ash.create_sprite(0, 0)),
    _shadow(bn::sprite_items::shadow.create_sprite(0, 0)),
    _ghost_palette(bn::sprite_palette_item(ghost_colors, bn::bpp_mode::BPP_4).create_palette()),
    _fx(camera)
{
    _sprite.set_camera(_camera);
    _shadow.set_camera(_camera);
    _shadow.set_z_order(1000);
    _shadow.set_blending_enabled(true);
    bn::blending::set_transparency_alpha(0.45);
}

void hero_avatar::set_fall(int tick)
{
    if(tick == 0)
    {
        // Cut the dash cleanly when the ground gives way.
        _squash = 0;
        _ghosts.clear();
        _fx.clear();
        _sprite.remove_affine_mat();
    }
    else if(tick < 0 && _fall_tick >= 0)
    {
        _sprite.remove_affine_mat();
        _sprite.set_visible(true);
        _shadow.set_visible(true);
        _anim = 0;
        _has_last_pos = false;
    }

    _fall_tick = tick;
}

void hero_avatar::clear_effects()
{
    _sai_rings.clear();
    _sai_ring_age[0] = _sai_ring_age[1] = -1000;
    _ghosts.clear();
    _fx.clear();
    _squash = 0;
    _forced_frame = -1;
    _anim = 0;
    _has_last_pos = false;
    _sprite.remove_affine_mat();
}

void hero_avatar::_update_pips(int charges, int max_charges)
{
    if(charges == _shown_charges && max_charges == _shown_max)
    {
        return;
    }

    _shown_charges = charges;
    _shown_max = max_charges;
    _pips.clear();

    for(int i = 0; i < max_charges && ! _pips.full(); ++i)
    {
        _pips.push_back(bn::sprite_items::pip.create_sprite(-112 + i * 8, -63, i < charges ? 0 : 1));
        _pips.back().set_bg_priority(1);
    }
}

void hero_avatar::_update_sai(const hero_motor& motor, int max_charges, bool flash, bool blink,
                              int attack_tick, int fx, int fy, int throw_tick, int spin_tick,
                              int swing_stage, int slash_level)
{
    ++_tick;
    bool rose = _variant == rose_art::variant;
    const bn::sprite_item& body = rose ? bn::sprite_items::hero_rose : bn::sprite_items::hero_sai;
    const bn::sprite_item& ring_back = rose ? bn::sprite_items::rose_ring_back : bn::sprite_items::sai_ring_back;
    const bn::sprite_item& ring_front = rose ? bn::sprite_items::rose_ring_front : bn::sprite_items::sai_ring_front;
    const bn::fixed_point& pos = motor.pos();
    bool rear = fy < 0;
    int frame = rear ? 14 + (_tick / 24) % 2 : (_tick / 24) % 2;
    int state = 0;
    int lift = 0;
    if(motor.speed() > bn::fixed(0.15))
    {
        bn::fixed stride = 0;
        if(_has_last_pos)
        {
            bn::fixed_point delta = pos - _last_pos;
            if(bn::abs(delta.x()) < 8 && bn::abs(delta.y()) < 8)
            {
                stride = bn::fixed(bn::sqrt((delta.x()*delta.x()+delta.y()*delta.y())*256))/16;
                stride /= direction_scale(fx, fy, tuning().screen_even_pct);
            }
        }
        _anim += stride;
        int pose = (_anim / gait::distance_per_pose).integer() % 6;
        frame = (rear ? 8 : fx == 0 ? 16 : 2) + pose;
        state = 1;
        gait_probe.pose = pose;
        gait_probe.view = rear ? 2 : fx == 0 ? 1 : 0;
    }
    else _anim = 0;
    if(attack_tick >= 0)
    {
        int pose = swing_stage == 2 ? 4 + combat_art::pose_at(attack_tick, sai_art::second_ticks) :
                                     combat_art::pose_at(attack_tick, sai_art::first_ticks);
        frame = (rear ? 40 : 32) + pose;
        if(rose)
        {
            pose = swing_stage == 3 ? combat_art::pose_at(attack_tick,rose_art::heavy_ticks) :
                   swing_stage == 2 ? combat_art::pose_at(attack_tick,rose_art::backhand_ticks) :
                                      combat_art::pose_at(attack_tick,rose_art::forehand_ticks);
            frame = (swing_stage == 3 ? 72 : swing_stage == 2 ? 56 : 32) + (rear ? 8 : 0) + pose;
        }
        state = 2;
        if(attack_tick == 0 && !rose)
        {
            int side = swing_stage == 2 ? 1 : 0;
            _sai_ring_age[side] = side ? 0 : -2;
            _sai_ring_spin[side] = false;
        }
    }
    if(throw_tick >= 0)
    {
        frame = throw_tick < throw_art::release_tick ? 28 : throw_tick < throw_art::catch_tick ? 29 : 30;
        state = 4;
    }
    if(spin_tick >= 0)
    {
        int pose = rose ? combat_art::pose_at(spin_tick,rose_art::spin_ticks) : combat_art::pose_at(spin_tick, sai_art::spin_ticks);
        lift = rose ? 0 : sai_art::hop[pose];
        frame = 48 + pose;
        if(rear)
        {
            constexpr int back_turn[] = { 14,14,52,53,50,51,14,14 };
            frame = back_turn[pose];
        }
        state = 3;
        if(spin_tick == 0)
        {
            _sai_ring_age[0] = rose ? 0 : -4;
            _sai_ring_age[1] = rose ? -1000 : -5;
            _sai_ring_spin[0] = _sai_ring_spin[1] = true;
        }
    }
    if(motor.dashing())
    {
        frame = rear ? 9 : 3;
        state = 7;
        _sai_ring_age[0] = _sai_ring_age[1] = -1000;
    }
    if(_forced_frame >= 0)
    {
        frame = 24 + bn::clamp(_forced_frame - combat_art::death_start, 0, 3);
        state = 5;
    }
    if(_fall_tick >= 0)
    {
        frame = _fall_tick < 8 ? 22 : 23;
        lift = -bn::min(36, _fall_tick * _fall_tick / 16);
        state = 6;
    }
    if(state == 4 || state == 5 || state == 6)
        _sai_ring_age[0] = _sai_ring_age[1] = -1000;

    show_frame(_sprite, body, frame);
    if(flash) _sprite.set_palette(_ghost_palette);
    else _sprite.set_palette(body.palette_item());
    _sprite.set_horizontal_flip(fx < 0);
    _sprite.set_position(snap(project(pos, hero_lift + lift)));
    _sprite.set_z_order(depth_z(pos));
    _sprite.set_visible(!blink && (_fall_tick < 0 || _fall_tick < 20));
    _shadow.set_position(snap(project(pos)));
    _shadow.set_visible(_fall_tick < 0);
    _shown_frame = frame;
    _last_pos = pos;
    _has_last_pos = true;
    _spin_sprite.reset();

    int active_sides[2];
    int count = 0;
    for(int side = 0; side < 2; ++side)
    {
        int duration = rose ? 19 : _sai_ring_spin[side] ? 12 : 14;
        if(_sai_ring_age[side] >= 0 && _sai_ring_age[side] < duration) active_sides[count++] = side;
    }
    int wanted = count * 2;
    int extra_tiles = (wanted - _sai_rings.size()) * 32;
    if(extra_tiles > 0 && bn::sprite_tiles::available_tiles_count() < extra_tiles + decor_reserve_tiles)
    {
        wanted = 0;
        ++palette_probe.decor_skipped;
    }
    while(_sai_rings.size() > wanted) _sai_rings.pop_back();
    while(_sai_rings.size() < wanted)
    {
        const bn::sprite_item& item = _sai_rings.size() % 2 ? ring_front : ring_back;
        auto made = item.create_sprite_optional(0, 0, 0);
        if(!made)
        {
            _sai_rings.clear();
            ++palette_probe.decor_skipped;
            break;
        }
        made->set_camera(_camera);
        _sai_rings.push_back(bn::move(*made));
    }
    bn::fixed scale = 1 + bn::fixed(bn::clamp(slash_level, 0, 2)) / 5;
    for(int i = 0; i < _sai_rings.size(); ++i)
    {
        int side = active_sides[i / 2];
        int age = _sai_ring_age[side];
        bool spinning = _sai_ring_spin[side];
        int first = spinning ? 1 : 2;
        int second = first * 2;
        int tail = spinning ? 6 : 8;
        int pose = age < first ? 0 : age < second ? 1 : age < tail ? 2 : 3 + age - tail;
        int index = rose ? age : side * 9 + pose;
        bool back = i % 2 == 0;
        const bn::sprite_item& item = back ? ring_back : ring_front;
        // Not set_tiles_ref: a ring can want tiles another ring, or one just
        // removed, still has loaded, and loading them twice stops the game.
        if(auto tiles = item.tiles_item().create_tiles_optional(index)) _sai_rings[i].set_tiles(*tiles);
        bool up = !spinning && rear;
        bn::fixed_point center = project(pos, 10);
        if(!spinning) center += bn::fixed_point(fx * 8, fy * 4);
        bn::fixed offset = (back ? -16 : 16) * scale;
        if(up) offset = -offset;
        _sai_rings[i].set_position(snap(center + bn::fixed_point(0, offset)));
        _sai_rings[i].set_horizontal_flip(fx < 0);
        _sai_rings[i].set_vertical_flip(up);
        if(slash_level > 0)
        {
            _sai_rings[i].set_scale(scale);
            _sai_rings[i].set_double_size_mode(bn::sprite_double_size_mode::ENABLED);
        }
        else _sai_rings[i].remove_affine_mat();
        _sai_rings[i].set_z_order(depth_z(pos) + ((back != up) ? 1 : -1));
        _sai_rings[i].set_visible(!blink);
    }
    for(int side = 0; side < 2; ++side)
    {
        if(_sai_ring_age[side] >= -5)
        {
            if(++_sai_ring_age[side] >= (rose ? 19 : _sai_ring_spin[side] ? 12 : 14)) _sai_ring_age[side] = -1000;
        }
    }
    if(motor.dash_started()) _dash_tick = 0;
    if(state == 7 && _dash_tick++ % 2 == 0)
    {
        if(_ghosts.full()) _ghosts.erase(_ghosts.begin());
        auto made = body.create_sprite_optional(snap(project(pos, hero_lift)), frame);
        if(made)
        {
            made->set_palette(_ghost_palette);
            made->set_camera(_camera);
            made->set_horizontal_flip(fx < 0);
            made->set_z_order(depth_z(pos) + 1);
            _ghosts.push_back(ghost{ bn::move(*made), ghost_life });
        }
    }
    for(auto it = _ghosts.begin(); it != _ghosts.end();)
    {
        if(--it->life <= 0) it = _ghosts.erase(it);
        else { it->sprite.set_visible(it->life > 3 || it->life % 2); ++it; }
    }
    _fx.update();
    _update_pips(motor.charges(), max_charges);
    gait_probe.lift = 0;
    gait_probe.frame = frame;
    gait_probe.sprite_y = _sprite.y().round_integer();
    gait_probe.ground_y = project(pos).y().round_integer();
    sai_art::probe = { _variant, frame, state, _sai_rings.size(), lift,
                       bn::sprite_tiles::available_tiles_count(), project(pos).x().round_integer(),
                       project(pos).y().round_integer() };
    palette_probe.used_colors = bn::sprite_palettes::used_colors_count();
    palette_probe.peak_colors = bn::max(palette_probe.peak_colors, palette_probe.used_colors);
    palette_probe.free_tiles = sai_art::probe.free_tiles;
    palette_probe.min_free_tiles = bn::min(palette_probe.min_free_tiles, palette_probe.free_tiles);
    palette_probe.free_sprites = bn::sprites::available_items_count();
}

void hero_avatar::_update_wren(const hero_motor& motor, int max_charges, bool flash, bool blink,
                               int attack_tick, int fx, int fy, int stage)
{
    ++_tick;
    const auto& body=bn::sprite_items::hero_wren;
    const bn::fixed_point& pos=motor.pos();
    bool rear=fy<0;
    int frame=(rear?14:0)+(_tick/24)%2,state=0,lift=0;
    if(motor.speed()>bn::fixed(0.15))
    {
        if(_has_last_pos)
        {
            bn::fixed_point delta=pos-_last_pos;
            if(bn::abs(delta.x())<8 && bn::abs(delta.y())<8)
                _anim+=bn::fixed(bn::sqrt((delta.x()*delta.x()+delta.y()*delta.y())*256))/16 /
                    direction_scale(fx,fy,tuning().screen_even_pct);
        }
        int pose=(_anim/gait::distance_per_pose).integer()%6;
        frame=(rear?8:fx==0?16:2)+pose;
        state=1;
        gait_probe.pose=pose;
        gait_probe.view=rear?2:fx==0?1:0;
    }
    else _anim=0;
    if(attack_tick>=0)
    {
        bool fan=stage==4;
        int pose=fan?combat_art::pose_at(attack_tick,wren_art::fan_ticks):combat_art::pose_at(attack_tick,wren_art::single_ticks);
        frame=(fan?42:30)+(rear?6:0)+pose;
        lift=fan?wren_art::jump[bn::min(attack_tick,15)]:0;
        state=fan?3:2;
    }
    if(motor.dashing()) { frame=rear?9:29; lift=0; state=7; }
    if(_forced_frame>=0) { frame=_forced_frame==0?0:24+bn::clamp(_forced_frame-combat_art::death_start,0,3);lift=0;state=5; }
    if(_fall_tick>=0) {frame=_fall_tick<8?22:23;lift=-bn::min(36,_fall_tick*_fall_tick/16);state=6;}
    if(flash && state<2) frame=28;
    _sprite.set_tiles(body.tiles_item(),frame);
    _sprite.set_palette(flash?_ghost_palette:body.palette_item().create_palette());
    _sprite.set_horizontal_flip(fx<0);
    _sprite.set_position(snap(project(pos,hero_lift+lift)));
    _sprite.set_z_order(depth_z(pos));
    _sprite.set_visible(!blink && (_fall_tick<0 || _fall_tick<20));
    _shadow.set_position(snap(project(pos)));
    _shadow.set_visible(_fall_tick<0);
    _shown_frame=frame;_last_pos=pos;_has_last_pos=true;
    _spin_sprite.reset();
    _fx.update();_update_pips(motor.charges(),max_charges);
    gait_probe.lift=0;gait_probe.frame=frame;gait_probe.sprite_y=_sprite.y().round_integer();
    gait_probe.ground_y=project(pos).y().round_integer();
    wren_art::probe.variant=_variant;wren_art::probe.frame=frame;wren_art::probe.state=state;wren_art::probe.lift=lift;
    palette_probe.used_colors=bn::sprite_palettes::used_colors_count();
    palette_probe.peak_colors=bn::max(palette_probe.peak_colors,palette_probe.used_colors);
    palette_probe.free_tiles=bn::sprite_tiles::available_tiles_count();
    palette_probe.min_free_tiles=bn::min(palette_probe.min_free_tiles,palette_probe.free_tiles);
    palette_probe.free_sprites=bn::sprites::available_items_count();
}

void hero_avatar::_update_tor(const hero_motor& motor,int max_charges,bool flash,bool blink,
                              int attack_tick,int fx,int fy,int stage)
{
    ++_tick;const auto& body=bn::sprite_items::hero_tor;const auto& pos=motor.pos();
    bool rear=fy<0;int frame=(rear?2:0)+(_tick/24)%2,state=0,lift=0;
    if(motor.speed()>bn::fixed(.15))
    {
        if(_has_last_pos)
        {
            bn::fixed_point delta=pos-_last_pos;
            if(bn::abs(delta.x())<8 && bn::abs(delta.y())<8)
                _anim+=bn::fixed(bn::sqrt((delta.x()*delta.x()+delta.y()*delta.y())*256))/16/
                    direction_scale(fx,fy,tuning().screen_even_pct);
        }
        int pose=(_anim/gait::distance_per_pose).integer()%6;
        frame=(rear?10:fx==0?16:4)+pose;state=1;
        gait_probe.pose=pose;gait_probe.view=rear?2:fx==0?1:0;
    }
    else _anim=0;
    if(attack_tick>=0)
    {
        if(stage==4 || stage==tor_art::late_stage)
        {
            int age=attack_tick-(stage==tor_art::late_stage?5:0);
            frame=age<0?(rear?68:50)+(attack_tick<2?2:3):
                (rear?88:80)+combat_art::pose_at(age,tor_art::spin_ticks);
            state=3;
        }
        else
        {
            int pose=stage==tor_art::launch_stage?combat_art::pose_at(attack_tick,tor_art::release_ticks):
                stage==3?combat_art::pose_at(attack_tick,tor_art::swipe3_ticks):
                stage==2?combat_art::pose_at(attack_tick,tor_art::swipe2_ticks):
                         combat_art::pose_at(attack_tick,tor_art::swipe1_ticks);
            int base=stage==tor_art::launch_stage?(rear?68:50):stage==3?(rear?74:44):
                     stage==2?(rear?62:38):(rear?56:32);
            frame=base+pose;state=2;
        }
    }
    if(motor.dashing()) {frame=rear?11:23;state=7;}
    if(_forced_frame>=0) {frame=_forced_frame==0?0:26+bn::clamp(_forced_frame-combat_art::death_start,0,3);state=5;}
    if(_fall_tick>=0) {frame=_fall_tick<8?24:25;lift=-bn::min(36,_fall_tick*_fall_tick/16);state=6;}
    if(flash && state<2)frame=22;
    if(frame!=_tor_shown)
    {
        bn::memory::copy(body.tiles_item().tiles_ref()[frame*64],64,tor_body_buffer[0]);
        bn::sprite_tiles_ptr tiles=_sprite.tiles();tiles.reload_tiles_ref();_tor_shown=frame;
    }
    _sprite.set_palette(flash?_ghost_palette:body.palette_item().create_palette());
    _sprite.set_horizontal_flip(fx<0);_sprite.set_position(snap(project(pos,21+lift)));
    _sprite.set_z_order(depth_z(pos));_sprite.set_visible(!blink && (_fall_tick<0 || _fall_tick<20));
    _shadow.set_position(snap(project(pos)));_shadow.set_visible(_fall_tick<0);
    if(motor.dash_started())_fx.spawn(fx_kind::dash_dust,pos,fx<0,2);
    if(motor.dash_ended())_fx.spawn(fx_kind::step_dust,pos,fx<0,2);
    _shown_frame=frame;_last_pos=pos;_has_last_pos=true;_spin_sprite.reset();
    _fx.update();_update_pips(motor.charges(),max_charges);
    gait_probe.lift=0;gait_probe.frame=frame;gait_probe.sprite_y=_sprite.y().round_integer();
    gait_probe.ground_y=project(pos).y().round_integer();
    tor_art::probe.variant=_variant;tor_art::probe.frame=frame;tor_art::probe.state=state;
    tor_art::probe.body_tile_id=_sprite.tiles().id();
    palette_probe.used_colors=bn::sprite_palettes::used_colors_count();
    palette_probe.peak_colors=bn::max(palette_probe.peak_colors,palette_probe.used_colors);
    palette_probe.free_tiles=bn::sprite_tiles::available_tiles_count();
    palette_probe.min_free_tiles=bn::min(palette_probe.min_free_tiles,palette_probe.free_tiles);
    palette_probe.free_sprites=bn::sprites::available_items_count();
}

void hero_avatar::update(const hero_motor& motor, int max_charges, bool flash, bool blink,
                         int attack_tick, int attack_face_x, int attack_face_y,
                         int throw_tick, int throw_face_x, int throw_face_y, int spin_tick,
                         int swing_stage, int slash_level)
{
    sai_art::probe.variant = _variant;
    if(_variant==tor_art::variant)
    {
        int fx=attack_tick>=0?attack_face_x:motor.face_x();int fy=attack_tick>=0?attack_face_y:motor.face_y();
        _update_tor(motor,max_charges,flash,blink,attack_tick,fx,fy,swing_stage);return;
    }
    if(_variant==wren_art::variant)
    {
        int fx=attack_tick>=0?attack_face_x:motor.face_x();
        int fy=attack_tick>=0?attack_face_y:motor.face_y();
        _update_wren(motor,max_charges,flash,blink,attack_tick,fx,fy,swing_stage);
        return;
    }
    if(_variant == sai_art::variant || _variant == rose_art::variant)
    {
        int fx = throw_tick >= 0 ? throw_face_x : attack_tick >= 0 || spin_tick >= 0 ? attack_face_x : motor.face_x();
        int fy = throw_tick >= 0 ? throw_face_y : attack_tick >= 0 || spin_tick >= 0 ? attack_face_y : motor.face_y();
        _update_sai(motor, max_charges, flash, blink, attack_tick, fx, fy, throw_tick,
                    spin_tick, swing_stage, slash_level);
        return;
    }
    ++_tick;
    const bn::fixed_point& pos = motor.pos();
    int fx = motor.dashing() ? motor.dash_x() : motor.face_x();
    int fy = motor.dashing() ? motor.dash_y() : motor.face_y();
    if((attack_tick >= 0 || spin_tick >= 0) && ! motor.dashing())
    {
        fx = attack_face_x;
        fy = attack_face_y;
    }
    if(throw_tick >= 0 && ! motor.dashing())
    {
        fx = throw_face_x;
        fy = throw_face_y;
    }
    int attack_base = combat_art::facing_attack_start(fx, fy);
    // The directional ready pose also makes the idle-to-attack transition read.
    int frame = attack_base == combat_art::attack_start ?
            combat_art::idle_start + combat_art::pose_at(_tick % 48, combat_art::idle_ticks) : attack_base;

    if(motor.dashing())
    {
        frame = combat_art::dash_start;
    }
    else if(attack_tick >= 0)
    {
        frame = attack_base + combat_art::pose_at(combat_art::body_tick(attack_tick),
                                                              combat_art::attack_ticks);
    }
    else if(motor.speed() > bn::fixed(0.15))
    {
        // Screen-even movement boosts vertical floor speed by 40% at default
        // tuning. That compensation must not accelerate the footfall cadence.
        // Use resolved travel so walls and camp obstacles stop the feet too.
        bn::fixed stride = 0;
        if(_has_last_pos)
        {
            bn::fixed_point delta = pos - _last_pos;
            if(bn::abs(delta.x()) < 8 && bn::abs(delta.y()) < 8)
            {
                bn::fixed len2 = delta.x()*delta.x() + delta.y()*delta.y();
                stride = bn::fixed(bn::sqrt(len2 * 256)) / 16;
                stride /= direction_scale(motor.face_x(), motor.face_y(), tuning().screen_even_pct);
            }
        }
        if(stride > bn::fixed(0.15))
        {
            _anim += stride;
            frame = combat_art::run_start + (_anim / gait::distance_per_pose).integer() % combat_art::run_count;
        }
        else _anim = 0;
    }
    else
    {
        _anim = 0;
    }

    if(flash)
    {
        frame = combat_art::facing_flash_frame(fx, fy);
    }

    if(_forced_frame >= 0)
    {
        frame = _forced_frame;
    }

    if(_fall_tick >= 0)
    {
        frame = fall_art::frame_at(_fall_tick, fx, fy);
    }

    // Dash start: squash and stretch, dust kicked out behind, and sparks when
    // a second dash chains off the first.
    if(_forced_frame < 0 && _fall_tick < 0 && motor.dash_started())
    {
        _squash = 7;
        _squash_wide = fx != 0;
        const dpad_dir& d = dpad(fx, fy);
        _fx.spawn(fx_kind::dash_dust, bn::fixed_point(pos.x() - d.wx * 6, pos.y() - d.wy * 6), fx < 0, 3);

        if(motor.chained())
        {
            _fx.spawn(fx_kind::sparks, pos, fx < 0, 2);
        }
    }
    else if(_forced_frame < 0 && _fall_tick < 0 && motor.dash_ended())
    {
        // Landing: a short squash the other way and a puff at the feet.
        _squash = 4;
        _squash_wide = fx == 0;
        _fx.spawn(fx_kind::step_dust, pos, false, 3);
    }
    else if(_forced_frame < 0 && _fall_tick < 0 && (motor.skidded() || motor.started_running()))
    {
        const dpad_dir& d = dpad(motor.face_x(), motor.face_y());
        _fx.spawn(fx_kind::step_dust, bn::fixed_point(pos.x() - d.wx * 4, pos.y() - d.wy * 4),
                  motor.face_x() < 0, motor.skidded() ? 3 : 2);
    }

    bool throwing = throw_tick >= 0 && ! motor.dashing() && ! flash && _forced_frame < 0 && _fall_tick < 0;
    if(throwing)
    {
        frame = throw_art::facing_start(fx, fy) + combat_art::pose_at(throw_tick, throw_art::ticks);
    }
    bool running = frame >= combat_art::run_start && frame < combat_art::run_start + combat_art::run_count &&
                   _fall_tick < 0 && ! throwing && spin_tick < 0 && ! motor.dashing();
    int run_pose = running ? frame - combat_art::run_start : -1;
    int run_view = running && fx == 0 ? (fy < 0 ? 2 : 1) : 0;
    int body_frame = run_view ? (run_view - 1) * vertical_run::count + run_pose : frame;
    int gait_lift = run_view ? vertical_run::lifts[body_frame] : running ? gait::run_lift[run_pose] : 0;
    _shown_frame = body_frame;
    const bn::sprite_item& body = _fall_tick >= 0 ? bn::sprite_items::hero_fall :
                                 throwing ? bn::sprite_items::hero_throw :
                                 run_view ? bn::sprite_items::hero_run_vertical : bn::sprite_items::hero_ash;
    show_frame(_sprite, body, body_frame);
    _sprite.set_horizontal_flip(fx < 0);
    _sprite.set_position(snap(project(pos, hero_lift + gait_lift)));
    gait_probe.pose = run_pose;
    gait_probe.lift = gait_lift;
    gait_probe.sprite_y = _sprite.y().round_integer();
    gait_probe.ground_y = project(pos).y().round_integer();
    gait_probe.view = run_view;
    gait_probe.frame = body_frame;
    _sprite.set_z_order(depth_z(pos));
    _sprite.set_visible(! blink);
    _shadow.set_position(snap(project(pos)));
    _last_pos = pos;
    _has_last_pos = true;

    if(_squash > 0)
    {
        bn::fixed a = bn::fixed(_squash) * bn::fixed(0.035);
        bn::fixed stretch = 1 + a;
        bn::fixed squash = 1 - a * bn::fixed(0.6);

        if(_squash_wide)
        {
            _sprite.set_scale(stretch, squash);
        }
        else
        {
            _sprite.set_scale(squash, stretch);
        }

        if(--_squash == 0)
        {
            _sprite.remove_affine_mat();
        }
    }

    if(_fall_tick >= 0)
    {
        // Native-size poses contain the accelerating drop and rim occlusion.
        _sprite.remove_affine_mat();
        _sprite.set_visible(_fall_tick < fall_art::visible_ticks);
        _shadow.set_visible(false);
    }

    fall_anim_probe.tick = _fall_tick;
    fall_anim_probe.view = fall_art::view_at(fx, fy);
    fall_anim_probe.pose = _fall_tick >= 0 ? bn::min(_fall_tick / 4, 5) : 0;
    fall_anim_probe.frame = frame;
    fall_anim_probe.visible = _sprite.visible();
    fall_anim_probe.shadow = _shadow.visible();

    // Afterimages: a silhouette every other dash frame (spaced so each reads
    // as its own pose, not a smear), cooling from white-hot to ember.
    if(motor.dash_started())
    {
        _dash_tick = 0;
    }

    if(_forced_frame < 0 && _fall_tick < 0 && motor.dashing() && _dash_tick++ % 2 == 0)
    {
        if(_ghosts.full())
        {
            _ghosts.erase(_ghosts.begin());
        }

        bn::sprite_ptr g = bn::sprite_items::hero_ash.create_sprite(snap(project(pos, hero_lift)), frame);
        g.set_palette(_ghost_palette);
        g.set_horizontal_flip(fx < 0);
        g.set_blending_enabled(true);
        g.set_camera(_camera);
        g.set_z_order(depth_z(pos) + 1);
        _ghosts.push_back(ghost{ bn::move(g), ghost_life });
    }

    for(auto it = _ghosts.begin(); it != _ghosts.end();)
    {
        if(--it->life <= 0)
        {
            it = _ghosts.erase(it);
        }
        else
        {
            it->sprite.set_visible(it->life > 3 || it->life % 2);
            ++it;
        }
    }

    if(spin_tick >= 0 && _forced_frame < 0 && _fall_tick < 0 && ! motor.dashing())
    {
        int pose = combat_art::pose_at(spin_tick, combo_art::ticks);
        if(! _spin_sprite)
        {
            _spin_sprite = bn::sprite_items::hero_cyclone.create_sprite_optional(0, 0, pose);
            if(_spin_sprite) _spin_sprite->set_camera(_camera);
        }
        if(_spin_sprite)
        {
            bn::sprite_tiles_ptr tiles = _spin_sprite->tiles();
            tiles.set_tiles_ref(bn::sprite_items::hero_cyclone.tiles_item(), pose);
            _spin_sprite->set_position(snap(project(pos, 23 + combo_art::lift[spin_tick])));
            _spin_sprite->set_horizontal_flip(attack_face_x < 0);
            _spin_sprite->set_z_order(depth_z(pos));
            _spin_sprite->set_visible(! blink);
            _sprite.set_visible(false);
            _shown_frame = pose;
        }
    }
    else _spin_sprite.reset();

    _fx.update();
    _update_pips(motor.charges(), max_charges);

    int used = bn::sprite_palettes::used_colors_count();
    palette_probe.used_colors = used;
    palette_probe.peak_colors = bn::max(palette_probe.peak_colors, used);
    int free_tiles = bn::sprite_tiles::available_tiles_count();
    palette_probe.free_tiles = free_tiles;
    palette_probe.min_free_tiles = bn::min(palette_probe.min_free_tiles, free_tiles);
    palette_probe.free_sprites = bn::sprites::available_items_count();
}

}
