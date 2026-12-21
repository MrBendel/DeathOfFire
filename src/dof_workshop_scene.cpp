// The card workshop (docs/CARD_PROGRESSION.md, docs/art/CARD_IMPLEMENTATION_HANDOFF.md):
// at camp, look through your cards and train them.
//
//   Collection  every card you own, twelve to a page, each rarity of a kind
//               on its own. A opens a card, L/R turn the page, B leaves.
//   Card        the card large, its level and main stat (now -> next level),
//               growth meter and spares; its attributes as a row of icons
//               (Up picks one and a pop-up spells it out; A on a ready one
//               awakens it); and four actions:
//     Enhance   hold A: spare copies of this same card fly in one after
//               another, faster and faster. Release to stop. It also stops
//               when the spares run out, at the top level, and on reaching
//               level 5 or 9 (an attribute to awaken). The last copy is
//               never used.
//     Awaken    spend gems on the level-5 or level-9 attribute. Never automatic.
//     Fuse      two trained cards of a recipe make a card that can't drop.
//               Shows the result and asks first: both cards are used up.
//     Scrap     a spare copy for Embers. Asks first.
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
#include "bn_sprite_text_generator.h"
#include "bn_sprites.h"
#include "bn_sprite_tiles.h"
#include "bn_sound_items.h"

#include "bn_regular_bg_items_card_workshop_bg.h"
#include "bn_sprite_items_card_face.h"
#include "bn_sprite_items_card_icons.h"
#include "bn_sprite_items_card_bladesong.h"
#include "bn_sprite_items_card_ui_buttons.h"
#include "bn_sprite_items_card_ui_meter.h"
#include "bn_sprite_items_card_ui_select.h"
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
    enum button : int { enhance, awaken, fuse, scrap, button_count };
    constexpr const char* button_names[button_count] = { "Enhance", "Awaken", "Fuse", "Scrap" };

    // Symbols sheet frames.
    constexpr int gem_symbol = 0;
    constexpr int spark_symbol = 1;
    constexpr int arrow_symbol = 2;

    // Stats sheet: an icon per card_stat, the same dimmed, then a small lock.
    constexpr int dim_stats = 10;
    constexpr int small_lock = 20;

    // Meter sheet frames: caps, then 0..8 px of mint, then 0..8 of lavender.
    constexpr int meter_segments = 12;
    constexpr int meter_x = -40;
    constexpr int meter_y = -12;

    // Where the big card and the spare pile sit on the card screen.
    constexpr int big_x = -84;
    constexpr int big_y = -22;
    constexpr int spare_x = 98;
    constexpr int spare_y = -38;

    // The right-hand column, the attribute icons and the pop-up under them.
    // Text sits 4 pixels below a box's middle: the font draws its letters
    // in the top of 16-pixel cells.
    constexpr int column_x = -44;
    constexpr int chip_x = -36;
    constexpr int chip_gap = 30;
    constexpr int chip_y = 6;
    constexpr int chip_value_y = 22;
    constexpr int bubble_y = 41;
    constexpr int message_y = 42;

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

    bn::sprite_text_generator text(dof::sprite_font);
    text_sprites header;
    text_sprites info;
    text_sprites lines;
    text_sprites message;
    text_sprites labels;
    text_sprites grid_text;

    bn::vector<bn::sprite_ptr, 32> cards;          // faces and icons
    bn::vector<bn::sprite_ptr, 2> symbols;         // gem and ember in the header
    bn::vector<bn::sprite_ptr, 8> chrome;          // the buttons
    bn::vector<bn::sprite_ptr, 8> chips;           // attribute icons and their locks
    bn::vector<bn::sprite_ptr, 2> arrows;          // now -> next level
    bn::vector<bn::sprite_ptr, 4> bubble;          // the pop-up and its pointer
    text_sprites bubble_text;
    bn::optional<bn::sprite_ptr> ring;             // the chosen card in the grid
    bn::optional<bn::sprite_ptr> pointer;          // the chosen fusion partner
    bn::vector<bn::sprite_ptr, meter_segments + 2> meter;
    bn::optional<bn::sprite_ptr> flyer;
    bn::vector<bn::sprite_ptr, 3> sparks;
    int spark_timer = 0;

    mode current = mode::collection;
    int selected = 0;
    int button_at = enhance;
    bool chip_focus = false;        // Up: the attribute icons, with a pop-up
    int chip_at = 0;
    int chip_count = 0;
    int shine = 0;
    bool rebuild = true;            // whole screen: clear, then build next frame
    bool cleared = false;
    bool info_dirty = false;        // just the card screen's numbers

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

    bn::string<40> note;            // the card screen's message line

    auto card = [&]() { return list[selected]; };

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

    auto draw_header = [&](const char* title)
    {
        header.clear();
        // The font draws letters in the top of its 16-pixel cells, so text
        // sits 4 pixels below a box's middle to look centred in it.
        text.set_left_alignment();
        (void) text.generate_optional(-110, -66, title, header);
        (void) text.generate_optional(42, -66, bn::to_string<6>(card_gems()), header);
        (void) text.generate_optional(88, -66, bn::to_string<6>(save.embers), header);
    };

    auto header_symbols = [&]()
    {
        if(auto gem = bn::sprite_items::card_ui_symbols.create_sprite_optional(32, -67, gem_symbol))
        {
            symbols.push_back(bn::move(*gem));
        }
        if(auto ember = bn::sprite_items::ember.create_sprite_optional(78, -67))
        {
            symbols.push_back(bn::move(*ember));
        }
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
    auto arrow_line = [&](int y, const bn::string_view& left, const bn::string_view& right)
    {
        text.set_left_alignment();
        (void) text.generate_optional(column_x, y, left, info);
        int x = column_x + text.width(left) + 10;
        if(auto arrow = bn::sprite_items::card_ui_symbols.create_sprite_optional(x, y - 1, arrow_symbol))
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
            if(auto piece = bn::sprite_items::card_ui_bubble.create_sprite_optional(-64 + i * 64, bubble_y, i))
            {
                piece->set_z_order(-4);
                bubble.push_back(bn::move(*piece));
            }
        }
        if(auto tip = bn::sprite_items::card_ui_pointer.create_sprite_optional(chip_x + chip_at * chip_gap, bubble_y - 13))
        {
            tip->set_z_order(-5);
            bubble.push_back(bn::move(*tip));
        }

        bn::string<40> what;
        bn::string<40> how;
        if(! at.source)
        {
            what = card_tier_name(c.tier);
            what += ": ";
            what += card_trait_text(at.trait);
            how = "Always on";
        }
        else
        {
            what = "Lv";
            what += bn::to_string<4>(at.source);
            what += ": ";
            what += card_trait_text(at.trait);
            int next = card_next_milestone(c);
            int cost = card_awaken_cost(c, at.source);
            if(! at.locked)
            {
                how = "Awakened";
            }
            else if(next != at.source)
            {
                how = "Awaken Lv";
                how += bn::to_string<4>(next);
                how += " first";
            }
            else if(card_level(c) < at.source)
            {
                how = "Reach Lv";
                how += bn::to_string<4>(at.source);
                how += ", then ";
                how += bn::to_string<4>(cost);
                how += cost == 1 ? " gem" : " gems";
            }
            else if(card_gems() < cost)
            {
                how = "Needs ";
                how += bn::to_string<4>(cost);
                how += cost == 1 ? " gem" : " gems";
                how += ": elites, bosses";
            }
            else
            {
                how = "A: awaken for ";
                how += bn::to_string<4>(cost);
                how += cost == 1 ? " gem" : " gems";
            }
        }
        text.set_center_alignment();
        (void) text.generate_optional(0, bubble_y - 4, what, bubble_text);
        (void) text.generate_optional(0, bubble_y + 6, how, bubble_text);
        for(bn::sprite_ptr& sprite : bubble_text)
        {
            sprite.set_z_order(-6);
        }
        workshop_probe.chip = chip_at;
    };

    auto draw_info = [&]()
    {
        info.clear();
        lines.clear();
        message.clear();
        arrows.clear();
        card_id c = card();
        int level = shown_level;
        text.set_left_alignment();
        (void) text.generate_optional(column_x, -50, card_kind(c.kind).name, info);

        bn::string<8> now = "Lv ";
        now += bn::to_string<4>(level);
        card_stat stat = card_kind(c.kind).stat;
        if(level < card_max_level)
        {
            arrow_line(-37, now, bn::to_string<4>(level + 1));
            arrow_line(-24, short_value(stat, card_main_value(c, level)), card_effect_at(c, level + 1));
        }
        else
        {
            now += "  top level";
            (void) text.generate_optional(column_x, -37, now, info);
            (void) text.generate_optional(column_x, -24, card_effect_at(c, level), info);
        }

        text.set_center_alignment();
        bn::string<8> spares = "x";
        spares += bn::to_string<4>(card_spares(c));
        (void) text.generate_optional(spare_x, spare_y + 24, spares, info);

        if(current == mode::fuse)
        {
            const fusion_recipe* recipe = card_recipe(c.kind);
            text.set_left_alignment();
            // The result keeps the stronger card's level.
            bn::string<40> made = "Makes ";
            made += card_kind(recipe->result_kind).name;
            made += " Lv";
            made += bn::to_string<4>(bn::max(card_level(c), card_level(partners[partner_at])));
            (void) text.generate_optional(column_x, 6, made, lines);
            if(pointer)
            {
                pointer->set_position(column_x - 8, 18 + partner_at * 11);
            }
            for(int i = 0; i < partner_count && i < 2; ++i)
            {
                bn::string<40> row = card_title(partners[i]);
                row += "  Lv ";
                row += bn::to_string<4>(card_level(partners[i]));
                (void) text.generate_optional(column_x, 18 + i * 11, row, lines);
            }
        }
        else
        {
            // Under each icon: its number, or the level that unlocks it.
            card_attribute attributes[5];
            int n = card_attributes(c, attributes);
            text.set_center_alignment();
            for(int i = 0; i < n; ++i)
            {
                bn::string<8> value;
                if(attributes[i].locked)
                {
                    value = "Lv";
                    value += bn::to_string<4>(attributes[i].source);
                }
                else
                {
                    value = short_value(attributes[i].trait.stat, attributes[i].trait.value);
                }
                (void) text.generate_optional(chip_x + i * chip_gap, chip_value_y, value, lines);
            }
        }

        // The message line gives way to the pop-up.
        if(! (chip_focus && current == mode::card))
        {
            text.set_center_alignment();
            (void) text.generate_optional(0, message_y, note, message);
        }
        draw_bubble();
        workshop_probe.level = level;
        workshop_probe.growth = shown_growth;
        workshop_probe.spares = card_spares(c);
        workshop_probe.gems = card_gems();
        workshop_probe.embers = save.embers;
        workshop_probe.chip_focus = chip_focus;
    };

    auto action_ready = [&](int b) -> bool
    {
        card_id c = card();
        switch(b)
        {
        case enhance:
            return card_spares(c) > 0 && card_level(c) < card_max_level;
        case awaken:
        {
            int next = card_next_milestone(c);
            return next && card_level(c) >= next && card_gems() >= card_awaken_cost(c, next);
        }
        case fuse:
            return card_recipe(c.kind) != nullptr && ! card_kind(c.kind).fusion_only;
        default:
            return card_spares(c) > 0;
        }
    };

    // A button that can't be used looks dark even when chosen; the chosen
    // one keeps a lavender rim so the cursor still shows.
    auto button_style = [&](int b) -> int
    {
        bool chosen = b == button_at;
        return action_ready(b) ? (chosen ? (b == enhance ? 1 : 2) : 0) : (chosen ? 4 : 3);
    };

    auto draw_buttons = [&]()
    {
        labels.clear();
        chrome.clear();
        text.set_center_alignment();
        for(int b = 0; b < button_count; ++b)
        {
            int x = -87 + b * 58;
            int style = button_style(b);
            workshop_probe.button_styles[b] = style;
            for(int half = 0; half < 2; ++half)
            {
                if(auto s = bn::sprite_items::card_ui_buttons.create_sprite_optional(x - 12 + half * 24, 66, style * 2 + half))
                {
                    s->set_z_order(2);
                    chrome.push_back(bn::move(*s));
                }
            }
            (void) text.generate_optional(x, 66, button_names[b], labels);
        }
    };

    auto default_note = [&]()
    {
        card_id c = card();
        int next = card_next_milestone(c);
        if(next && card_level(c) >= next)
        {
            note = "Awaken Lv";
            note += bn::to_string<4>(next);
            note += " for ";
            note += bn::to_string<4>(card_awaken_cost(c, next));
            note += card_awaken_cost(c, next) == 1 ? " gem" : " gems";
        }
        else if(card_spares(c) > 0 && card_level(c) < card_max_level)
        {
            note = "Hold A to Enhance";
        }
        else if(card_level(c) >= card_max_level)
        {
            note = "Fully trained";
        }
        else
        {
            note = "Find more copies on runs";
        }
    };

    auto sync_shown = [&]()
    {
        shown_level = target_level = card_level(card());
        shown_growth = target_growth = card_growth(card());
    };

    auto open_card = [&]()
    {
        current = mode::card;
        button_at = enhance;
        chip_focus = false;
        chip_at = 0;
        sync_shown();
        default_note();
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
            note = "Hold A to Enhance";
        }
        if(result.milestone)
        {
            stop_hold();
            note = "Lv";
            note += bn::to_string<4>(card_next_milestone(c));
            note += " reached: Awaken it with gems";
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
            message.clear();
            labels.clear();
            grid_text.clear();
            cards.clear();
            chrome.clear();
            symbols.clear();
            chips.clear();
            arrows.clear();
            bubble.clear();
            bubble_text.clear();
            ring.reset();
            pointer.reset();
            meter.clear();
            flyer.reset();
            sparks.clear();
            cleared = true;
        }
        else if(rebuild)
        {
            rebuild = false;
            cleared = false;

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
                draw_header(title.c_str());
                header_symbols();
                int first = selected / page_size * page_size;
                text.set_center_alignment();
                for(int i = 0; i < page_size && first + i < count; ++i)
                {
                    card_id c = list[first + i];
                    int x = -90 + (i % grid_columns) * 36;
                    int y = -34 + (i / grid_columns) * 46;
                    if(first + i == selected)
                    {
                        ring = bn::sprite_items::card_ui_select.create_sprite_optional(x, y);
                        if(ring)
                        {
                            ring->set_z_order(3);
                        }
                    }
                    make_card(x, y, list[first + i], 1, 1);
                    bn::string<8> lv = "Lv";
                    lv += bn::to_string<4>(card_level(c));
                    (void) text.generate_optional(x, y + 22, lv, grid_text);
                }
                bn::string<48> line = card_title(card());
                line += "  ";
                line += card_progress(card());
                (void) text.generate_optional(0, 52, line, grid_text);
                (void) text.generate_optional(0, 66, "A: open  L/R: page  B: back", grid_text);
            }
            else
            {
                // The rarity goes in the header, the kind's name by the card.
                bn::string<24> title = current == mode::fuse ? "Fuse" : current == mode::scrap ? "Scrap" : "Enhance";
                title += "  ";
                title += card_tier_name(card().tier);
                draw_header(title.c_str());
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
                            chips.push_back(bn::move(*lock));
                        }
                    }
                }
                if(chip_focus && chip_count)
                {
                    ring = bn::sprite_items::card_ui_select.create_sprite_optional(chip_x + chip_at * chip_gap, chip_y + 6);
                    if(ring)
                    {
                        ring->set_z_order(3);
                    }
                }
                if(current == mode::fuse)
                {
                    pointer = bn::sprite_items::card_ui_symbols.create_sprite_optional(column_x - 8, 18, arrow_symbol);
                }
                draw_meter();
                draw_info();
                draw_buttons();
            }
            workshop_probe.mode = int(current);
            workshop_probe.kind = card().kind;
            workshop_probe.tier = card().tier;
            workshop_probe.selected = selected;
        }

        // ---- Input ----
        if(! rebuild)
        {
            if(current == mode::collection)
            {
                int page = selected / page_size;
                int moved = selected;
                if(bn::keypad::left_pressed()) moved = bn::max(selected - 1, 0);
                else if(bn::keypad::right_pressed()) moved = bn::min(selected + 1, count - 1);
                else if(bn::keypad::up_pressed()) moved = selected - grid_columns >= 0 ? selected - grid_columns : selected;
                else if(bn::keypad::down_pressed()) moved = bn::min(selected + grid_columns, count - 1);
                else if(bn::keypad::l_pressed()) moved = bn::max((page - 1) * page_size, 0);
                else if(bn::keypad::r_pressed()) moved = (page + 1) * page_size < count ? (page + 1) * page_size : selected;

                if(moved != selected)
                {
                    selected = moved;
                    bn::sound_items::sfx_select.play(0.3);
                    rebuild = true;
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
                // Picking an attribute: the pop-up follows the ring.
                int moved = chip_at;
                if(bn::keypad::left_pressed()) moved = bn::max(chip_at - 1, 0);
                else if(bn::keypad::right_pressed()) moved = bn::min(chip_at + 1, chip_count - 1);
                if(moved != chip_at)
                {
                    chip_at = moved;
                    bn::sound_items::sfx_select.play(0.3);
                    if(ring)
                    {
                        ring->set_x(chip_x + chip_at * chip_gap);
                    }
                    draw_bubble();
                }
                else if(bn::keypad::down_pressed() || bn::keypad::b_pressed())
                {
                    chip_focus = false;
                    ring.reset();
                    info_dirty = true;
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
                    int moved = button_at;
                    if(bn::keypad::left_pressed()) moved = (button_at + button_count - 1) % button_count;
                    else if(bn::keypad::right_pressed()) moved = (button_at + 1) % button_count;
                    if(moved != button_at)
                    {
                        button_at = moved;
                        bn::sound_items::sfx_select.play(0.3);
                        draw_buttons();
                    }
                    else if(bn::keypad::up_pressed() && chip_count > 0)
                    {
                        chip_focus = true;
                        chip_at = 0;
                        bn::sound_items::sfx_select.play(0.3);
                        ring = bn::sprite_items::card_ui_select.create_sprite_optional(chip_x, chip_y + 6);
                        if(ring)
                        {
                            ring->set_z_order(3);
                        }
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
                    if(button_at == enhance)
                    {
                        if(action_ready(enhance))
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
                            bn::sound_items::sfx_hurt.play(0.25);
                            note = card_level(card()) >= card_max_level ? "Fully trained" : "No spare copies to use";
                            info_dirty = true;
                        }
                    }
                    else if(button_at == awaken)
                    {
                        int next = card_next_milestone(card());
                        if(awaken_card(card()))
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
                            if(! next) note = "All attributes awakened";
                            else if(card_level(card()) < next)
                            {
                                note = "Reach Lv";
                                note += bn::to_string<4>(next);
                                note += " first";
                            }
                            else
                            {
                                note = "Need ";
                                note += bn::to_string<4>(card_awaken_cost(card(), next));
                                note += " gems: elites and bosses";
                            }
                            info_dirty = true;
                        }
                    }
                    else if(button_at == fuse)
                    {
                        const fusion_recipe* recipe = card_recipe(card().kind);
                        partner_count = 0;
                        partner_at = 0;
                        if(recipe && ! card_kind(card().kind).fusion_only)
                        {
                            int other = recipe->first_kind == card().kind ? recipe->second_kind : recipe->first_kind;
                            for(int t = card_tier_count - 1; t >= 0; --t)
                            {
                                card_id p{ uint8_t(other), uint8_t(t) };
                                if(card_count(p))
                                {
                                    partners[partner_count++] = p;
                                }
                            }
                        }
                        if(! recipe || card_kind(card().kind).fusion_only)
                        {
                            bn::sound_items::sfx_hurt.play(0.25);
                            note = "No fusion for this card yet";
                            info_dirty = true;
                        }
                        else if(partner_count == 0)
                        {
                            bn::sound_items::sfx_hurt.play(0.25);
                            note = "Needs a ";
                            note += card_kind(recipe->first_kind == card().kind ? recipe->second_kind : recipe->first_kind).name;
                            info_dirty = true;
                        }
                        else
                        {
                            current = mode::fuse;
                            note = "Both are used up.  A: fuse  B: back";
                            rebuild = true;
                        }
                    }
                    else
                    {
                        if(card_spares(card()) > 0)
                        {
                            current = mode::scrap;
                            note = "Scrap 1 for ";
                            note += bn::to_string<4>(card_scrap_value(card().tier));
                            note += card_scrap_value(card().tier) == 1 ? " Ember?" : " Embers?";
                            note += "  A: yes  B: no";
                            rebuild = true;
                        }
                        else
                        {
                            bn::sound_items::sfx_hurt.play(0.25);
                            note = "Your last copy is kept";
                            info_dirty = true;
                        }
                    }
                }
            }
            else if(current == mode::fuse)
            {
                if(bn::keypad::up_pressed() && partner_at > 0)
                {
                    --partner_at;
                    info_dirty = true;
                }
                else if(bn::keypad::down_pressed() && partner_at < bn::min(partner_count, 3) - 1)
                {
                    ++partner_at;
                    info_dirty = true;
                }
                else if(bn::keypad::b_pressed())
                {
                    current = mode::card;
                    default_note();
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
                        note += card_title(made);
                        note += "!";
                        spark_timer = 40;
                    }
                    else
                    {
                        bn::sound_items::sfx_hurt.play(0.25);
                        const fusion_recipe* recipe = card_recipe(card().kind);
                        note = "Both need Lv ";
                        note += bn::to_string<4>(recipe ? recipe->min_level : 5);
                        info_dirty = true;
                    }
                }
            }
            else    // scrap: confirm
            {
                if(bn::keypad::a_pressed())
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
                else if(bn::keypad::b_pressed())
                {
                    current = mode::card;
                    default_note();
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
                    if(! holding && note == "Hold A to Enhance" && card_spares(card()) == 0)
                    {
                        note = "No spare copies left";
                    }
                    if(! holding)
                    {
                        draw_buttons();
                    }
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
            // Spares, gems or level changed: a button may have become usable
            // or not. Redraw them only then, to keep sprite memory steady.
            bool stale = false;
            for(int b = 0; b < button_count && current != mode::collection; ++b)
            {
                stale = stale || button_style(b) != workshop_probe.button_styles[b];
            }
            if(stale)
            {
                draw_buttons();
            }
        }

        // Rarity shine: Rare and better cards glint now and then.
        for(int i = 0; i + 1 < cards.size(); i += 2)
        {
            int tier = current == mode::collection ? list[selected / page_size * page_size + i / 2].tier : card().tier;
            set_card_frame(cards[i], bn::sprite_items::card_face.tiles_item(), card_art::frame(tier, shine));
        }

        workshop_probe.holding = holding;
        workshop_probe.flight = flight;
        workshop_probe.button = button_at;
        workshop_probe.free_tiles = bn::sprite_tiles::available_tiles_count();
        workshop_probe.free_sprites = bn::sprites::available_items_count();
        bn::core::update();
    }
}

}
