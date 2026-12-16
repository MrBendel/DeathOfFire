#include "dof_avatar.h"

#include "bn_blending.h"
#include "bn_utility.h"
#include "bn_sprite_palette_item.h"

#include "bn_sprite_items_hero_ash.h"
#include "bn_sprite_items_hero_throw.h"
#include "dof_throw_art.h"
#include "bn_sprite_items_shadow.h"
#include "bn_sprite_items_pip.h"

#include "dof_iso.h"

namespace dof
{

namespace
{
    // Dash afterimages are flat silhouettes in three heats: they read as a
    // clean streak whatever the hero's own palette is, and cool as they fade.
    constexpr bn::color silhouette(int r, int g, int b, int index)
    {
        return index == 0 ? bn::color(31, 0, 31) : bn::color(r, g, b);
    }

    constexpr bn::color ghost_hot_colors[16] = {
        silhouette(0, 0, 0, 0), silhouette(31, 29, 18, 1), silhouette(31, 29, 18, 2), silhouette(31, 29, 18, 3),
        silhouette(31, 29, 18, 4), silhouette(31, 29, 18, 5), silhouette(31, 29, 18, 6), silhouette(31, 29, 18, 7),
        silhouette(31, 29, 18, 8), silhouette(31, 29, 18, 9), silhouette(31, 29, 18, 10), silhouette(31, 29, 18, 11),
        silhouette(31, 29, 18, 12), silhouette(31, 29, 18, 13), silhouette(31, 29, 18, 14), silhouette(31, 29, 18, 15),
    };

    constexpr bn::color ghost_warm_colors[16] = {
        silhouette(0, 0, 0, 0), silhouette(31, 17, 4, 1), silhouette(31, 17, 4, 2), silhouette(31, 17, 4, 3),
        silhouette(31, 17, 4, 4), silhouette(31, 17, 4, 5), silhouette(31, 17, 4, 6), silhouette(31, 17, 4, 7),
        silhouette(31, 17, 4, 8), silhouette(31, 17, 4, 9), silhouette(31, 17, 4, 10), silhouette(31, 17, 4, 11),
        silhouette(31, 17, 4, 12), silhouette(31, 17, 4, 13), silhouette(31, 17, 4, 14), silhouette(31, 17, 4, 15),
    };

    constexpr bn::color ghost_dim_colors[16] = {
        silhouette(0, 0, 0, 0), silhouette(19, 5, 2, 1), silhouette(19, 5, 2, 2), silhouette(19, 5, 2, 3),
        silhouette(19, 5, 2, 4), silhouette(19, 5, 2, 5), silhouette(19, 5, 2, 6), silhouette(19, 5, 2, 7),
        silhouette(19, 5, 2, 8), silhouette(19, 5, 2, 9), silhouette(19, 5, 2, 10), silhouette(19, 5, 2, 11),
        silhouette(19, 5, 2, 12), silhouette(19, 5, 2, 13), silhouette(19, 5, 2, 14), silhouette(19, 5, 2, 15),
    };

    // Whole pixels only: a sprite and the floor rounding differently makes the
    // hero shimmer against the ground while moving.
    bn::fixed_point snap(const bn::fixed_point& p)
    {
        return bn::fixed_point(p.x().round_integer(), p.y().round_integer());
    }

    constexpr int ghost_life = 9;

}

hero_avatar::hero_avatar(const bn::camera_ptr& camera) :
    _camera(camera),
    _sprite(bn::sprite_items::hero_ash.create_sprite(0, 0)),
    _shadow(bn::sprite_items::shadow.create_sprite(0, 0)),
    _ghost_hot(bn::sprite_palette_item(ghost_hot_colors, bn::bpp_mode::BPP_4).create_palette()),
    _ghost_warm(bn::sprite_palette_item(ghost_warm_colors, bn::bpp_mode::BPP_4).create_palette()),
    _ghost_dim(bn::sprite_palette_item(ghost_dim_colors, bn::bpp_mode::BPP_4).create_palette()),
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
        // The ground gives way: a flare where the hero went in.
        _squash = 0;
        _fx.spawn(fx_kind::sparks, _last_pos, false, 2);
    }
    else if(tick < 0 && _fall_tick >= 0)
    {
        _sprite.remove_affine_mat();
        _sprite.set_visible(true);
        _shadow.set_visible(true);
    }

    _fall_tick = tick;
}

void hero_avatar::clear_effects()
{
    _ghosts.clear();
    _fx.clear();
    _squash = 0;
    _forced_frame = -1;
    _anim = 0;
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

void hero_avatar::update(const hero_motor& motor, int max_charges, bool flash, bool blink,
                         int attack_tick, int attack_face_x, int attack_face_y,
                         int throw_tick, int throw_face_x, int throw_face_y)
{
    ++_tick;
    const bn::fixed_point& pos = motor.pos();
    int fx = motor.dashing() ? motor.dash_x() : motor.face_x();
    int fy = motor.dashing() ? motor.dash_y() : motor.face_y();
    if(attack_tick >= 0 && ! motor.dashing())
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
        // Step the walk cycle by distance travelled, so feet match the ground.
        _anim += motor.speed();
        frame = combat_art::run_start + (_anim / 4).integer() % combat_art::run_count;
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
        // A white flash as the ground gives way, then the flailing dash pose.
        frame = _fall_tick < 4 ? combat_art::facing_flash_frame(fx, fy) : combat_art::dash_start;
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

    bool throwing = throw_tick >= 0 && ! motor.dashing() && ! flash && _forced_frame < 0;
    if(throwing)
    {
        frame = throw_art::facing_start(fx, fy) + combat_art::pose_at(throw_tick, throw_art::ticks);
    }
    _shown_frame = frame;
    _sprite.set_tiles(throwing ? bn::sprite_items::hero_throw.tiles_item() : bn::sprite_items::hero_ash.tiles_item(), frame);
    _sprite.set_horizontal_flip(fx < 0);
    _sprite.set_position(snap(project(pos, hero_lift)));
    _sprite.set_z_order(depth_z(pos));
    _sprite.set_visible(! blink);
    _shadow.set_position(snap(project(pos)));
    _last_pos = pos;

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
        // Shrink and sink, speeding up, with a flicker as the hero vanishes.
        bn::fixed t = bn::fixed(_fall_tick) / fall_frames;
        _sprite.set_scale(bn::max(1 - t * bn::fixed(0.85), bn::fixed(0.15)));
        _sprite.set_position(snap(project(pos, hero_lift)) + bn::fixed_point(0, t * t * 14));
        _sprite.set_visible(_fall_tick < fall_frames - 8 || _fall_tick % 2 == 0);
        _shadow.set_visible(false);

        if(_fall_tick == fall_frames - 6)
        {
            _fx.spawn(fx_kind::burst, pos, false, 2);
        }
    }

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
        g.set_palette(_ghost_hot);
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
            if(it->life == ghost_life - 2)
            {
                it->sprite.set_palette(_ghost_warm);
            }
            else if(it->life == ghost_life / 2)
            {
                it->sprite.set_palette(_ghost_dim);
            }

            it->sprite.set_visible(it->life > 3 || it->life % 2);
            ++it;
        }
    }

    _fx.update();
    _update_pips(motor.charges(), max_charges);
}

}
