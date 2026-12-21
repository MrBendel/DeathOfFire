#ifndef DOF_CARD_ANIMATION_H
#define DOF_CARD_ANIMATION_H

#include "bn_sprite_ptr.h"
#include "bn_sprite_tiles_ptr.h"
#include "bn_sprite_tiles_item.h"

namespace dof
{
    // Same-tier cards animate in sync and share resident frames. A frame change
    // reuses the existing tile block when its destination is not already loaded.
    inline void set_card_frame(bn::sprite_ptr& sprite, const bn::sprite_tiles_item& item, int frame)
    {
        if(auto resident = bn::sprite_tiles_ptr::find(item, frame)) sprite.set_tiles(*resident);
        else
        {
            bn::sprite_tiles_ptr tiles = sprite.tiles();
            tiles.set_tiles_ref(item, frame);
        }
    }
}
#endif
