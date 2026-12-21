// Choosing the hand (docs/CARDS.md): on the way out of camp, pick which of
// your cards fill the hand's slots, one of each kind: each rarity of a kind
// is its own card with its own level. The hand stays fixed for the whole run.
// SELECT opens the card workshop and comes back here.

#include "dof_scenes.h"

#include "bn_core.h"
#include "bn_keypad.h"
#include "bn_colors.h"
#include "bn_string.h"
#include "bn_vector.h"
#include "bn_sprite_ptr.h"
#include "bn_regular_bg_ptr.h"
#include "bn_bg_palettes.h"
#include "bn_sprite_palettes.h"
#include "bn_sprite_text_generator.h"
#include "bn_sprites.h"
#include "bn_sprite_tiles.h"
#include "bn_sound_items.h"

#include "bn_regular_bg_items_arena_camp.h"
#include "bn_sprite_items_card_face.h"
#include "dof_card_art.h"
#include "dof_card_animation.h"
#include "bn_sprite_items_card_icons.h"
#include "bn_sprite_items_card_bladesong.h"
#include "bn_sprite_items_ember.h"

#include "dof_font.h"
#include "dof_cards.h"

namespace dof
{

namespace
{
    using text_sprites = bn::vector<bn::sprite_ptr, 64>;

    constexpr int visible_rows = 4;
    constexpr int slot_y = -40;
    constexpr int slot_gap = 36;

    int hand_index(const card_hand& hand, int kind)
    {
        for(int i = 0; i < hand.size; ++i)
        {
            if(hand.cards[i].kind == kind)
            {
                return i;
            }
        }

        return -1;
    }
}

scene hand_scene()
{
    card_id owned[max_owned_cards];
    int count = owned_card_list(owned);

    if(count == 0)
    {
        return scene::run;      // nothing to choose from yet
    }

    card_hand hand = chosen_hand();
    int slots = bn::min(int(cards().slots), max_hand_slots);

    // The camp's big sprites hand their memory back on the next update:
    // wait for it (the screen is black) before drawing anything.
    bn::core::update();

    bn::regular_bg_ptr bg = bn::regular_bg_items::arena_camp.create_bg(0, 0);
    bn::bg_palettes::set_fade(bn::colors::black, 0);
    bn::sprite_palettes::set_fade(bn::colors::black, 0);
    dim_bg(0.6);

    bn::sprite_text_generator text(dof::sprite_font);
    text_sprites header;
    text_sprites rows;
    text_sprites footer;
    text_sprites slot_text;
    bn::vector<bn::sprite_ptr, max_hand_slots * 2> faces;
    bn::sprite_ptr cursor = bn::sprite_items::ember.create_sprite(-102, -12);   // marks the chosen row

    int shine_tick = 0;
    int selected = 0;
    int top = 0;
    int message = 0;            // 1: hand full, for a little while
    int message_timer = 0;
    bool dirty = true;          // header, list and footer to redraw
    bool hand_dirty = true;     // the slots to redraw
    bool dirty_cleared = false;
    bool hand_cleared = false;

    while(true)
    {
        // Redraw in two steps: drop the old sprites, then draw the new ones
        // once there's room. Memory let go this frame only comes back on the
        // next update, so a busy frame draws one frame later, never crashes.
        if(hand_dirty && ! hand_cleared)
        {
            faces.clear();
            slot_text.clear();
            hand_cleared = true;
        }
        if(dirty && ! dirty_cleared)
        {
            header.clear();
            rows.clear();
            footer.clear();
            dirty_cleared = true;
        }
        bool room = bn::sprite_tiles::available_tiles_count() >= 480 &&
                    bn::sprites::available_items_count() >= 72;

        if(hand_dirty && room)
        {
            hand_dirty = false;
            hand_cleared = false;
            text.set_center_alignment();

            for(int i = 0; i < slots; ++i)
            {
                int x = i * slot_gap - (slots - 1) * slot_gap / 2;

                if(i < hand.size)
                {
                    card_id card = hand.cards[i];
                    bn::sprite_ptr face = bn::sprite_items::card_face.create_sprite(x, slot_y, card.tier);
                    bool fused = card_kind(card.kind).fusion_only;
                    bn::sprite_ptr icon = fused ? bn::sprite_items::card_bladesong.create_sprite(x, slot_y - 1) :
                                                  bn::sprite_items::card_icons.create_sprite(x, slot_y - 1, card.kind);
                    face.set_z_order(1);
                    icon.set_z_order(0);
                    faces.push_back(bn::move(face));
                    faces.push_back(bn::move(icon));
                }
                else
                {
                    text.generate(x, slot_y, "empty", slot_text);
                }
            }
        }

        if(dirty && room)
        {
            dirty = false;
            dirty_cleared = false;

            text.set_left_alignment();
            text.generate(-108, -68, "Choose your hand", header);
            text.set_right_alignment();
            bn::string<16> filled = bn::to_string<4>(hand.size);
            filled += "/";
            filled += bn::to_string<4>(slots);
            text.generate(108, -68, filled, header);

            for(int r = 0; r < visible_rows && top + r < count; ++r)
            {
                int i = top + r;
                int y = -12 + r * 12;
                text.set_left_alignment();
                bn::string<40> row = card_title(owned[i]);
                row += "  Lv";
                row += bn::to_string<4>(card_level(owned[i]));
                text.generate(-94, y, row, rows);
                if(i == selected)
                {
                    cursor.set_y(y);
                }

                int at = hand_index(hand, owned[i].kind);
                if(at >= 0 && hand.cards[at].tier == owned[i].tier)
                {
                    text.set_right_alignment();
                    text.generate(108, y, "in hand", rows);
                }
            }

            text.set_center_alignment();
            bn::string<64> detail = card_effect(owned[selected]);
            detail += "   ";
            detail += card_progress(owned[selected]);
            text.generate(0, 40, detail, footer);

            if(message == 1)
            {
                text.generate(0, 54, "Hand full: take one out first", footer);
            }
            else
            {
                int at = hand_index(hand, owned[selected].kind);
                text.generate(0, 54, at < 0 ? "A: put in hand" :
                                     hand.cards[at].tier == owned[selected].tier ? "A: take out of hand" :
                                     "A: swap into hand", footer);
            }
            text.generate(0, 68, "START: set out  SELECT: cards  B: camp", footer);
        }

        if(message_timer > 0 && --message_timer == 0)
        {
            message = 0;
            dirty = true;
        }

        if(bn::keypad::up_pressed() && count > 1)
        {
            selected = (selected + count - 1) % count;
            dirty = true;
        }
        else if(bn::keypad::down_pressed() && count > 1)
        {
            selected = (selected + 1) % count;
            dirty = true;
        }
        else if(bn::keypad::a_pressed())
        {
            int at = hand_index(hand, owned[selected].kind);

            if(at >= 0 && hand.cards[at].tier != owned[selected].tier)
            {
                hand.cards[at] = owned[selected];       // another rarity of the same kind
                bn::sound_items::sfx_ember.play(0.6);
            }
            else if(at >= 0)
            {
                for(int i = at; i < hand.size - 1; ++i)
                {
                    hand.cards[i] = hand.cards[i + 1];
                }
                --hand.size;
                bn::sound_items::sfx_select.play(0.5);
            }
            else if(hand.size < slots)
            {
                hand.cards[hand.size++] = owned[selected];
                bn::sound_items::sfx_ember.play(0.6);
            }
            else
            {
                message = 1;
                message_timer = 90;
                bn::sound_items::sfx_hurt.play(0.3);
            }

            dirty = true;
            hand_dirty = true;
        }
        else if(bn::keypad::select_pressed())
        {
            choose_hand(hand);
            bn::sound_items::sfx_select.play(0.6);
            fade_to_black(8);
            workshop_back = scene::hand;
            return scene::workshop;
        }
        else if(bn::keypad::start_pressed() || bn::keypad::b_pressed())
        {
            bool depart = bn::keypad::start_pressed();
            choose_hand(hand);      // kept either way: the next run starts with it
            bn::sound_items::sfx_select.play(0.6);
            fade_to_black(depart ? 16 : 8);
            return depart ? scene::run : scene::title;
        }

        if(selected < top)
        {
            top = selected;
        }
        else if(selected >= top + visible_rows)
        {
            top = selected - visible_rows + 1;
        }

        if(! hand_dirty)
        {
            for(int i = 0; i < hand.size; ++i)
                set_card_frame(faces[i * 2], bn::sprite_items::card_face.tiles_item(), card_art::frame(hand.cards[i].tier, shine_tick));
        }
        ++shine_tick;
        bn::core::update();
    }
}

}
