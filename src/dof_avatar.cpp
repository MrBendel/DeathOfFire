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
    // The hero's palette recoloured as a glowing ember, for dash afterimages.
    constexpr bn::color ghost_colors[16] = {
        bn::color(31, 0, 31), bn::color(18, 3, 0), bn::color(26, 8, 1), bn::color(29, 12, 2),
        bn::color(31, 16, 3), bn::color(30, 14, 3), bn::color(31, 20, 6), bn::color(28, 10, 1),
        bn::color(31, 17, 4), bn::color(31, 24, 8), bn::color(31, 30, 18), bn::color(31, 25, 12),
        bn::color(29, 15, 4), bn::color(31, 24, 10), bn::color(25, 9, 1), bn::color(21, 6, 0),
    };

    constexpr int ghost_life = 12;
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
    _ghost_palette(bn::sprite_palette_item(ghost_colors, bn::bpp_mode::BPP_4).create_palette())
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

void hero_avatar::_spawn_puff(const bn::fixed_point& world, int lift)
{
    if(_puffs.full())
    {
        _puffs.erase(_puffs.begin());
    }

    _puffs.push_back(puff{ bn::sprite_items::dust.create_sprite(project(world, lift)), puff_life });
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

    _sprite.set_tiles(bn::sprite_items::hero.tiles_item(), frame);
    _sprite.set_horizontal_flip(_forced_frame < 0 && fx < 0);
    _sprite.set_position(project(pos, hero_lift));
    _sprite.set_z_order(depth_z(pos));
    _sprite.set_visible(! blink);
    _shadow.set_position(project(pos));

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

    // Afterimages: a fading ember copy every other frame of a dash.
    if(motor.dashing() && _tick % 2 == 0)
    {
        if(_ghosts.full())
        {
            _ghosts.erase(_ghosts.begin());
        }

        bn::sprite_ptr g = bn::sprite_items::hero.create_sprite(project(pos, hero_lift), frame);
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
            it->sprite.set_visible(it->life > 5 || it->life % 2);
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
