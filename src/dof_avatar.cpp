#include "dof_avatar.h"

#include "bn_blending.h"
#include "bn_utility.h"
#include "bn_sprite_palette_item.h"

#include "bn_sprite_items_hero.h"
#include "bn_sprite_items_shadow.h"
#include "bn_sprite_items_dust.h"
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
    constexpr int puff_life = 12;

    // Hero sheet direction index for a facing (screen d-pad direction).
    int direction_index(int fx, int fy)
    {
        int ax = fx < 0 ? -fx : fx;
        return fy > 0 ? (ax ? 1 : 0) : fy < 0 ? (ax ? 3 : 4) : 2;
    }
}

hero_avatar::hero_avatar(const bn::camera_ptr& camera) :
    _camera(camera),
    _sprite(bn::sprite_items::hero.create_sprite(0, 0)),
    _shadow(bn::sprite_items::shadow.create_sprite(0, 0)),
    _ghost_hot(bn::sprite_palette_item(ghost_hot_colors, bn::bpp_mode::BPP_4).create_palette()),
    _ghost_warm(bn::sprite_palette_item(ghost_warm_colors, bn::bpp_mode::BPP_4).create_palette()),
    _ghost_dim(bn::sprite_palette_item(ghost_dim_colors, bn::bpp_mode::BPP_4).create_palette())
{
    _sprite.set_camera(_camera);
    _shadow.set_camera(_camera);
    _shadow.set_z_order(1000);
    bn::blending::set_transparency_alpha(0.55);
}

void hero_avatar::clear_effects()
{
    _ghosts.clear();
    _puffs.clear();
    _squash = 0;
    _sprite.remove_affine_mat();
}

void hero_avatar::_spawn_puff(const bn::fixed_point& world, int lift, int first_frame)
{
    if(_puffs.full())
    {
        _puffs.erase(_puffs.begin());
    }

    _puffs.push_back(puff{ bn::sprite_items::dust.create_sprite(snap(project(world, lift))), puff_life - first_frame * 3 });
    puff& p = _puffs.back();
    p.sprite.set_camera(_camera);
    p.sprite.set_z_order(depth_z(world) + 2);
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

void hero_avatar::update(const hero_motor& motor, int max_charges, bool flash, bool blink)
{
    ++_tick;
    const bn::fixed_point& pos = motor.pos();
    int fx = motor.dashing() ? motor.dash_x() : motor.face_x();
    int fy = motor.dashing() ? motor.dash_y() : motor.face_y();
    int dir = direction_index(fx, fy);
    int frame = dir * 5;

    if(motor.dashing())
    {
        frame = dash_frame + dir;
    }
    else if(motor.speed() > bn::fixed(0.15))
    {
        // Step the walk cycle by distance travelled, so feet match the ground.
        _anim += motor.speed();
        frame += 1 + (_anim / 6).integer() % 4;
    }
    else
    {
        _anim = 0;
    }

    if(flash)
    {
        frame = flash_frame;
    }

    if(_forced_frame >= 0)
    {
        frame = _forced_frame;
    }

    // Dash start: squash and stretch, a dust puff and the first afterimage.
    if(motor.dash_started())
    {
        _squash = 7;
        _squash_wide = fx != 0;
        const dpad_dir& d = dpad(fx, fy);
        _spawn_puff(bn::fixed_point(pos.x() - d.wx * 3, pos.y() - d.wy * 3), 4);
    }
    else if(motor.dash_ended())
    {
        // Landing: a short squash the other way and a puff at the feet.
        _squash = 4;
        _squash_wide = fx == 0;
        _spawn_puff(pos, 3, 1);
    }
    else if(motor.skidded() || motor.started_running())
    {
        const dpad_dir& d = dpad(motor.face_x(), motor.face_y());
        _spawn_puff(bn::fixed_point(pos.x() - d.wx * 4, pos.y() - d.wy * 4), 3, motor.skidded() ? 0 : 1);
    }

    _sprite.set_tiles(bn::sprite_items::hero.tiles_item(), frame);
    _sprite.set_horizontal_flip(_forced_frame < 0 && fx < 0);
    _sprite.set_position(snap(project(pos, hero_lift)));
    _sprite.set_z_order(depth_z(pos));
    _sprite.set_visible(! blink);
    _shadow.set_position(snap(project(pos)));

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

    // Afterimages: a silhouette every other dash frame (spaced so each reads
    // as its own pose, not a smear), cooling from white-hot to ember.
    if(motor.dash_started())
    {
        _dash_tick = 0;
    }

    if(motor.dashing() && _dash_tick++ % 2 == 0)
    {
        if(_ghosts.full())
        {
            _ghosts.erase(_ghosts.begin());
        }

        bn::sprite_ptr g = bn::sprite_items::hero.create_sprite(snap(project(pos, hero_lift)), frame);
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

    for(auto it = _puffs.begin(); it != _puffs.end();)
    {
        if(--it->life <= 0)
        {
            it = _puffs.erase(it);
        }
        else
        {
            it->sprite.set_tiles(bn::sprite_items::dust.tiles_item(), (puff_life - 1 - it->life) / 3);
            ++it;
        }
    }

    _update_pips(motor.charges(), max_charges);
}

}
