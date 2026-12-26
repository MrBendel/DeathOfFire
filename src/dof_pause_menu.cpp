// The pause menu. A list on the left (Hand, Boons, Found, Debug), and a panel
// that always shows the chosen one. A or Right steps into the panel, B or
// Left steps back out, and B or START there carries on with the run.
//
// The run's sprites stay in memory behind the windows, so everything here is
// drawn with _optional: a very crowded room would lose a picture, never stop.

#include "dof_pause_menu.h"

#include "bn_core.h"
#include "bn_keypad.h"
#include "bn_optional.h"
#include "bn_regular_bg_ptr.h"
#include "bn_sound_items.h"
#include "bn_sprite_ptr.h"
#include "bn_sprite_text_generator.h"
#include "bn_sprite_tiles.h"
#include "bn_sprites.h"
#include "bn_string.h"

#include "bn_regular_bg_items_menu_pause_bg.h"
#include "bn_sprite_items_boons.h"
#include "bn_sprite_items_card_face.h"
#include "bn_sprite_items_card_ui_stats.h"
#include "bn_sprite_items_ember.h"
#include "bn_sprite_items_flame_icons.h"
#include "bn_sprite_items_heart.h"

#include "dof_font.h"
#include "dof_menu.h"
#include "dof_scenes.h"

namespace dof
{

namespace
{
    using namespace menu;

    enum section : int { hand_section, boons_section, found_section, debug_section, section_count };

    constexpr const char* section_names[section_count] = { "Hand", "Boons", "Found", "Debug" };
    constexpr const char* section_help[section_count] = {
        "Look at your hand", "Look at your boons", "Look at cards found", "Playtest shortcuts" };
    constexpr const char* section_empty[section_count] = {
        "No cards in your hand", "No boons yet", "No cards found yet", "" };

    struct shortcut { const char* name; pause_choice choice; };
    constexpr shortcut shortcuts[] = {
        { "Clear the room", pause_choice::clear_room },
        { "Next arena", pause_choice::next_arena },
        { "Choose a boon", pause_choice::boon },
        { "Drop a card", pause_choice::drop_card },
        { "Show walls", pause_choice::walls },
        { "Fight Sir Scrape", pause_choice::sir_scrape },
    };
    constexpr int shortcut_count = sizeof(shortcuts) / sizeof(shortcuts[0]);

    constexpr int list_x = -92;
    constexpr int list_y = -38;
    constexpr int list_gap = 20;
    constexpr int panel_left = -35;
    constexpr int panel_right = 110;
    constexpr int cards_per_page = 6;
    constexpr int boons_per_page = 3;
    constexpr int card_y = -28;
    constexpr int row_y = -41;
    constexpr int row_gap = 17;
}

pause_choice pause_menu(const pause_view& view)
{
    menu_probe = menu_probe_t();
    menu_probe.screen = 2;

    bn::optional<bn::regular_bg_ptr> bg = bn::regular_bg_items::menu_pause_bg.create_bg_optional(8, 48);
    if(bg)
    {
        bg->set_priority(0);
        bg->set_z_order(-10);
    }
    else
    {
        dim_bg(0.7);
    }
    menu_probe.windows = bg.has_value();

    bn::vector<boon_id, boon_count> boons;
    for(int i = 0; i < boon_count; ++i)
    {
        if(view.book.has(boon_id(i)))
        {
            boons.push_back(boon_id(i));
        }
    }
    const int counts[section_count] = { view.hand.size, boons.size(), view.found.size(), shortcut_count };

    menu::fonts fonts;
    bn::sprite_text_generator text(dof::sprite_font);
    text.set_bg_priority(0);
    bn::vector<bn::sprite_ptr, 20> header;
    bn::vector<bn::sprite_ptr, 16> list;
    bn::vector<bn::sprite_ptr, 64> panel;
    help_bar help;
    direction_keys keys;
    bn::optional<hand_cursor> cursor;
    if(bn::sprite_tiles::available_tiles_count() >= 16 && bn::sprites::available_items_count() >= 8)
    {
        cursor.emplace(list_x - 12, list_y + 3, 0);
    }

    int section = hand_section;
    bool inside = false;
    int index = 0;
    bool dirty = true;

    auto write = [&](int x, int y, const bn::string_view& line, bn::ivector<bn::sprite_ptr>& to)
    {
        if(! text.generate_optional(x, y, line, to))
        {
            ++menu_probe.dropped;
        }
    };
    auto add = [&](const bn::sprite_item& item, int x, int y, int frame, int z, bn::ivector<bn::sprite_ptr>& to)
    {
        bn::optional<bn::sprite_ptr> sprite = item.create_sprite_optional(x, y, frame);
        if(sprite && ! to.full())
        {
            sprite->set_bg_priority(0);
            sprite->set_z_order(z);
            to.push_back(bn::move(*sprite));
        }
        else
        {
            ++menu_probe.dropped;
        }
    };
    auto measure = [&](const bn::string_view& line)
    {
        menu_probe.text_width = bn::max(menu_probe.text_width, text.width(line));
    };
    auto can_do = [&](int row)
    {
        return ! (view.boss_room && (shortcuts[row].choice == pause_choice::clear_room || shortcuts[row].choice==pause_choice::sir_scrape));
    };

    auto draw_header = [&]()
    {
        plain_text(text);
        text.set_left_alignment();
        bn::string<16> room = "Room ";
        room += bn::to_string<4>(view.room);
        room += "/";
        room += bn::to_string<4>(rooms_per_run);
        write(-108, header_y, room, header);
        add(bn::sprite_items::heart, 2, header_y, 0, 0, header);
        bn::string<16> health = bn::to_string<4>(view.hp);
        health += "/";
        health += bn::to_string<4>(view.max_hp);
        write(10, header_y, health, header);
        add(bn::sprite_items::ember, 68, header_y, 0, 0, header);
        write(77, header_y, bn::to_string<8>(view.embers), header);
    };

    auto draw_list = [&]()
    {
        text.set_left_alignment();
        for(int i = 0; i < section_count; ++i)
        {
            if(! counts[i]) color_text(text, fonts.dim);
            else if(inside && i == section) color_text(text, fonts.tiers[card_tier_count - 1]);
            else plain_text(text);
            write(list_x, list_y + i * list_gap, section_names[i], list);
        }
    };

    auto draw_cards = [&]()
    {
        auto card_at = [&](int i)       // the newest found comes first
        {
            return section == hand_section ? view.hand.cards[i] : view.found[view.found.size() - 1 - i];
        };
        int first = index / cards_per_page * cards_per_page;
        int shown = bn::min(counts[section] - first, cards_per_page);
        int gap = shown < 5 ? 36 : shown == 5 ? 30 : 25;
        for(int i = 0; i < shown; ++i)
        {
            card_id card = card_at(first + i);
            int x = -26 + i * gap;
            int y = card_y - (inside && first + i == index ? 2 : 0);
            add(icon_item(card.kind), x, y - 1, icon_frame(card.kind), 1, panel);
            add(bn::sprite_items::card_face, x, y, card.tier, 2, panel);
        }
        if(inside && cursor)
        {
            cursor->point_at(-26 + (index - first) * gap - 15, card_y + 8);
        }

        card_id card = card_at(index);
        bn::string<32> title = card_title(card);
        color_text(text, fonts.tiers[card.tier]);
        write(panel_left, 0, title, panel);
        measure(title);
        plain_text(text);
        bn::string<32> effect = card_effect(card);
        add(bn::sprite_items::card_ui_stats, panel_left + 7, 18, int(card_kind(card.kind).stat), 0, panel);
        write(panel_left + 19, 18, effect, panel);
        bn::string<16> level = "Lv ";
        level += bn::to_string<4>(card_level(card));
        write(panel_left, 38, level, panel);
        card_attribute attributes[5];
        int n = card_attributes(card, attributes);
        int x = panel_right - 6;
        for(int i = n - 1; i >= 0; --i)
        {
            if(! attributes[i].locked)
            {
                add(bn::sprite_items::card_ui_stats, x, 38, int(attributes[i].trait.stat), 0, panel);
                x -= 18;
            }
        }
    };

    auto draw_boons = [&]()
    {
        int first = index / boons_per_page * boons_per_page;
        for(int i = first; i < boons.size() && i < first + boons_per_page; ++i)
        {
            int y = row_y + (i - first) * row_gap;
            boon_id id = boons[i];
            flame source = boon_info(id).source;
            bool own_icon = int(id) <= int(boon_id::ember_wake);
            add(own_icon ? bn::sprite_items::boons : bn::sprite_items::flame_icons, panel_left + 14, y,
                own_icon ? int(id) : source == flame::cinder ? 0 : source == flame::spark ? 1 : 2, 0, panel);
            plain_text(text);
            write(panel_left + 27, y, boon_info(id).name, panel);
        }
        if(inside && cursor)
        {
            cursor->point_at(panel_left - 2, row_y + (index - first) * row_gap + 3);
        }

        const boon_def& def = boon_info(boons[index]);
        bn::string<32> level = "Level ";
        level += bn::to_string<4>(view.book.level(boons[index]));
        level += " of ";
        level += bn::to_string<4>(def.max_level);
        color_text(text, fonts.tiers[card_tier_count - 1]);
        write(panel_left, 12, level, panel);

        // What it does, over two lines when it needs them.
        plain_text(text);
        bn::string_view line = def.description;
        int cut = line.size();
        while(cut > 0 && text.width(line.substr(0, cut)) > panel_right - panel_left)
        {
            --cut;
            while(cut > 0 && line[cut] != ' ') --cut;
        }
        write(panel_left, 28, line.substr(0, cut), panel);
        measure(line.substr(0, cut));
        if(cut < line.size())
        {
            write(panel_left, 41, line.substr(cut + 1), panel);
            measure(line.substr(cut + 1));
        }
    };

    auto draw_shortcuts = [&]()
    {
        for(int i = 0; i < shortcut_count; ++i)
        {
            if(can_do(i)) plain_text(text);
            else color_text(text, fonts.dim);
            write(panel_left + 14, row_y + i * row_gap, shortcuts[i].name, panel);
        }
        if(inside && cursor)
        {
            cursor->point_at(panel_left, row_y + index * row_gap + 3);
        }
    };

    auto draw_help = [&]()
    {
        bn::string<32> line;
        bool works = counts[section] > 0;
        if(! works)
        {
            line = "Nothing to look at yet";
        }
        else if(! inside)
        {
            line = section_help[section];
        }
        else if(section == debug_section)
        {
            works = can_do(index);
            line = works ? "Do it now" : "Not in a boss room";
        }
        else
        {
            works = false;
            line = section == boons_section ? "Boon " : "Card ";
            line += bn::to_string<4>(index + 1);
            line += " of ";
            line += bn::to_string<4>(counts[section]);
        }
        help.draw(text, line, works);
        menu_probe.works = works;
        menu_probe.help_width = help.widest;
    };

    auto clear = [&]()
    {
        list.clear();
        panel.clear();
        help.clear();
    };

    draw_header();
    pause_choice choice = pause_choice::resume;
    bool cleared = false;
    bn::sound_items::sfx_select.play_optional(0.4);

    while(true)
    {
        // Memory let go this frame only comes back on the next update. With
        // room for old and new together, swap at once; otherwise blank a frame.
        if(dirty)
        {
            bool room = bn::sprite_tiles::available_tiles_count() >= 330 &&
                        bn::sprites::available_items_count() >= 50;
            clear();
            if(room || cleared)
            {
                dirty = false;
                cleared = false;
                menu_probe.dropped = 0;
                if(! inside && cursor)
                {
                    cursor->point_at(list_x - 12, list_y + section * list_gap + 3);
                }
                draw_help();
                draw_list();
                text.set_left_alignment();
                if(! counts[section])
                {
                    color_text(text, fonts.dim);
                    write(panel_left, row_y, section_empty[section], panel);
                }
                else if(section == boons_section) draw_boons();
                else if(section == debug_section) draw_shortcuts();
                else draw_cards();
            }
            else
            {
                cleared = true;
            }
        }

        if(cursor)
        {
            cursor->update();
        }
        menu_probe.item = section;
        menu_probe.inside = inside;
        menu_probe.index = index;
        menu_probe.free_tiles = bn::sprite_tiles::available_tiles_count();
        menu_probe.free_sprites = bn::sprites::available_items_count();
        bn::core::update();
        keys.update();

        if(bn::keypad::start_pressed())
        {
            break;
        }

        bool rows = section == boons_section || section == debug_section;
        if(! inside)
        {
            if(bn::keypad::b_pressed())
            {
                break;
            }
            int to = keys.up ? bn::max(section - 1, 0) : keys.down ? bn::min(section + 1, section_count - 1) : section;
            if(to != section)
            {
                section = to;
                index = 0;
                dirty = true;
            }
            else if((bn::keypad::a_pressed() || (keys.right && ! keys.repeated)) && counts[section])
            {
                inside = true;
                dirty = true;
            }
        }
        else
        {
            bool back = rows ? keys.up : keys.left;
            bool on = rows ? keys.down : keys.right;
            int to = back ? bn::max(index - 1, 0) : on ? bn::min(index + 1, counts[section] - 1) : index;
            if(bn::keypad::b_pressed() || (keys.left && ! keys.repeated && (rows || index == 0)))
            {
                inside = false;
                index = 0;
                dirty = true;
            }
            else if(to != index)
            {
                index = to;
                dirty = true;
            }
            else if(bn::keypad::a_pressed() && section == debug_section && can_do(index))
            {
                choice = shortcuts[index].choice;
                break;
            }
        }
        if(dirty)
        {
            bn::sound_items::sfx_select.play_optional(0.3);
        }
    }

    // Everything goes back on the next update, which also uses up the press
    // that closed the menu, so it isn't an attack or a dash.
    clear();
    header.clear();
    cursor.reset();
    bg.reset();
    dim_bg(0);
    menu_probe.screen = 0;
    bn::core::update();
    return choice;
}

}
