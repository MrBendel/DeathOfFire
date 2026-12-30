// Pieces shared by the menu screens (the workshop, hand, pause, camp, Hearth):
// one look and one feel. A hand cursor that glides and bobs, held directions
// that repeat, the game font in rarity colours, and a help bar along the
// bottom that says what A does, or why it can't, with B: Back beside it.
//
// The windows themselves are backgrounds drawn by
// scripts/build_card_workshop_ui.py. Text sits at its box's middle.
#ifndef DOF_MENU_H
#define DOF_MENU_H

#include "bn_color.h"
#include "bn_keypad.h"
#include "bn_math.h"
#include "bn_optional.h"
#include "bn_span.h"
#include "bn_sprite_palette_item.h"
#include "bn_sprite_ptr.h"
#include "bn_sprite_text_generator.h"
#include "bn_string_view.h"
#include "bn_vector.h"

#include "bn_sprite_items_card_bladesong.h"
#include "bn_sprite_items_card_icons.h"
#include "bn_sprite_items_card_ui_hand.h"
#include "bn_sprite_items_card_ui_keys.h"

#include "dof_cards.h"
#include "dof_font.h"

namespace dof::menu
{
    constexpr int header_y = -67;
    constexpr int help_y = 66;

    // Frames of the shared sheets.
    enum key : int { key_a, key_b, key_l, key_r };
    enum badge : int { enhance_badge, awaken_badge, in_hand_badge };
    constexpr int dim_stats = int(card_stat::count);       // card_ui_stats: a stat's icon, dimmed

    // The game font in other colours: dimmed for what can't be used, and one
    // per rarity to match the card faces.
    struct font_shades { bn::color dark, mid, light; };

    struct font_palette
    {
        alignas(int) bn::color colors[16];

        // The build may reorder a sheet's palette, so the font's three cream
        // shades are found by colour, not by position.
        explicit font_palette(const font_shades& shades)
        {
            const bn::span<const bn::color>& font = dof::sprite_font.item().palette_item().colors_ref();
            for(int i = 0; i < 16; ++i)
            {
                bn::color c = i < font.size() ? font[i] : bn::color();
                colors[i] = c == bn::color(28, 25, 18) ? shades.dark : c == bn::color(31, 30, 26) ? shades.mid :
                            c == bn::color(31, 31, 30) ? shades.light : c;
            }
        }
    };

    constexpr font_shades dim_shades = { { 10, 13, 18 }, { 12, 15, 20 }, { 14, 17, 22 } };
    constexpr font_shades tier_shades[card_tier_count] = {
        { { 20, 20, 20 }, { 25, 25, 24 }, { 29, 29, 28 } },
        { { 13, 21, 11 }, { 18, 26, 15 }, { 23, 30, 20 } },
        { { 11, 19, 25 }, { 15, 24, 29 }, { 21, 28, 31 } },
        { { 20, 14, 24 }, { 25, 19, 29 }, { 29, 25, 31 } },
        { { 26, 20, 7 }, { 30, 25, 11 }, { 31, 29, 18 } },
    };

    // Text sprites keep pointing at these colours: keep it for the whole scene.
    struct fonts
    {
        font_palette dim{ dim_shades };
        font_palette tiers[card_tier_count] = {
            font_palette(tier_shades[0]), font_palette(tier_shades[1]), font_palette(tier_shades[2]),
            font_palette(tier_shades[3]), font_palette(tier_shades[4]) };
    };

    inline void plain_text(bn::sprite_text_generator& text)
    {
        text.set_palette_item(dof::sprite_font.item().palette_item());
    }

    inline void color_text(bn::sprite_text_generator& text, const font_palette& palette)
    {
        text.set_palette_item(bn::sprite_palette_item(palette.colors, bn::bpp_mode::BPP_4));
    }

    // A card kind's icon: Bladesong's is a sheet of its own.
    inline const bn::sprite_item& icon_item(int kind)
    {
        return card_kind(kind).fusion_only ? bn::sprite_items::card_bladesong : bn::sprite_items::card_icons;
    }

    inline int icon_frame(int kind)
    {
        return card_kind(kind).fusion_only ? 0 : kind;
    }

    // Ease-out: fast at first, settling at the end (0..256).
    inline int ease_out(int t, int span)
    {
        int u = 256 - t * 256 / span;
        return 256 - u * u / 256;
    }

    // The D-pad for menus: one step on a press, then repeating while held.
    // Call update() once a frame.
    struct direction_keys
    {
        bool left = false, right = false, up = false, down = false;
        bool repeated = false;      // this step comes from holding

        void update()
        {
            constexpr int repeat_delay = 20;
            constexpr int repeat_gap = 6;
            int direction = bn::keypad::left_held() ? 1 : bn::keypad::right_held() ? 2 :
                            bn::keypad::up_held() ? 3 : bn::keypad::down_held() ? 4 : 0;
            _held = direction == _last ? _held + 1 : 0;
            _last = direction;
            if(_held && (_held < repeat_delay || (_held - repeat_delay) % repeat_gap))
            {
                direction = 0;
            }
            left = direction == 1;
            right = direction == 2;
            up = direction == 3;
            down = direction == 4;
            repeated = _held > 0;
        }

    private:
        int _last = 0;
        int _held = 0;
    };

    // The one cursor: it glides to where it points and bobs there.
    struct hand_cursor
    {
        hand_cursor(int x, int y, int bg_priority = 3) :
            _sprite(bn::sprite_items::card_ui_hand.create_sprite(x, y)), _x(x), _y(y), _to_x(x), _to_y(y)
        {
            _sprite.set_z_order(-8);
            _sprite.set_bg_priority(bg_priority);
        }

        void point_at(int x, int y)
        {
            _to_x = x;
            _to_y = y;
        }

        void update()
        {
            _x += (_to_x - _x) / 2;
            _y += (_to_y - _y) / 2;
            int bob = (++_age >> 3) & 3;
            _sprite.set_position(_x + (bob == 3 ? 1 : bob), _y);
        }

    private:
        bn::sprite_ptr _sprite;
        bn::fixed _x, _y;
        int _to_x, _to_y;
        int _age = 0;
    };

    // The help bar: what A does here (or why it can't), and B on the right.
    struct help_bar
    {
        int widest = 0;         // the widest line so far, for the tests: 166 fits

        void clear()
        {
            _text.clear();
            _keys.clear();
        }

        void draw(bn::sprite_text_generator& text, const bn::string_view& line, bool a_works)
        {
            clear();
            plain_text(text);
            text.set_left_alignment();
            if(a_works)
            {
                add_key(-105, key_a, text.bg_priority());
            }
            (void) text.generate_optional(a_works ? -94 : -108, help_y, line, _text);
            add_key(74, key_b, text.bg_priority());
            (void) text.generate_optional(84, help_y, "Back", _text);
            widest = bn::max(widest, text.width(line) + (a_works ? 14 : 0));
        }

    private:
        bn::vector<bn::sprite_ptr, 40> _text;
        bn::vector<bn::sprite_ptr, 2> _keys;

        void add_key(int x, int frame, int bg_priority)
        {
            if(auto sprite = bn::sprite_items::card_ui_keys.create_sprite_optional(x, help_y, frame))
            {
                sprite->set_bg_priority(bg_priority);
                _keys.push_back(bn::move(*sprite));
            }
        }
    };
}

#endif
