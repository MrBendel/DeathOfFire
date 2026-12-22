// The card workshop (docs/CARD_PROGRESSION.md, docs/art/CARD_IMPLEMENTATION_HANDOFF.md):
// at camp, look through your cards and train them.
//
//   Collection  every card you own, twelve to a page, each rarity of a kind
//               on its own. A opens a card, L/R turn the page, B leaves.
//               A mint arrow marks a card that can be enhanced, a gem one
//               with an attribute to awaken.
//   Card        the card large; its level and main stat (now -> next level),
//               growth meter and spares; its attributes as a row of icons;
//               and a list of commands under the card. L/R change card.
//     Icons     Right steps from the commands to the icons, and a pop-up
//               spells out the chosen one. An attribute that can be awakened
//               pulses; A spends the gems. Left or B goes back.
//     Enhance   hold A: spare copies of this same card fly in one after
//               another, faster and faster. Release to stop. It also stops
//               when the spares run out, at the top level, and on reaching
//               level 5 or 9 (an attribute to awaken). The last copy is
//               never used.
//     Fuse      two trained cards of a recipe make a card that can't drop.
//               Asks which first: both cards are used up. Only listed for
//               cards with a recipe.
//     Scrap     a spare copy for Embers. Asks first.
//
// One hand cursor does all the pointing, and the help bar along the bottom
// always says what A does there, or why it can't.
//
// The look follows Codex's workshop skin (scripts/build_card_workshop_ui.py).

#include "dof_scenes.h"

#include "bn_core.h"
#include "bn_keypad.h"
#include "bn_colors.h"
#include "bn_math.h"
#include "bn_string.h"
#include "bn_vector.h"
#include "bn_optional.h"
#include "bn_sprite_ptr.h"
#include "bn_sprite_tiles_ptr.h"
#include "bn_regular_bg_ptr.h"
#include "bn_bg_palettes.h"
#include "bn_sprite_palettes.h"
#include "bn_sprite_palette_item.h"
#include "bn_sprite_text_generator.h"
#include "bn_sprites.h"
#include "bn_sprite_tiles.h"
#include "bn_sound_items.h"

#include "bn_regular_bg_items_card_workshop_bg.h"
#include "bn_regular_bg_items_card_workshop_card_bg.h"
#include "bn_sprite_items_card_face.h"
#include "bn_sprite_items_card_icons.h"
#include "bn_sprite_items_card_bladesong.h"
#include "bn_sprite_items_card_ui_badges.h"
#include "bn_sprite_items_card_ui_hand.h"
#include "bn_sprite_items_card_ui_keys.h"
#include "bn_sprite_items_card_ui_meter.h"
#include "bn_sprite_items_card_ui_symbols.h"
#include "bn_sprite_items_card_ui_stats.h"
#include "bn_sprite_items_card_ui_bubble.h"
#include "bn_sprite_items_card_ui_pointer.h"
#include "bn_sprite_items_ember.h"

#include "dof_font.h"
#include "dof_cards.h"
#include "dof_card_art.h"
#include "dof_card_animation.h"

namespace dof
{

scene workshop_back = scene::title;
workshop_probe_t workshop_probe;

namespace
{
    using text_sprites = bn::vector<bn::sprite_ptr, 40>;

    constexpr int page_size = 12;
    constexpr int grid_columns = 6;

    enum class mode { collection, card, fuse, scrap };
    enum command : int { enhance, fuse, scrap, command_count };
    constexpr const char* command_names[command_count] = { "Enhance", "Fuse", "Scrap" };

    // The game font in other colours: dimmed for a command that can't be used,
    // and one per rarity to match the card faces.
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

    // What the main stat is called, in card_stat order.
    constexpr const char* stat_names[] = { "Run speed", "Dash speed", "Dash length", "Recharge", "Damage",
                                           "Critical", "Hearts", "Dodge", "Knife", "Embers" };

    // Frames of the keys and badges sheets.
    enum key : int { key_a, key_b, key_l, key_r };
    constexpr int enhance_badge = 0;
    constexpr int awaken_badge = 1;

    // Symbols sheet frames.
    constexpr int gem_symbol = 0;
    constexpr int spark_symbol = 1;
    constexpr int arrow_symbol = 2;

    // Stats sheet: an icon per card_stat, the same dimmed, then a small lock.
    constexpr int dim_stats = 10;
    constexpr int small_lock = 20;

    // Meter sheet frames: caps, then 0..8 px of mint, then 0..8 of lavender.
    constexpr int meter_segments = 12;
    constexpr int meter_x = -24;
    constexpr int meter_y = 1;

    // The windows are drawn in card_workshop_bg and card_workshop_card_bg.
    constexpr int big_x = -76;
    constexpr int big_y = -21;
    constexpr int spare_x = 98;
    constexpr int spare_y = -36;

    // The commands under the card.
    constexpr int row_x = -92;
    constexpr int row_gap = 12;
    constexpr int row_mid = 34;

    // The card's numbers, the attribute icons and the pop-up under them.
    constexpr int column_x = -28;
    constexpr int stat_x = -10;
    constexpr int chip_x = -18;
    constexpr int chip_gap = 29;
    constexpr int chip_y = 14;
    constexpr int chip_value_y = 28;
    constexpr int bubble_x = 41;
    constexpr int bubble_y = 43;

    constexpr int header_y = -67;
    constexpr int help_y = 66;

    // The collection's cards.
    constexpr int grid_x = -90;
    constexpr int grid_y = -36;
    constexpr int grid_gap_x = 36;
    constexpr int grid_gap_y = 43;

    // Holding a direction repeats it.
    constexpr int repeat_delay = 20;
    constexpr int repeat_gap = 6;

    // Enhance while held (handoff: 485, 430, 375... ms, 260 ms floor, plus
    // 160 ms after a level-up), in frames at 60 a second.
    constexpr int first_gap = 29;
    constexpr int gap_step = 3;
    constexpr int min_gap = 16;
    constexpr int level_up_extra = 10;
    constexpr int flight_frames = 12;


    const bn::sprite_item& icon_item(int kind)
    {
        return card_kind(kind).fusion_only ? bn::sprite_items::card_bladesong : bn::sprite_items::card_icons;
    }

    int icon_frame(int kind)
    {
        return card_kind(kind).fusion_only ? 0 : kind;
    }

    // "+13%" or "+2": a stat's number without its name, for tight spaces.
    bn::string<8> short_value(card_stat stat, int value)
    {
        bn::string<8> text = "+";
        text += bn::to_string<4>(value);
        if(stat != card_stat::max_hp)
        {
            text += "%";
        }
        return text;
    }

    bn::string<16> gems_text(int gems)
    {
        bn::string<16> text = bn::to_string<4>(gems);
        text += gems == 1 ? " gem" : " gems";
        return text;
    }

    bool can_enhance(card_id c)
    {
        return card_spares(c) > 0 && card_level(c) < card_max_level;
    }

    bool can_awaken(card_id c)
    {
        int next = card_next_milestone(c);
        return next && card_level(c) >= next && card_gems() >= card_awaken_cost(c, next);
    }

    bool has_recipe(card_id c)
    {
        return card_recipe(c.kind) != nullptr && ! card_kind(c.kind).fusion_only;
    }

    int partner_kind(card_id c)
    {
        const fusion_recipe* recipe = card_recipe(c.kind);
        return recipe->first_kind == c.kind ? recipe->second_kind : recipe->first_kind;
    }

    // Ease-out: fast at first, settling at the end (0..256).
    int ease_out(int t, int span)
    {
        int u = 256 - t * 256 / span;
        return 256 - u * u / 256;
    }
}

scene workshop_scene(save_data& save)
{
    scene back = workshop_back;
    workshop_back = scene::title;
    workshop_probe = workshop_probe_t();

    card_id list[max_owned_cards];
    int count = owned_card_list(list);
    if(count == 0)
    {
        return back;
    }

    bn::core::update();     // the last scene's sprite memory comes back

    bn::regular_bg_ptr bg = bn::regular_bg_items::card_workshop_bg.create_bg(8, 48);
    bn::bg_palettes::set_fade(bn::colors::black, 0);
    bn::sprite_palettes::set_fade(bn::colors::black, 0);

    font_palette dim_font(dim_shades);
    font_palette tier_fonts[card_tier_count] = {
        font_palette(tier_shades[0]), font_palette(tier_shades[1]), font_palette(tier_shades[2]),
        font_palette(tier_shades[3]), font_palette(tier_shades[4]) };
    bn::sprite_text_generator text(dof::sprite_font);
    text_sprites header;
    text_sprites info;
    text_sprites lines;
    text_sprites help;
    text_sprites rows_text;
    text_sprites grid_text;
    text_sprites grid_line;

    bn::vector<bn::sprite_ptr, 32> cards;          // faces and icons
    bn::vector<bn::sprite_ptr, 2> symbols;         // gem and ember in the header
    bn::vector<bn::sprite_ptr, 2> help_keys;       // A and B in the help bar
    bn::vector<bn::sprite_ptr, 2> header_keys;     // L and R around the title
    bn::vector<bn::sprite_ptr, page_size> badges;  // cards that can be trained
    bn::optional<bn::sprite_ptr> stat_icon;        // the main stat's
    bn::vector<bn::sprite_ptr, 5> chips;           // attribute icons
    bn::vector<bn::sprite_ptr, 5> locks;           // and their locks
    bn::vector<bn::sprite_ptr, 2> arrows;          // now -> next level
    bn::vector<bn::sprite_ptr, 4> bubble;          // the pop-up and its pointer
    text_sprites bubble_text;
    bn::sprite_ptr hand = bn::sprite_items::card_ui_hand.create_sprite(grid_x, grid_y);
    hand.set_z_order(-8);
    bn::fixed hand_x = grid_x;                     // where it is, gliding to...
    bn::fixed hand_y = grid_y;
    int hand_to_x = grid_x;                        // ...where it points
    int hand_to_y = grid_y;
    bn::vector<bn::sprite_ptr, meter_segments + 2> meter;
    bn::optional<bn::sprite_ptr> flyer;
    bn::vector<bn::sprite_ptr, 3> sparks;
    int spark_timer = 0;

    mode current = mode::collection;
    int selected = 0;
    int command_at = enhance;
    bool scrap_yes = true;          // Scrap's Yes / No
    bool chip_focus = false;        // Right: the attribute icons, with a pop-up
    int chip_at = 0;
    int chip_count = 0;
    int shine = 0;
    bool rebuild = true;            // whole screen: clear, then build next frame
    bool cleared = false;
    bool info_dirty = false;        // just the card screen's numbers
    int last_direction = 0;         // for repeating a held direction
    int repeat = 0;

    // Enhance in progress.
    bool holding = false;
    int hold_gap = first_gap;
    int hold_wait = 0;
    int flight = -1;                // frames into a copy's flight, -1 none
    int shown_level = 1;            // what the meter shows while a copy flies
    int shown_growth = 0;
    int target_level = 1;
    int target_growth = 0;
    int level_flash = 0;

    // Fuse: the partners on offer.
    card_id partners[card_tier_count];
    int partner_count = 0;
    int partner_at = 0;

    bn::string<40> note;            // news for the help bar, until the cursor moves

    auto card = [&]() { return list[selected]; };

    auto plain_text = [&]() { text.set_palette_item(dof::sprite_font.item().palette_item()); };
    auto color_text = [&](const font_palette& palette)
    {
        text.set_palette_item(bn::sprite_palette_item(palette.colors, bn::bpp_mode::BPP_4));
    };

    auto point_at = [&](int x, int y)
    {
        hand_to_x = x;
        hand_to_y = y;
    };

    auto make_card = [&](int x, int y, card_id c, int z, bn::fixed scale) -> bool
    {
        bn::optional<bn::sprite_ptr> face = bn::sprite_items::card_face.create_sprite_optional(x, y, c.tier);
        bn::optional<bn::sprite_ptr> icon = icon_item(c.kind).create_sprite_optional(x, y - int(scale), icon_frame(c.kind));
        if(! face || ! icon)
        {
            return false;
        }
        face->set_z_order(z + 1);
        icon->set_z_order(z);
        if(scale != 1)
        {
            face->set_scale(scale);
            icon->set_scale(scale);
        }
        cards.push_back(bn::move(*face));
        cards.push_back(bn::move(*icon));
        return true;
    };

    // The title, between L and R when they lead somewhere.
    auto draw_header = [&](const bn::string_view& title, bool shoulder_keys)
    {
        header.clear();
        header_keys.clear();
        text.set_left_alignment();
        int x = shoulder_keys ? -94 : -108;
        (void) text.generate_optional(x, header_y, title, header);
        if(shoulder_keys)
        {
            int right = x + text.width(title) + 12;
            if(auto l = bn::sprite_items::card_ui_keys.create_sprite_optional(-105, header_y, key_l))
            {
                header_keys.push_back(bn::move(*l));
            }
            if(auto r = bn::sprite_items::card_ui_keys.create_sprite_optional(right, header_y, key_r))
            {
                header_keys.push_back(bn::move(*r));
            }
        }
        (void) text.generate_optional(48, header_y, bn::to_string<6>(card_gems()), header);
        (void) text.generate_optional(90, header_y, bn::to_string<6>(save.embers), header);
    };

    auto header_symbols = [&]()
    {
        if(auto gem = bn::sprite_items::card_ui_symbols.create_sprite_optional(38, header_y, gem_symbol))
        {
            symbols.push_back(bn::move(*gem));
        }
        if(auto ember = bn::sprite_items::ember.create_sprite_optional(80, header_y))
        {
            symbols.push_back(bn::move(*ember));
        }
    };

    // The help bar: what A does here (or why it can't), and B on the right.
    auto draw_help = [&](const bn::string_view& line, bool a_works)
    {
        help.clear();
        help_keys.clear();
        plain_text();
        text.set_left_alignment();
        if(a_works)
        {
            if(auto a = bn::sprite_items::card_ui_keys.create_sprite_optional(-105, help_y, key_a))
            {
                help_keys.push_back(bn::move(*a));
            }
        }
        (void) text.generate_optional(a_works ? -94 : -108, help_y, line, help);
        if(auto b = bn::sprite_items::card_ui_keys.create_sprite_optional(74, help_y, key_b))
        {
            help_keys.push_back(bn::move(*b));
        }
        (void) text.generate_optional(84, help_y, "Back", help);
        workshop_probe.help_width = bn::max(workshop_probe.help_width, text.width(line) + (a_works ? 14 : 0));
    };

    auto draw_meter = [&]()
    {
        // Growth toward the next level, in whole pixels over the segments.
        int needed = card_growth_needed(shown_level);
        int px = shown_level >= card_max_level ? meter_segments * 8 :
                 bn::clamp(shown_growth * meter_segments * 8 / needed, 0, meter_segments * 8);
        int base = level_flash > 0 ? 11 : 2;
        for(int i = 0; i < meter.size(); ++i)
        {
            int frame;
            if(i == 0) frame = 0;
            else if(i == meter.size() - 1) frame = 1;
            else frame = base + bn::clamp(px - (i - 1) * 8, 0, 8);
            meter[i].set_tiles(bn::sprite_items::card_ui_meter.tiles_item(), frame);
        }
        workshop_probe.meter_pixels = px;
    };

    // Text, then a mint arrow, then more text: "Lv 5 -> 6".
    auto arrow_line = [&](int left_x, int y, const bn::string_view& left, const bn::string_view& right)
    {
        text.set_left_alignment();
        (void) text.generate_optional(left_x, y, left, info);
        int x = left_x + text.width(left) + 10;
        if(auto arrow = bn::sprite_items::card_ui_symbols.create_sprite_optional(x, y, arrow_symbol))
        {
            arrows.push_back(bn::move(*arrow));
        }
        (void) text.generate_optional(x + 10, y, right, info);
    };

    // The pop-up for the chosen attribute: what it does, and how to get it.
    auto draw_bubble = [&]()
    {
        bubble.clear();
        bubble_text.clear();
        if(! chip_focus || current != mode::card)
        {
            return;
        }
        card_id c = card();
        card_attribute attributes[5];
        int n = card_attributes(c, attributes);
        chip_at = bn::clamp(chip_at, 0, n - 1);
        const card_attribute& at = attributes[chip_at];

        for(int i = 0; i < 3; ++i)
        {
            // Three 64-pixel pieces, overlapping into a 144-pixel window.
            if(auto piece = bn::sprite_items::card_ui_bubble.create_sprite_optional(bubble_x + (i - 1) * 40, bubble_y, i))
            {
                piece->set_z_order(i == 1 ? -5 : -4);
                bubble.push_back(bn::move(*piece));
            }
        }
        if(auto tip = bn::sprite_items::card_ui_pointer.create_sprite_optional(chip_x + chip_at * chip_gap, bubble_y - 11))
        {
            tip->set_z_order(-6);
            bubble.push_back(bn::move(*tip));
        }

        bn::string<40> what;
        if(at.source)
        {
            what = "Lv";
            what += bn::to_string<4>(at.source);
            what += ": ";
        }
        what += card_trait_text(at.trait);
        text.set_center_alignment();
        (void) text.generate_optional(bubble_x, bubble_y, what, bubble_text);
        for(bn::sprite_ptr& sprite : bubble_text)
        {
            sprite.set_z_order(-7);
        }
        workshop_probe.popup_width = bn::max(workshop_probe.popup_width, text.width(what));
        workshop_probe.chip = chip_at;
    };

    auto command_ready = [&](int which) -> bool
    {
        card_id c = card();
        switch(which)
        {
        case enhance:
            return can_enhance(c);
        case fuse:
            if(has_recipe(c))
            {
                for(int t = 0; t < card_tier_count; ++t)
                {
                    card_id partner{ uint8_t(partner_kind(c)), uint8_t(t) };
                    if(card_count(partner) && can_fuse(c, partner))
                    {
                        return true;
                    }
                }
            }
            return false;
        default:
            return card_spares(c) > 0;
        }
    };

    // The commands on show: Fuse only for a card with a recipe.
    auto row_count = [&]() { return has_recipe(card()) ? 3 : 2; };
    auto row_of = [&](int which) { return which == scrap ? row_count() - 1 : which; };
    auto row_y = [&](int row, int rows) { return row_mid - (rows - 1) * row_gap / 2 + row * row_gap; };

    auto draw_rows = [&]()
    {
        rows_text.clear();
        text.set_left_alignment();
        if(current == mode::scrap)
        {
            (void) text.generate_optional(row_x, row_y(0, 2), "Yes", rows_text);
            (void) text.generate_optional(row_x, row_y(1, 2), "No", rows_text);
            return;
        }
        int rows = row_count();
        for(int which = 0; which < command_count; ++which)
        {
            bool ready = command_ready(which);
            workshop_probe.ready[which] = ready;
            if(which == fuse && rows < 3)
            {
                continue;
            }
            if(! ready)
            {
                color_text(dim_font);
            }
            (void) text.generate_optional(row_x, row_y(row_of(which), rows), command_names[which], rows_text);
            plain_text();
        }
        workshop_probe.rows = rows;
    };

    // Where the hand points on the card screen.
    auto point_hand = [&]()
    {
        if(current == mode::scrap)
        {
            point_at(row_x - 11, row_y(scrap_yes ? 0 : 1, 2));
        }
        else if(current == mode::fuse)
        {
            point_at(column_x - 2, 26 + bn::min(partner_at, 2) * 11);
        }
        else if(chip_focus)
        {
            point_at(chip_x + chip_at * chip_gap - 12, chip_y + 2);
        }
        else
        {
            point_at(row_x - 11, row_y(row_of(command_at), row_count()));
        }
    };

    // The help bar for wherever the hand is, unless there's news to tell.
    auto card_help = [&]()
    {
        card_id c = card();
        bn::string<40> line;
        bool works = false;
        if(! note.empty())
        {
            line = note;
        }
        else if(current == mode::scrap)
        {
            int embers = card_scrap_value(c.tier);
            line = "Scrap 1 for ";
            line += bn::to_string<4>(embers);
            line += embers == 1 ? " Ember?" : " Embers?";
            works = true;
        }
        else if(current == mode::fuse)
        {
            const fusion_recipe* recipe = card_recipe(c.kind);
            if(can_fuse(c, partners[partner_at]))
            {
                // The result keeps the stronger card's level.
                line = "Make ";
                line += card_kind(recipe->result_kind).name;
                line += " Lv";
                line += bn::to_string<4>(bn::max(card_level(c), card_level(partners[partner_at])));
                works = true;
            }
            else
            {
                line = "Both cards need Lv";
                line += bn::to_string<4>(recipe->min_level);
            }
        }
        else if(chip_focus)
        {
            card_attribute attributes[5];
            int n = card_attributes(c, attributes);
            const card_attribute& at = attributes[bn::clamp(chip_at, 0, n - 1)];
            int next = card_next_milestone(c);
            int cost = card_awaken_cost(c, at.source);
            if(! at.source)
            {
                line = "Always on";
            }
            else if(! at.locked)
            {
                line = "Awakened";
            }
            else if(next != at.source)
            {
                line = "Awaken Lv";
                line += bn::to_string<4>(next);
                line += " first";
            }
            else if(card_level(c) < at.source)
            {
                line = "Reach Lv";
                line += bn::to_string<4>(at.source);
                line += ", then ";
                line += gems_text(cost);
            }
            else if(card_gems() < cost)
            {
                line = "Needs ";
                line += gems_text(cost);
                line += ", have ";
                line += bn::to_string<6>(card_gems());
            }
            else
            {
                line = "Awaken for ";
                line += gems_text(cost);
                works = true;
            }
        }
        else if(command_at == enhance)
        {
            if(can_enhance(c))
            {
                line = "Hold to use spares";
                works = true;
            }
            else
            {
                line = card_level(c) >= card_max_level ? "Fully trained" : "No spares: find more";
            }
        }
        else if(command_at == fuse)
        {
            int other = partner_kind(c);
            bool owned = false;
            for(int t = 0; t < card_tier_count; ++t)
            {
                owned = owned || card_count(card_id{ uint8_t(other), uint8_t(t) });
            }
            line = owned ? "Fuse with " : "Needs a ";
            line += card_kind(other).name;
            works = owned;
        }
        else if(card_spares(c) > 0)
        {
            line = "Trade spares: ";
            line += bn::to_string<4>(card_scrap_value(c.tier));
            line += " each";
            works = true;
        }
        else
        {
            line = "Your last copy is kept";
        }
        draw_help(line, works);
    };

    auto draw_info = [&]()
    {
        info.clear();
        lines.clear();
        arrows.clear();
        card_id c = card();
        int level = shown_level;
        text.set_left_alignment();
        color_text(tier_fonts[c.tier]);
        (void) text.generate_optional(column_x, -46, card_tier_name(c.tier), info);
        plain_text();

        bn::string<16> now = "Lv ";
        now += bn::to_string<4>(level);
        card_stat stat = card_kind(c.kind).stat;
        bn::string<8> value = short_value(stat, card_main_value(c, level));
        (void) text.generate_optional(stat_x, -22, stat_names[int(stat)], info);
        if(level < card_max_level)
        {
            arrow_line(column_x, -34, now, bn::to_string<4>(level + 1));
            arrow_line(stat_x, -9, value, short_value(stat, card_main_value(c, level + 1)));
        }
        else
        {
            now += " max";
            (void) text.generate_optional(column_x, -34, now, info);
            (void) text.generate_optional(stat_x, -9, value, info);
        }

        text.set_center_alignment();
        bn::string<16> spares = "x";
        spares += bn::to_string<4>(card_spares(c));
        (void) text.generate_optional(spare_x, spare_y + 23, spares, info);

        if(current == mode::fuse)
        {
            text.set_left_alignment();
            (void) text.generate_optional(column_x, 14, "Uses up both cards", lines);
            // Up to three partners at a time; the list follows the hand.
            int first = bn::max(partner_at - 2, 0);
            for(int i = first; i < partner_count && i < first + 3; ++i)
            {
                color_text(tier_fonts[partners[i].tier]);
                (void) text.generate_optional(column_x + 10, 26 + (i - first) * 11, card_title(partners[i]), lines);
            }
            plain_text();
        }
        else
        {
            // Under each icon: its number, or the level that unlocks it.
            card_attribute attributes[5];
            int n = card_attributes(c, attributes);
            for(int i = 0; i < n; ++i)
            {
                bn::string<8> under;
                if(attributes[i].locked)
                {
                    under = "Lv";
                    under += bn::to_string<4>(attributes[i].source);
                    color_text(dim_font);
                }
                else
                {
                    under = short_value(attributes[i].trait.stat, attributes[i].trait.value);
                }
                (void) text.generate_optional(chip_x + i * chip_gap, chip_value_y, under, lines);
                plain_text();
            }
        }

        draw_bubble();
        card_help();
        point_hand();
        workshop_probe.level = level;
        workshop_probe.growth = shown_growth;
        workshop_probe.spares = card_spares(c);
        workshop_probe.gems = card_gems();
        workshop_probe.embers = save.embers;
        workshop_probe.chip_focus = chip_focus;
    };

    // The collection's line for the chosen card, and what A leads to.
    auto draw_grid_line = [&]()
    {
        card_id c = card();
        grid_line.clear();
        text.set_left_alignment();
        color_text(tier_fonts[c.tier]);
        bn::string<32> title = card_title(c);
        bn::string<32> progress = card_progress(c);
        int x = -(text.width(title) + 10 + text.width(progress)) / 2;
        (void) text.generate_optional(x, 43, title, grid_line);
        plain_text();
        (void) text.generate_optional(x + text.width(title) + 10, 43, progress, grid_line);
        draw_help(can_awaken(c) ? "Open: can awaken" : can_enhance(c) ? "Open: can enhance" : "Open", true);
        int at = selected % page_size;
        point_at(grid_x + (at % grid_columns) * grid_gap_x - 17, grid_y + (at / grid_columns) * grid_gap_y + 4);
        workshop_probe.kind = c.kind;
        workshop_probe.tier = c.tier;
        workshop_probe.selected = selected;
    };

    auto sync_shown = [&]()
    {
        shown_level = target_level = card_level(card());
        shown_growth = target_growth = card_growth(card());
    };

    auto open_card = [&]()
    {
        current = mode::card;
        command_at = enhance;
        chip_focus = false;
        chip_at = 0;
        sync_shown();
        note.clear();
        rebuild = true;
    };

    auto stop_hold = [&]()
    {
        holding = false;
        hold_gap = first_gap;
        hold_wait = 0;
    };

    // One spare copy leaves the pile for the card.
    auto offer = [&]() -> bool
    {
        card_id c = card();
        enhance_result result = enhance_card(c);
        if(! result.ok)
        {
            return false;
        }
        target_level = card_level(c);
        target_growth = card_growth(c);
        ++workshop_probe.offered;
        flight = 0;
        flyer.reset();
        if(auto f = bn::sprite_items::card_face.create_sprite_optional(spare_x, spare_y, c.tier))
        {
            f->set_z_order(4);      // under the text, so it stays readable
            flyer = bn::move(*f);
        }
        bn::sound_items::sfx_ember.play(0.5);
        if(result.levelled)
        {
            hold_wait += level_up_extra;
            note = "Level up!  Lv ";
            note += bn::to_string<4>(target_level);
        }
        else
        {
            note.clear();
        }
        if(result.milestone)
        {
            stop_hold();
            note = "Lv";
            note += bn::to_string<4>(card_next_milestone(c));
            note += " reached: press Right";
            ++workshop_probe.milestone_stops;
        }
        if(result.capped)
        {
            stop_hold();
            note = "Fully trained";
        }
        if(card_spares(c) == 0 && holding)
        {
            stop_hold();
            note = "No spare copies left";
        }
        return true;
    };

    fade_from_black(8);

    while(true)
    {
        ++shine;

        // ---- Build the screen (in two steps: drop, then draw next frame) ----
        if(rebuild && ! cleared)
        {
            header.clear();
            info.clear();
            lines.clear();
            help.clear();
            help_keys.clear();
            header_keys.clear();
            rows_text.clear();
            grid_text.clear();
            grid_line.clear();
            badges.clear();
            stat_icon.reset();
            cards.clear();
            symbols.clear();
            chips.clear();
            locks.clear();
            arrows.clear();
            bubble.clear();
            bubble_text.clear();
            meter.clear();
            flyer.reset();
            sparks.clear();
            cleared = true;
        }
        else if(rebuild)
        {
            rebuild = false;
            cleared = false;

            bg.set_item(current == mode::collection ? bn::regular_bg_items::card_workshop_bg :
                                                      bn::regular_bg_items::card_workshop_card_bg);
            if(current == mode::collection)
            {
                bn::string<24> title = "Cards";
                if(count > page_size)
                {
                    title += "  ";
                    title += bn::to_string<4>(selected / page_size + 1);
                    title += "/";
                    title += bn::to_string<4>((count + page_size - 1) / page_size);
                }
                draw_header(title, count > page_size);
                header_symbols();
                workshop_probe.badges = 0;
                int first = selected / page_size * page_size;
                text.set_center_alignment();
                for(int i = 0; i < page_size && first + i < count; ++i)
                {
                    card_id c = list[first + i];
                    int x = grid_x + (i % grid_columns) * grid_gap_x;
                    int y = grid_y + (i / grid_columns) * grid_gap_y;
                    make_card(x, y, list[first + i], 1, 1);
                    bn::string<8> lv = "Lv";
                    lv += bn::to_string<4>(card_level(c));
                    text.set_center_alignment();
                    (void) text.generate_optional(x, y + 21, lv, grid_text);
                    if(can_awaken(c) || can_enhance(c))
                    {
                        ++workshop_probe.badges;
                        if(auto badge = bn::sprite_items::card_ui_badges.create_sprite_optional(
                               x + 11, y - 11, can_awaken(c) ? awaken_badge : enhance_badge))
                        {
                            badge->set_z_order(-1);
                            badges.push_back(bn::move(*badge));
                        }
                    }
                }
                draw_grid_line();
            }
            else
            {
                draw_header(card_kind(card().kind).name, current == mode::card && count > 1);
                header_symbols();
                make_card(big_x, big_y, card(), 1, 2);
                make_card(spare_x, spare_y, card(), 1, 1);
                for(int i = 0; i < meter_segments + 2; ++i)
                {
                    int x = meter_x + (i == 0 ? 0 : i == meter_segments + 1 ? (meter_segments + 1) * 8 : i * 8);
                    if(auto s = bn::sprite_items::card_ui_meter.create_sprite_optional(x, meter_y, 2))
                    {
                        meter.push_back(bn::move(*s));
                    }
                }
                // The attributes as icons: dimmed with a lock until awakened.
                card_attribute attributes[5];
                chip_count = current == mode::fuse ? 0 : card_attributes(card(), attributes);
                for(int i = 0; i < chip_count; ++i)
                {
                    int x = chip_x + i * chip_gap;
                    int frame = int(attributes[i].trait.stat) + (attributes[i].locked ? dim_stats : 0);
                    if(auto icon = bn::sprite_items::card_ui_stats.create_sprite_optional(x, chip_y, frame))
                    {
                        chips.push_back(bn::move(*icon));
                    }
                    if(attributes[i].locked)
                    {
                        if(auto lock = bn::sprite_items::card_ui_stats.create_sprite_optional(x + 3, chip_y + 2, small_lock))
                        {
                            lock->set_z_order(-1);
                            locks.push_back(bn::move(*lock));
                        }
                    }
                }
                stat_icon = bn::sprite_items::card_ui_stats.create_sprite_optional(
                        column_x + 6, -16, int(card_kind(card().kind).stat));
                draw_meter();
                draw_rows();
                draw_info();
            }
            workshop_probe.mode = int(current);
            workshop_probe.kind = card().kind;
            workshop_probe.tier = card().tier;
            workshop_probe.selected = selected;
        }

        // ---- Input ----
        // A held direction repeats, as the cursor of a menu should.
        int direction = bn::keypad::left_held() ? 1 : bn::keypad::right_held() ? 2 :
                        bn::keypad::up_held() ? 3 : bn::keypad::down_held() ? 4 : 0;
        repeat = direction == last_direction ? repeat + 1 : 0;
        last_direction = direction;
        if(repeat && (repeat < repeat_delay || (repeat - repeat_delay) % repeat_gap))
        {
            direction = 0;
        }
        bool left = direction == 1, right = direction == 2, up = direction == 3, down = direction == 4;

        if(! rebuild)
        {
            if(current == mode::collection)
            {
                int page = selected / page_size;
                int moved = selected;
                if(left) moved = bn::max(selected - 1, 0);
                else if(right) moved = bn::min(selected + 1, count - 1);
                else if(up) moved = selected - grid_columns >= 0 ? selected - grid_columns : selected;
                else if(down) moved = bn::min(selected + grid_columns, count - 1);
                else if(bn::keypad::l_pressed()) moved = bn::max((page - 1) * page_size, 0);
                else if(bn::keypad::r_pressed()) moved = (page + 1) * page_size < count ? (page + 1) * page_size : selected;

                if(moved != selected)
                {
                    // The hand glides within a page; only a new page redraws.
                    selected = moved;
                    bn::sound_items::sfx_select.play(0.3);
                    if(selected / page_size != page)
                    {
                        rebuild = true;
                    }
                    else
                    {
                        draw_grid_line();
                    }
                }
                else if(bn::keypad::a_pressed())
                {
                    bn::sound_items::sfx_select.play(0.6);
                    open_card();
                }
                else if(bn::keypad::b_pressed())
                {
                    bn::sound_items::sfx_select.play(0.5);
                    fade_to_black(8);
                    return back;
                }
            }
            else if(current == mode::card && chip_focus)
            {
                // Picking an attribute: the pop-up follows the hand.
                int moved = chip_at;
                if(left && repeat == 0 && chip_at == 0) moved = -1;    // back to the commands
                else if(left) moved = bn::max(chip_at - 1, 0);
                else if(right) moved = bn::min(chip_at + 1, chip_count - 1);
                if(moved < 0 || bn::keypad::b_pressed())
                {
                    chip_focus = false;
                    note.clear();
                    bn::sound_items::sfx_select.play(0.3);
                    info_dirty = true;
                }
                else if(moved != chip_at)
                {
                    chip_at = moved;
                    note.clear();
                    bn::sound_items::sfx_select.play(0.3);
                    draw_bubble();
                    card_help();
                    point_hand();
                }
                else if(bn::keypad::a_pressed())
                {
                    // A on the attribute that's next and paid for awakens it.
                    card_attribute attributes[5];
                    card_attributes(card(), attributes);
                    int next = card_next_milestone(card());
                    if(attributes[chip_at].locked && attributes[chip_at].source == next && awaken_card(card()))
                    {
                        bn::sound_items::sfx_ember.play(0.8);
                        note = "Awakened Lv";
                        note += bn::to_string<4>(next);
                        note += " attribute!";
                        spark_timer = 30;
                        rebuild = true;
                    }
                    else
                    {
                        bn::sound_items::sfx_hurt.play(0.25);
                    }
                }
            }
            else if(current == mode::card)
            {
                if(holding && ! bn::keypad::a_held())
                {
                    stop_hold();      // the copy in flight still lands
                }

                if(! holding && flight < 0)
                {
                    int rows = row_count();
                    int row = row_of(command_at);
                    if(up || down)
                    {
                        row = (row + (up ? rows - 1 : 1)) % rows;
                        command_at = row == rows - 1 ? int(scrap) : row;
                        note.clear();
                        bn::sound_items::sfx_select.play(0.3);
                        card_help();
                        point_hand();
                    }
                    else if(right && chip_count > 0)
                    {
                        // Straight to the attribute that's ready, if there is one.
                        chip_focus = true;
                        chip_at = 0;
                        card_attribute attributes[5];
                        int n = card_attributes(card(), attributes);
                        for(int i = 0; i < n; ++i)
                        {
                            if(can_awaken(card()) && attributes[i].source == card_next_milestone(card()))
                            {
                                chip_at = i;
                            }
                        }
                        note.clear();
                        bn::sound_items::sfx_select.play(0.3);
                        info_dirty = true;
                    }
                    else if(bn::keypad::l_pressed() || bn::keypad::r_pressed())
                    {
                        selected = bn::keypad::l_pressed() ? (selected + count - 1) % count : (selected + 1) % count;
                        bn::sound_items::sfx_select.play(0.3);
                        open_card();
                    }
                    else if(bn::keypad::b_pressed())
                    {
                        current = mode::collection;
                        rebuild = true;
                    }
                }

                if(bn::keypad::a_pressed() && ! holding && flight < 0)
                {
                    if(command_at == enhance)
                    {
                        if(can_enhance(card()))
                        {
                            holding = true;
                            hold_gap = first_gap;
                            hold_wait = hold_gap;
                            offer();
                            ++workshop_probe.holds;
                            info_dirty = true;
                        }
                        else
                        {
                            bn::sound_items::sfx_hurt.play(0.25);     // the help bar says why
                        }
                    }
                    else if(command_at == fuse)
                    {
                        partner_count = 0;
                        partner_at = 0;
                        for(int t = card_tier_count - 1; t >= 0; --t)
                        {
                            card_id p{ uint8_t(partner_kind(card())), uint8_t(t) };
                            if(card_count(p))
                            {
                                partners[partner_count++] = p;
                            }
                        }
                        for(int i = partner_count - 1; i >= 0; --i)
                        {
                            if(can_fuse(card(), partners[i]))
                            {
                                partner_at = i;     // start on one that works
                            }
                        }
                        if(partner_count == 0)
                        {
                            bn::sound_items::sfx_hurt.play(0.25);
                        }
                        else
                        {
                            current = mode::fuse;
                            note.clear();
                            rebuild = true;
                        }
                    }
                    else
                    {
                        if(card_spares(card()) > 0)
                        {
                            current = mode::scrap;
                            scrap_yes = true;
                            note.clear();
                            rebuild = true;
                        }
                        else
                        {
                            bn::sound_items::sfx_hurt.play(0.25);
                        }
                    }
                }
            }
            else if(current == mode::fuse)
            {
                if(up && partner_at > 0)
                {
                    --partner_at;
                    info_dirty = true;
                }
                else if(down && partner_at < partner_count - 1)
                {
                    ++partner_at;
                    info_dirty = true;
                }
                else if(bn::keypad::b_pressed())
                {
                    current = mode::card;
                    note.clear();
                    rebuild = true;
                }
                else if(bn::keypad::a_pressed())
                {
                    card_id partner = partners[partner_at];
                    if(can_fuse(card(), partner))
                    {
                        card_id made = fuse_cards(card(), partner);
                        bn::sound_items::sfx_ember.play(1);
                        count = owned_card_list(list);
                        for(int i = 0; i < count; ++i)
                        {
                            if(list[i].kind == made.kind && list[i].tier == made.tier)
                            {
                                selected = i;
                            }
                        }
                        open_card();
                        note = "Made ";
                        note += card_kind(made.kind).name;
                        note += "!";
                        spark_timer = 40;
                    }
                    else
                    {
                        bn::sound_items::sfx_hurt.play(0.25);
                    }
                }
            }
            else    // scrap: confirm
            {
                if(up || down)
                {
                    scrap_yes = ! scrap_yes;
                    bn::sound_items::sfx_select.play(0.3);
                    point_hand();
                }
                else if(bn::keypad::a_pressed() && scrap_yes)
                {
                    int embers = card_scrap_value(card().tier);
                    if(spend_spare(card()))
                    {
                        save.embers += embers;
                        store_save(save);
                        bn::sound_items::sfx_ember.play(0.6);
                        note = "+";
                        note += bn::to_string<4>(embers);
                        note += embers == 1 ? " Ember" : " Embers";
                    }
                    current = mode::card;
                    rebuild = true;
                }
                else if(bn::keypad::b_pressed() || bn::keypad::a_pressed())
                {
                    current = mode::card;
                    note.clear();
                    rebuild = true;
                }
            }
        }

        // ---- Enhance: the stream while A is held, and the copy in flight ----
        if(current == mode::card && ! rebuild)
        {
            // The gap counts from one copy leaving to the next, flight included.
            if(holding && hold_wait > 0)
            {
                --hold_wait;
            }
            if(holding && flight < 0 && hold_wait <= 0)
            {
                hold_gap = bn::max(hold_gap - gap_step, min_gap);
                hold_wait = hold_gap;
                if(! offer())
                {
                    stop_hold();
                }
                info_dirty = true;
            }

            if(flight >= 0)
            {
                ++flight;
                int t = ease_out(bn::min(flight, flight_frames), flight_frames);
                if(flyer)
                {
                    int x = spare_x + (big_x - spare_x) * t / 256;
                    int y = spare_y + (big_y - spare_y) * t / 256 - (128 - bn::abs(t - 128)) / 10;
                    flyer->set_position(x, y);
                    flyer->set_scale(bn::fixed(1) + bn::fixed(t) / 512);
                }
                if(flight >= flight_frames)
                {
                    // Landed: the meter catches up, the card pulses.
                    flight = -1;
                    flyer.reset();
                    if(target_level > shown_level)
                    {
                        level_flash = 20;
                    }
                    shown_level = target_level;
                    shown_growth = target_growth;
                    spark_timer = 14;
                    info_dirty = true;
                }
            }

            if(level_flash > 0 && --level_flash == 0)
            {
                draw_meter();
            }
        }

        // Sparks around the big card after a landing or an awakening.
        if(spark_timer > 0 && current != mode::collection && ! rebuild)
        {
            if(sparks.empty())
            {
                for(int i = 0; i < 3; ++i)
                {
                    if(auto s = bn::sprite_items::card_ui_symbols.create_sprite_optional(big_x, big_y, spark_symbol))
                    {
                        s->set_z_order(-3);
                        sparks.push_back(bn::move(*s));
                    }
                }
            }
            int age = 30 - spark_timer;
            for(int i = 0; i < sparks.size(); ++i)
            {
                int dx = (i - 1) * (20 + age / 2);
                int dy = -12 - age / 3 - (i == 1 ? 10 : 0);
                sparks[i].set_position(big_x + dx, big_y + dy);
            }
            // The big card pulses on arrival.
            bn::fixed pulse = spark_timer > 8 ? bn::fixed(2) + bn::fixed(spark_timer - 8) / 64 : bn::fixed(2);
            if(cards.size() >= 2)
            {
                cards[0].set_scale(pulse);
                cards[1].set_scale(pulse);
            }
            if(--spark_timer == 0)
            {
                sparks.clear();
                if(cards.size() >= 2)
                {
                    cards[0].set_scale(2);
                    cards[1].set_scale(2);
                }
            }
        }

        if(info_dirty && ! rebuild)
        {
            info_dirty = false;
            draw_info();
            draw_meter();
            // Spares, gems or level changed: a command may have become usable
            // or not. Redraw them only then, to keep sprite memory steady.
            for(int which = 0; which < command_count && current == mode::card; ++which)
            {
                if(int(command_ready(which)) != workshop_probe.ready[which])
                {
                    draw_rows();
                    break;
                }
            }
        }

        // An attribute that can be awakened pulses between dim and lit.
        if(current == mode::card && ! rebuild && (shine & 15) == 0)
        {
            card_attribute attributes[5];
            int n = bn::min(card_attributes(card(), attributes), chips.size());
            bool ready = can_awaken(card());
            workshop_probe.awaken_ready = ready;
            for(int i = 0; ready && i < n; ++i)
            {
                if(attributes[i].locked && attributes[i].source == card_next_milestone(card()))
                {
                    int lit = (shine & 16) ? 0 : dim_stats;
                    chips[i].set_tiles(bn::sprite_items::card_ui_stats.tiles_item(), int(attributes[i].trait.stat) + lit);
                }
            }
        }

        // The hand glides to where it points and bobs there.
        hand_x += (hand_to_x - hand_x) / 2;
        hand_y += (hand_to_y - hand_y) / 2;
        int bob = (shine >> 3) & 3;
        hand.set_position(hand_x + (bob == 3 ? 1 : bob), hand_y);

        // Rarity shine: Rare and better cards glint now and then.
        for(int i = 0; i + 1 < cards.size(); i += 2)
        {
            int tier = current == mode::collection ? list[selected / page_size * page_size + i / 2].tier : card().tier;
            set_card_frame(cards[i], bn::sprite_items::card_face.tiles_item(), card_art::frame(tier, shine));
        }

        workshop_probe.holding = holding;
        workshop_probe.flight = flight;
        workshop_probe.button = command_at;
        workshop_probe.free_tiles = bn::sprite_tiles::available_tiles_count();
        workshop_probe.free_sprites = bn::sprites::available_items_count();
        bn::core::update();
    }
}

}
