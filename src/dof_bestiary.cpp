// Camp field guide. Uses the same native sprites and authored timings as combat.
#include "dof_scenes.h"
#include "dof_bestiary_probe.h"
#include "dof_enemy_art.h"
#include "dof_boss_art.h"
#include "dof_font.h"
#include "bn_core.h"
#include "bn_keypad.h"
#include "bn_optional.h"
#include "bn_sprite_ptr.h"
#include "bn_regular_bg_ptr.h"
#include "bn_sprite_text_generator.h"
#include "bn_regular_bg_items_arena_camp.h"
#include "bn_sprite_items_kiln_hound.h"
#include "bn_sprite_items_censer_wisp.h"
#include "bn_sprite_items_ember_glob.h"
#include "bn_sprite_items_bramblebeak.h"
#include "bn_sprite_items_mossback_mauler.h"
#include "bn_sprite_items_cairn_hurler.h"
#include "bn_sprite_items_thornhide_l.h"
#include "bn_sprite_items_thornhide_r.h"
#include "bn_sprite_items_warden.h"
#include "bn_sound_items.h"
#include "bn_string.h"
#include "bn_vector.h"

namespace dof
{
bestiary_probe_t bestiary_probe;
namespace
{
    struct entry
    {
        const char* name;
        const bn::sprite_item* item;
        int hp;
        const char* tip[2];
        bool back;
    };
    const entry entries[] = {
        {"Kiln Hound", &bn::sprite_items::kiln_hound, 10, {"Braces before a lunging bite.", "Step aside, then strike."}, false},
        {"Censer Wisp", &bn::sprite_items::censer_wisp, 12, {"Hovers and casts fireballs.", "Keep moving as it fires."}, false},
        {"Ember Glob", &bn::sprite_items::ember_glob, 10, {"Leaps into a fiery splash.", "Dash clear of the landing."}, false},
        {"Bramblebeak", &bn::sprite_items::bramblebeak, 10, {"Locks its aim, then rushes.", "Dodge across its path."}, true},
        {"Mossback Mauler", &bn::sprite_items::mossback_mauler, 34, {"Marks the floor, then slams.", "Leave the mark. Punish it."}, true},
        {"Cairn Hurler", &bn::sprite_items::cairn_hurler, 26, {"Lobs stones at a fixed spot.", "Leave before the rock lands."}, true},
        {"Thornhide", &bn::sprite_items::thornhide_l, 120, {"Crashes scatter 3 / 5 stones.", "Half HP: two-charge combos."}, true},
        {"The Warden", &bn::sprite_items::warden, 580, {"Charges and casts fireballs.", "Use the gaps to strike."}, false},
    };
    struct clip
    {
        int start;
        const int* ticks;
        int count;
        bool hold = false;
        int frame(int time) const
        {
            int total = 0;
            for(int i=0;i<count;++i) total += ticks[i];
            // Death holds briefly before replaying; all other motions loop.
            int t = time % (total + (hold ? 45 : 0));
            for(int i=0;i<count;++i){if(t<ticks[i])return start+i;t-=ticks[i];}
            return start+count-1;
        }
    };
    template<unsigned N> clip make_clip(int start,const int (&ticks)[N],bool hold=false)
    {
        return {start,ticks,int(N),hold};
    }
    clip motion_clip(int index,int motion,bool back)
    {
        // These arrays are generated from the same manifests as combat.
#define FOE_CLIPS(KEY) \
        if(motion==2)return make_clip(enemy_art::KEY::death_start,enemy_art::KEY::death_ticks,true); \
        if(motion==1)return make_clip(enemy_art::KEY::attack_start,enemy_art::KEY::attack_ticks); \
        return make_clip(enemy_art::KEY::move_start,enemy_art::KEY::move_ticks)
#define BACK_CLIPS(KEY) \
        if(back&&motion==0)return make_clip(enemy_art::KEY::move_ne_start,enemy_art::KEY::move_ne_ticks); \
        if(back&&motion==1)return make_clip(enemy_art::KEY::attack_ne_start,enemy_art::KEY::attack_ne_ticks); \
        FOE_CLIPS(KEY)
        switch(index)
        {
        case 0: {FOE_CLIPS(hound);}
        case 1: {FOE_CLIPS(wisp);}
        case 2: {FOE_CLIPS(glob);}
        case 3: {BACK_CLIPS(bramble);}
        case 4: {BACK_CLIPS(mauler);}
        case 5: {BACK_CLIPS(hurler);}
        case 6:
            switch(motion)
            {
            case 1: return back ? make_clip(boss_art::charge_ne_start,boss_art::charge_ne_ticks) : make_clip(boss_art::charge_se_start,boss_art::charge_se_ticks);
            case 2: return back ? make_clip(boss_art::sweep_ne_start,boss_art::sweep_ne_ticks) : make_clip(boss_art::sweep_se_start,boss_art::sweep_se_ticks);
            case 3: return make_clip(boss_art::stagger_se_start,boss_art::stagger_se_ticks);
            case 4: return make_clip(boss_art::death_se_start,boss_art::death_se_ticks,true);
            default:return back ? make_clip(boss_art::move_ne_start,boss_art::move_ne_ticks) : make_clip(boss_art::move_se_start,boss_art::move_se_ticks);
            }
        default:
            // Warden currently has two idle poses and two attack poses.
            static constexpr int ticks[]={16,16};
            return make_clip(motion==0?0:2,ticks);
        }
#undef BACK_CLIPS
#undef FOE_CLIPS
    }
}

scene bestiary_scene()
{
    bestiary_probe = bestiary_probe_t();
    bestiary_probe.active = 1;
    auto bg = bn::regular_bg_items::arena_camp.create_bg(0,0);
    bg.set_priority(3);
    bn::sprite_text_generator text(sprite_font);
    text.set_bg_priority(0);
    bn::vector<bn::sprite_ptr,96> labels;
    bn::optional<bn::sprite_ptr> body,other;
    int selected=0,motion=0,view=0,time=0;
    bool dirty=true,first=true;
    while(true)
    {
        if(bn::keypad::b_pressed())
        {
            bn::sound_items::sfx_select.play(0.5);
            fade_to_black();
            bestiary_probe.active=0;
            return scene::title;
        }
        int change=int(bn::keypad::right_pressed())-int(bn::keypad::left_pressed());
        if(change)
        {
            selected=(selected+change+8)%8;motion=0;view=0;time=0;dirty=true;
            bn::sound_items::sfx_select.play(0.35);
        }
        const entry& foe=entries[selected];
        int motions=selected==6?5:selected==7?2:3;
        if(bn::keypad::a_pressed()) {motion=(motion+1)%motions;time=0;dirty=true;}
        int turn=int(bn::keypad::down_pressed())-int(bn::keypad::up_pressed());
        if(turn){int views=foe.back?4:2;view=(view+turn+views)%views;time=0;dirty=true;}
        bool front_only=(selected==6&&motion>=3)||(selected<6&&motion==2);
        bool back=foe.back&&view>=2&&!front_only;
        bool flip=view==1||view==2;
        if(dirty)
        {
            dirty=false;labels.clear();other.reset();body.reset();
            text.set_center_alignment();
            bn::string<24> title="BESTIARY  ";title+=bn::to_string<2>(selected+1);title+=" / 8";
            text.generate(0,-70,title,labels);
            text.generate(0,-54,foe.name,labels);
            text.set_left_alignment();
            text.generate(28,-30,selected>=6?"Boss":"Enemy",labels);
            bn::string<20> hp="Base HP ";hp+=bn::to_string<3>(foe.hp);
            text.generate(28,-16,hp,labels);
            const char* action=selected==6 ? (motion==0?"Move":motion==1?"Charge":motion==2?"Sweep":motion==3?"Stagger":"Death") :
                                           (motion==0?"Move":motion==1?"Attack":"Death");
            text.generate(28,-2,action,labels);
            text.generate(28,12,back?"Back":"Front",labels);
            text.set_center_alignment();
            text.generate(0,31,foe.tip[0],labels);
            text.generate(0,43,foe.tip[1],labels);
            text.generate(0,58,"Left/Right: Foe  A: Motion",labels);
            text.generate(0,70,"Up/Down: View  B: Camp",labels);
            int size=foe.item->shape_size().height();
            body=foe.item->create_sprite(-46,22-(size-6)/2);
            body->set_bg_priority(1);
            if(selected==6)
            {
                other=bn::sprite_items::thornhide_r.create_sprite(-14,-7);
                other->set_bg_priority(1);
            }
        }
        int frame=motion_clip(selected,motion,back).frame(time++);
        body->set_tiles(foe.item->tiles_item(),frame);
        body->set_horizontal_flip(flip);
        if(other)
        {
            body->set_x(flip?-14:-78);other->set_x(flip?-78:-14);
            other->set_tiles(bn::sprite_items::thornhide_r.tiles_item(),frame);
            other->set_horizontal_flip(flip);
        }
        bestiary_probe.entry=selected;bestiary_probe.motion=motion;bestiary_probe.view=view;
        bestiary_probe.frame=frame;bestiary_probe.parts=other?2:1;
        if(first){fade_from_black();dim_bg(0.85);first=false;}
        bn::core::update();
    }
}
}
