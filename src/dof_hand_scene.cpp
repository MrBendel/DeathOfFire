// Choosing the hand (docs/CARDS.md): on the way out of camp, pick which of
// your cards fill the hand's slots, one of each kind: each rarity of a kind
// is its own card with its own level. The hand stays fixed for the whole run.
//
// The hand is on top, your cards in a row under it (six to a page), and what
// the chosen one does under that. A puts it in, takes it out, or swaps it
// for the rarity of that kind already there; the slot it would touch lifts.
// With a full hand, A on a new kind moves the cursor up to the slots to choose
// which card it replaces: the text then describes that card, B goes back.
// SELECT opens the card workshop and comes back here, START sets out.
//
// The look and feel are the workshop's (include/dof_menu.h).

#include "dof_scenes.h"

#include "bn_core.h"
#include "bn_keypad.h"
#include "bn_colors.h"
#include "bn_string.h"
#include "bn_vector.h"
#include "bn_optional.h"
#include "bn_sprite_ptr.h"
#include "bn_regular_bg_ptr.h"
#include "bn_bg_palettes.h"
#include "bn_sprite_palettes.h"
#include "bn_sprite_text_generator.h"
#include "bn_sprites.h"
#include "bn_sprite_tiles.h"
#include "bn_sound_items.h"

#include "bn_regular_bg_items_card_hand_bg.h"
#include "bn_sprite_items_card_face.h"
#include "bn_sprite_items_card_ui_badges.h"
#include "bn_sprite_items_card_ui_pills.h"
#include "bn_sprite_items_card_ui_slot.h"
#include "bn_sprite_items_card_ui_stats.h"

#include "dof_font.h"
#include "dof_cards.h"
#include "dof_card_art.h"
#include "dof_card_animation.h"
#include "dof_menu.h"

namespace dof
{

hand_probe_t hand_probe;

namespace
{
    using namespace menu;

    constexpr int page_size = 6;
    constexpr int slot_y = -35;
    constexpr int row_y = 4;
    constexpr int gap = 36;
    constexpr int row_x = -90;
    constexpr int title_y = 30;
    constexpr int effect_y = 43;
    constexpr int lift = 2;             // the slot A would touch rises
    constexpr int flight_frames = 10;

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
    hand_probe = hand_probe_t();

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

    bn::regular_bg_ptr bg = bn::regular_bg_items::card_hand_bg.create_bg(8, 48);
    bn::bg_palettes::set_fade(bn::colors::black, 0);
    bn::sprite_palettes::set_fade(bn::colors::black, 0);

    menu::fonts fonts;
    bn::sprite_text_generator text(dof::sprite_font);
    bn::vector<bn::sprite_ptr, 24> header;
    bn::vector<bn::sprite_ptr, 40> detail;          // the chosen card's two lines
    bn::vector<bn::sprite_ptr, 6> detail_icons;
    help_bar help;

    // A card is two sprites, face then icon.
    bn::vector<bn::sprite_ptr, max_hand_slots> empty_slots;
    bn::vector<bn::sprite_ptr, max_hand_slots * 2> hand_cards;
    bn::vector<bn::sprite_ptr, page_size * 2> row_cards;
    bn::vector<bn::sprite_ptr, page_size> ticks;
    bn::vector<bn::sprite_ptr, 2> flyer;            // a card on its way in or out
    int flight = -1;
    int flight_from_x = 0, flight_to_x = 0;
    bool flight_in = false;

    int selected = 0;
    int replacing = -1;         // choosing the slot the selected card takes
    int shine = 0;
    direction_keys keys;
    hand_cursor cursor(row_x - 17, row_y + 4);

    bool new_page = true;       // the row: dropped one frame, drawn the next
    bool page_cleared = false;

    auto slot_x = [&](int i) { return i * gap - (slots - 1) * gap / 2; };
    auto column_x = [&](int index) { return row_x + (index % page_size) * gap; };

    auto make_card = [&](int x, int y, card_id card, int z, bn::ivector<bn::sprite_ptr>& to) -> void
    {
        bn::optional<bn::sprite_ptr> face = bn::sprite_items::card_face.create_sprite_optional(x, y, card.tier);
        bn::optional<bn::sprite_ptr> icon = icon_item(card.kind).create_sprite_optional(x, y - 1, icon_frame(card.kind));
        if(face && icon)
        {
            face->set_z_order(z + 1);
            icon->set_z_order(z);
            to.push_back(bn::move(*face));
            to.push_back(bn::move(*icon));
        }
    };

    auto draw_header = [&]()
    {
        header.clear();
        plain_text(text);
        text.set_left_alignment();
        bool pages = count > page_size;
        bn::string<16> title = "Hand ";
        title += bn::to_string<4>(hand.size);
        title += "/";
        title += bn::to_string<4>(slots);
        int x = pages ? -94 : -108;
        (void) text.generate_optional(x, header_y, title, header);
        (void) text.generate_optional(20, header_y, "Cards", header);
        (void) text.generate_optional(94, header_y, "Go", header);
        auto add = [&](const bn::sprite_item& item, int at, int frame)
        {
            if(auto sprite = item.create_sprite_optional(at, header_y, frame))
            {
                header.push_back(bn::move(*sprite));
            }
        };
        if(pages)
        {
            add(bn::sprite_items::card_ui_keys, -105, key_l);
            add(bn::sprite_items::card_ui_keys, x + text.width(title) + 12, key_r);
        }
        add(bn::sprite_items::card_ui_pills, 1, 0);
        add(bn::sprite_items::card_ui_pills, 77, 1);
    };

    auto draw_hand = [&]()
    {
        hand_cards.clear();
        for(int i = 0; i < hand.size; ++i)
        {
            make_card(slot_x(i), slot_y, hand.cards[i], 1, hand_cards);
        }
    };

    auto draw_ticks = [&]()
    {
        ticks.clear();
        int first = selected / page_size * page_size;
        for(int i = first; i < count && i < first + page_size; ++i)
        {
            int at = hand_index(hand, owned[i].kind);
            if(at >= 0 && hand.cards[at].tier == owned[i].tier)
            {
                if(auto tick = bn::sprite_items::card_ui_badges.create_sprite_optional(
                       column_x(i) + 10, row_y - 10, in_hand_badge))
                {
                    tick->set_z_order(-1);
                    ticks.push_back(bn::move(*tick));
                }
            }
        }
    };

    // The card under the cursor: its name and level, what it does, and the attributes
    // it has unlocked.
    auto draw_detail = [&]()
    {
        card_id card = replacing >= 0 ? hand.cards[replacing] : owned[selected];
        detail.clear();
        detail_icons.clear();
        text.set_left_alignment();
        color_text(text, fonts.tiers[card.tier]);
        bn::string<32> title = card_title(card);
        (void) text.generate_optional(-108, title_y, title, detail);
        plain_text(text);
        bn::string<16> level = "Lv ";
        level += bn::to_string<4>(card_level(card));
        (void) text.generate_optional(-108 + text.width(title) + 10, title_y, level, detail);

        auto add_icon = [&](int x, card_stat stat)
        {
            if(auto icon = bn::sprite_items::card_ui_stats.create_sprite_optional(x, effect_y, int(stat)))
            {
                detail_icons.push_back(bn::move(*icon));
            }
        };
        bn::string<32> effect = card_effect(card);
        add_icon(-101, card_kind(card.kind).stat);
        (void) text.generate_optional(-90, effect_y, effect, detail);
        hand_probe.detail_width = bn::max(hand_probe.detail_width, text.width(effect));
        card_attribute attributes[5];
        int n = card_attributes(card, attributes);
        int x = 106;
        for(int i = n - 1; i >= 0; --i)
        {
            if(! attributes[i].locked)
            {
                add_icon(x, attributes[i].trait.stat);
                x -= 18;
            }
        }

        bn::string<40> line;
        int at = hand_index(hand, card.kind);
        if(replacing >= 0)
        {
            line = "Put in ";
            line += card_kind(owned[selected].kind).name;
        }
        else if(at < 0)
        {
            line = hand.size < slots ? "Put in hand" : "Replace a card";
        }
        else if(hand.cards[at].tier == card.tier)
        {
            line = "Take out of hand";
        }
        else
        {
            line = "Replace ";
            line += card_tier_name(hand.cards[at].tier);
            line += " Lv ";
            line += bn::to_string<4>(card_level(hand.cards[at]));
        }
        help.draw(text, line, true);
        hand_probe.help_width = help.widest;
        if(replacing >= 0)
        {
            cursor.point_at(slot_x(replacing) - 17, slot_y + 4);
        }
        else
        {
            cursor.point_at(column_x(selected) - 17, row_y + 4);
        }
    };

    // The selected card flies between the row and slot `at`. The hand itself
    // has already changed: nothing waits for the flight.
    auto fly = [&](int at, bool in)
    {
        if(in)
        {
            bn::sound_items::sfx_ember.play(0.6);
        }
        else
        {
            bn::sound_items::sfx_select.play(0.5);
        }
        if(! in || flight >= 0)
        {
            draw_hand();
        }
        flyer.clear();
        flight = 0;
        flight_in = in;
        flight_from_x = in ? column_x(selected) : slot_x(at);
        flight_to_x = in ? slot_x(at) : column_x(selected);
        make_card(flight_from_x, in ? row_y : slot_y, owned[selected], -3, flyer);
        draw_header();
        draw_ticks();
        draw_detail();
    };

    for(int i = 0; i < slots; ++i)
    {
        if(auto slot = bn::sprite_items::card_ui_slot.create_sprite_optional(slot_x(i), slot_y))
        {
            slot->set_z_order(3);
            empty_slots.push_back(bn::move(*slot));
        }
    }
    draw_header();
    draw_hand();
    fade_from_black(8);

    while(true)
    {
        // A page is drawn the frame after the old one is dropped: sprite
        // memory let go this frame only comes back on the next update.
        if(new_page && ! page_cleared)
        {
            row_cards.clear();
            ticks.clear();
            detail.clear();
            detail_icons.clear();
            help.clear();
            page_cleared = true;
        }
        else if(new_page)
        {
            new_page = false;
            page_cleared = false;
            int first = selected / page_size * page_size;
            for(int i = first; i < count && i < first + page_size; ++i)
            {
                make_card(column_x(i), row_y, owned[i], 1, row_cards);
            }
            draw_ticks();
            draw_detail();
        }

        keys.update();
        int page = selected / page_size;
        int moved = selected;
        if(keys.left) moved = bn::max(selected - 1, 0);
        else if(keys.right) moved = bn::min(selected + 1, count - 1);
        else if(keys.up || bn::keypad::l_pressed()) moved = bn::max(selected - page_size, 0);
        else if(keys.down || bn::keypad::r_pressed()) moved = bn::min(selected + page_size, count - 1);

        if(replacing >= 0)
        {
            int slot = keys.left ? bn::max(replacing - 1, 0) :
                       keys.right ? bn::min(replacing + 1, hand.size - 1) : replacing;
            if(slot != replacing)
            {
                replacing = slot;
                bn::sound_items::sfx_select.play(0.3);
                draw_detail();
            }
            else if(bn::keypad::a_pressed())
            {
                hand.cards[slot] = owned[selected];
                replacing = -1;
                fly(slot, true);
            }
            else if(bn::keypad::b_pressed())
            {
                replacing = -1;
                bn::sound_items::sfx_select.play(0.5);
                draw_detail();
            }
        }
        else if(moved != selected)
        {
            selected = moved;
            bn::sound_items::sfx_select.play(0.3);
            if(selected / page_size != page)
            {
                new_page = true;
                page_cleared = false;
            }
            else if(! new_page)
            {
                draw_detail();
            }
        }
        else if(bn::keypad::a_pressed() && ! new_page)
        {
            card_id card = owned[selected];
            int at = hand_index(hand, card.kind);

            if(at >= 0 && hand.cards[at].tier != card.tier)
            {
                hand.cards[at] = card;          // another rarity of the same kind
                fly(at, true);
            }
            else if(at >= 0)
            {
                for(int i = at; i < hand.size - 1; ++i)
                {
                    hand.cards[i] = hand.cards[i + 1];
                }
                --hand.size;
                fly(at, false);
            }
            else if(hand.size < slots)
            {
                hand.cards[hand.size++] = card;
                fly(hand.size - 1, true);
            }
            else
            {
                replacing = 0;
                bn::sound_items::sfx_select.play(0.5);
                draw_detail();
            }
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

        if(flight >= 0)
        {
            ++flight;
            int t = ease_out(bn::min(flight, flight_frames), flight_frames);
            int from_y = flight_in ? row_y : slot_y;
            int to_y = flight_in ? slot_y : row_y;
            for(int i = 0; i < flyer.size(); ++i)
            {
                flyer[i].set_position(flight_from_x + (flight_to_x - flight_from_x) * t / 256,
                                      from_y + (to_y - from_y) * t / 256 - i);
            }
            if(flight >= flight_frames)
            {
                flight = -1;
                flyer.clear();
                if(flight_in)
                {
                    draw_hand();
                }
            }
        }

        // The card in the hand that A would take out or swap lifts a little,
        // and so does the new card waiting for a slot.
        int touched = replacing >= 0 ? replacing : hand_index(hand, owned[selected].kind);
        for(int i = 0; i * 2 + 1 < hand_cards.size(); ++i)
        {
            int y = slot_y - (i == touched ? lift : 0);
            hand_cards[i * 2].set_y(y);
            hand_cards[i * 2 + 1].set_y(y - 1);
            if(i < hand.size && flight < 0)
            {
                set_card_frame(hand_cards[i * 2], bn::sprite_items::card_face.tiles_item(),
                               card_art::frame(hand.cards[i].tier, shine));
            }
        }
        int first = selected / page_size * page_size;
        for(int i = 0; i * 2 + 1 < row_cards.size() && ! new_page; ++i)
        {
            int y = row_y - (replacing >= 0 && first + i == selected ? lift : 0);
            row_cards[i * 2].set_y(y);
            row_cards[i * 2 + 1].set_y(y - 1);
            set_card_frame(row_cards[i * 2], bn::sprite_items::card_face.tiles_item(),
                           card_art::frame(owned[first + i].tier, shine));
        }
        ++shine;
        cursor.update();

        hand_probe.selected = selected;
        hand_probe.count = count;
        hand_probe.replacing = replacing;
        hand_probe.kind = owned[selected].kind;
        hand_probe.size = hand.size;
        hand_probe.slots = slots;
        for(int i = 0; i < max_hand_slots; ++i)
        {
            hand_probe.kinds[i] = i < hand.size ? hand.cards[i].kind : -1;
            hand_probe.tiers[i] = i < hand.size ? hand.cards[i].tier : -1;
        }
        hand_probe.free_tiles = bn::sprite_tiles::available_tiles_count();
        hand_probe.free_sprites = bn::sprites::available_items_count();
        bn::core::update();
    }
}

}
