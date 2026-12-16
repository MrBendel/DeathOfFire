#ifndef DOF_SPRITE_GUARD_H
#define DOF_SPRITE_GUARD_H

// Guards against running out of sprite palettes (the GBA has 16 of 16 colours;
// running out stops the game with "BPP4 palette create failed").
//
// Decorative sprites (effects, leaves, motes) go through create_decor(): when
// their palette isn't already loaded they only take a new one if that leaves
// decor_reserve_palettes free, so gameplay sprites (enemies, pickups) always
// have room. When there's no room the decoration is skipped, never a crash.

#include "bn_optional.h"
#include "bn_sprite_item.h"
#include "bn_sprite_palette_ptr.h"
#include "bn_sprite_palettes.h"
#include "bn_sprite_ptr.h"

namespace dof
{
    // Sprite palette use, read by the play harness (scripts/playbot.mjs).
    struct palette_probe_t
    {
        int used_colors = 0;    // 16 per palette: 256 is full
        int peak_colors = 0;
        int decor_skipped = 0;  // decorations left out for lack of a palette
    };

    extern palette_probe_t palette_probe;

    constexpr int decor_reserve_palettes = 2;

    [[nodiscard]] inline bool decor_fits(const bn::sprite_item& item)
    {
        if(bn::sprite_palette_ptr::find(item.palette_item()))
        {
            return true;
        }

        return bn::sprite_palettes::available_colors_count() >= 16 * (decor_reserve_palettes + 1);
    }

    [[nodiscard]] inline bn::optional<bn::sprite_ptr> create_decor(
            const bn::sprite_item& item, const bn::fixed_point& position, int frame = 0)
    {
        bn::optional<bn::sprite_ptr> sprite;

        if(decor_fits(item))
        {
            sprite = item.create_sprite_optional(position, frame);
        }

        if(! sprite)
        {
            ++palette_probe.decor_skipped;
        }

        return sprite;
    }
}

#endif
