#include "dof_fx.h"
#include "dof_pace.h"
#include "dof_sprite_guard.h"

#include "bn_sprite_item.h"
#include "bn_math.h"
#include "bn_sprite_tiles_item.h"

#include "bn_sprite_items_fx_burst.h"
#include "bn_sprite_items_fx_dash_dust.h"
#include "bn_sprite_items_fx_step_dust.h"
#include "bn_sprite_items_fx_sparks.h"

#include "dof_iso.h"

namespace dof
{

namespace
{
    struct fx_info
    {
        const bn::sprite_item* item;
        int lift;     // sprite centre above the ground point: base row - height / 2
        int z_bias;   // negative draws in front of things at the same depth
    };

    fx_info info(fx_kind kind)
    {
        switch(kind)
        {
        case fx_kind::burst:
            return { &bn::sprite_items::fx_burst, 24, -1 };

        case fx_kind::dash_dust:
            return { &bn::sprite_items::fx_dash_dust, 14, 2 };

        case fx_kind::step_dust:
            return { &bn::sprite_items::fx_step_dust, 7, 2 };

        default:
            return { &bn::sprite_items::fx_sparks, 12, -1 };
        }
    }
}

fx_layer::fx_layer(const bn::camera_ptr& camera) :
    _camera(camera)
{
}

void fx_layer::spawn(fx_kind kind, const bn::fixed_point& world, bool flip, int ticks)
{
    if(! pace::allows(kind))
    {
        return;     // a crowded fight: keep it moving instead
    }

    if(_effects.full())
    {
        _effects.erase(_effects.begin());
    }

    fx_info i = info(kind);
    bn::fixed_point p = project(world, i.lift);
    bn::optional<bn::sprite_ptr> made = create_decor(*i.item, bn::fixed_point(p.x().round_integer(), p.y().round_integer()));
    if(! made)
    {
        return;     // no palette to spare: skip the effect rather than stop the game
    }
    bn::sprite_ptr sprite = bn::move(*made);
    sprite.set_camera(_camera);
    sprite.set_horizontal_flip(flip);
    sprite.set_z_order(depth_z(world) + i.z_bias);
    int frames = i.item->tiles_item().graphics_count();
    _effects.push_back(effect{ bn::move(sprite), i.item, 0, frames, bn::max(ticks, 1), bn::max(ticks, 1) });
}

void fx_layer::update()
{
    for(auto it = _effects.begin(); it != _effects.end();)
    {
        if(--it->timer > 0)
        {
            ++it;
            continue;
        }

        if(++it->frame >= it->frames)
        {
            it = _effects.erase(it);
            continue;
        }

        it->timer = it->ticks;
        set_frame(it->sprite, *it->item, it->frame);
        ++it;
    }
}

}
