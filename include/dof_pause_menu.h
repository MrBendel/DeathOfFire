// START on a run (docs/CARDS.md): your hand, your boons, the cards found so
// far, and the playtest shortcuts. In the menus' shared look (dof_menu.h).
#ifndef DOF_PAUSE_MENU_H
#define DOF_PAUSE_MENU_H

#include "bn_vector.h"

#include "dof_boons.h"
#include "dof_cards.h"

namespace dof
{
    struct pause_view
    {
        const card_hand& hand;
        const bn::ivector<card_id>& found;
        const boon_book& book;
        int room;
        int hp;
        int max_hp;
        int embers;
        bool boss_room;
    };

    // What the run should do once the menu closes. The rest are playtest
    // shortcuts, from the Debug list.
    enum class pause_choice
    {
        resume,
        clear_room,
        next_arena,
        boon,
        drop_card,
        walls,
        sir_scrape,
    };

    // Needs one free background layer for its windows; without one it still
    // works, on the dimmed room.
    pause_choice pause_menu(const pause_view& view);
}

#endif
