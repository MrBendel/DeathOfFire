#ifndef DOF_SPRITE_GUARD_H
#define DOF_SPRITE_GUARD_H

// Guards against running out of sprite palettes (the GBA has 16 of 16 colours;
// running out stops the game with "BPP4 palette create failed") and sprite
// tile memory (1024 tiles; running out stops it with "Sprite tiles allocate
// failed").
//
// Decorative sprites (effects, leaves, motes) go through create_decor() or
// check fx_fits() first: when their palette isn't already loaded they only
// take a new one if that leaves decor_reserve_palettes free, and they only
// take tiles if that leaves decor_reserve_tiles free, so gameplay sprites
// (enemies, pickups) always have room. When there's no room the decoration is
// skipped, never a crash.

#include "bn_optional.h"
#include "bn_sprite_item.h"
#include "bn_sprite_palette_ptr.h"
#include "bn_sprite_palettes.h"
#include "bn_sprite_ptr.h"
#include "bn_sprite_shape_size.h"
#include "bn_sprite_tiles.h"
#include "bn_sprite_tiles_ptr.h"
#include "bn_sprites.h"

namespace dof
{
    // Sprite palette use, read by the play harness (scripts/playbot.mjs).
    struct palette_probe_t
    {
        int used_colors = 0;    // 16 per palette: 256 is full
        int peak_colors = 0;
        int decor_skipped = 0;  // decorations left out for lack of a palette
        int free_tiles = 1024;  // sprite tiles free this frame (of 1024)
        int min_free_tiles = 1024;
        int free_sprites = 128;
        int frames_held = 0;    // animation frames kept for lack of tiles
    };

    extern palette_probe_t palette_probe;

    constexpr int decor_reserve_palettes = 2;
    constexpr int decor_reserve_tiles = 96;     // about six enemies with shadows
    constexpr int decor_reserve_sprites = 20;   // of 128: a wave of foes, or a hurler's stones

    [[nodiscard]] inline bool decor_fits(const bn::sprite_item& item)
    {
        if(bn::sprite_palette_ptr::find(item.palette_item()))
        {
            return true;
        }

        return bn::sprite_palettes::available_colors_count() >= 16 * (decor_reserve_palettes + 1);
    }

    // Tiles a new sprite of this frame takes: none when that frame's tiles
    // are already loaded (sprites showing the same frame share them), else
    // one per 8x8 pixels.
    [[nodiscard]] inline int sprite_tiles(const bn::sprite_item& item, int frame = 0)
    {
        if(bn::sprite_tiles_ptr::find(item.tiles_item(), frame))
        {
            return 0;
        }

        bn::sprite_shape_size size = item.shape_size();
        return size.width() * size.height() / 64;
    }

    // Room for count sprites of this item, keeping the reserves free.
    // The attack's own arc passes reserve 0: it only has to fit.
    [[nodiscard]] inline bool fx_fits(const bn::sprite_item& item, int count = 1,
                                      int reserve = decor_reserve_tiles, int frame = 0)
    {
        return bn::sprites::available_items_count() >= count + (reserve > 0 ? decor_reserve_sprites : 0) &&
               bn::sprite_tiles::available_tiles_count() >= sprite_tiles(item, frame) * count + reserve &&
               (reserve > 0 ? decor_fits(item) :
                bn::sprite_palette_ptr::find(item.palette_item()) ||
                bn::sprite_palettes::available_colors_count() >= 16);
    }

    // fx_fits(), counting a skip for the play harness.
    [[nodiscard]] inline bool fx_room(const bn::sprite_item& item, int count = 1,
                                      int reserve = decor_reserve_tiles)
    {
        bool fits = fx_fits(item, count, reserve);
        if(! fits)
        {
            ++palette_probe.decor_skipped;
        }
        return fits;
    }

    // Shows a frame, or keeps the last one a moment longer when sprite memory
    // has no room for it: set_tiles() with an item stops the game instead.
    inline void show_frame(bn::sprite_ptr& sprite, const bn::sprite_item& item, int frame)
    {
        if(bn::optional<bn::sprite_tiles_ptr> tiles = item.tiles_item().create_tiles_optional(frame))
        {
            sprite.set_tiles(*tiles);
        }
        else
        {
            ++palette_probe.frames_held;
        }
    }

    [[nodiscard]] inline bn::optional<bn::sprite_ptr> create_decor(
            const bn::sprite_item& item, const bn::fixed_point& position, int frame = 0)
    {
        bn::optional<bn::sprite_ptr> sprite;

        if(fx_fits(item, 1, decor_reserve_tiles, frame))
        {
            sprite = item.create_sprite_optional(position, frame);
        }

        if(! sprite)
        {
            ++palette_probe.decor_skipped;
        }

        return sprite;
    }

    // Show this frame of item on sprite. Loading a frame takes tiles until the
    // old one is let go, so with sprite memory full it can fail: then the
    // sprite keeps its current frame (counted for the play harness) instead
    // of stopping the game.
    inline bool set_frame(bn::sprite_ptr& sprite, const bn::sprite_item& item, int frame)
    {
        // Mostly it's showing already, and looking its tiles up again is slow.
        if(bn::optional<bn::span<const bn::tile>> shown = sprite.tiles().tiles_ref())
        {
            if(shown->data() == item.tiles_item().graphics_tiles_ref(frame).data()) return true;
        }

        if(bn::optional<bn::sprite_tiles_ptr> tiles = item.tiles_item().create_tiles_optional(frame))
        {
            sprite.set_tiles(bn::move(*tiles));
            return true;
        }

        ++palette_probe.frames_held;
        return false;
    }
}

#endif
