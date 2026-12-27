#include "dof_impact.h"
#include "dof_iso.h"
#include "dof_sprite_guard.h"
#include "bn_memory.h"
#include "bn_sprite_tiles_item.h"
#include "bn_sprite_items_impact_needle.h"
#include "bn_sprite_items_impact_cross.h"
#include "bn_sprite_items_impact_edge.h"
#include "bn_sprite_items_impact_chips.h"
#include "bn_sprite_items_impact_chunks.h"

namespace dof
{
    impact_probe_t impact_probe;
    namespace
    {
        // kind 0 contact, 1 canonical stone death, 2 ordinary stone chips.
        const bn::sprite_item& item_for(const impact_event& e, int kind)
        {
            if(kind == 1) return bn::sprite_items::impact_chunks;
            if(kind == 2) return bn::sprite_items::impact_chips;
            int weapon = impact_art::hero_weapon[bn::clamp(e.hero, 0, 4)];
            if(weapon == 1) return bn::sprite_items::impact_cross;
            if(weapon == 2) return bn::sprite_items::impact_edge;
            return bn::sprite_items::impact_needle;
        }
    }

    impact_layer::impact_layer(const bn::camera_ptr& camera) : _camera(camera)
    {
        impact_probe = impact_probe_t();
    }

    void impact_layer::submit(const impact_event& e)
    {
        for(const key& seen : _recent)
        {
            if(seen.victim == e.victim && seen.attack == e.attack && seen.source == e.source)
            {
                ++impact_probe.duplicates;
                return;
            }
        }
        if(_recent.full()) _recent.erase(_recent.begin());
        _recent.push_back({e.victim, e.attack, e.source});
        ++impact_probe.submitted;
        if(_queue.full()) { ++impact_probe.dropped; return; }
        _queue.push_back(e);
        impact_probe.queued_peak = bn::max(impact_probe.queued_peak, _queue.size());
    }

    void impact_layer::upload(slot& effect, int frame)
    {
        bn::memory::copy(effect.item->tiles_item().tiles_ref()[frame * effect.cost],
                         effect.cost, effect.tiles[effect.cost == 16 ? 0 : 16]);
        if(effect.sprite)
        {
            bn::sprite_tiles_ptr tiles = effect.sprite->tiles();
            tiles.reload_tiles_ref();
        }
    }

    void impact_layer::spawn(const impact_event& e, int kind)
    {
        const bn::sprite_item& item = item_for(e, kind);
        int cost = kind == 1 ? 16 : 4;
        slot* chosen = nullptr;
        for(slot& s : _slots)
        {
            if(s.sprite && kind == 1 && s.kind == 1) { ++impact_probe.dropped; return; }
            if(!s.sprite && !chosen) chosen = &s;
        }
        if(!chosen)
        {
            // Core contacts can replace secondary material layers. A fresh
            // contact also replaces the oldest contact when the pool is full.
            for(slot& s : _slots)
                if(s.kind >= kind && (!chosen || s.kind > chosen->kind ||
                   (s.kind == chosen->kind && s.age > chosen->age))) chosen = &s;
        }
        if(!chosen) { ++impact_probe.dropped; return; }
        chosen->sprite.reset();
        // Palettes are existing hero/target handles, never a new palette bank.
        if(bn::sprite_tiles::available_tiles_count() < cost + decor_reserve_tiles ||
           bn::sprites::available_items_count() < 1 + decor_reserve_tiles / 12)
        {
            ++impact_probe.dropped;
            ++palette_probe.decor_skipped;
            return;
        }
        chosen->item = &item;
        chosen->age = chosen->frame = 0;
        chosen->kind = kind;
        chosen->cost = cost;
        upload(*chosen, 0);
        bn::sprite_tiles_item tiles(bn::span<const bn::tile>(chosen->tiles.data() + (cost == 16 ? 0 : 16), cost), bn::bpp_mode::BPP_4);
        auto made_tiles = tiles.create_tiles_optional();
        if(!made_tiles) { ++impact_probe.dropped; return; }
        bn::fixed_point p = project(e.world, kind == 1 ? 20 : 16);
        chosen->sprite = bn::sprite_ptr::create_optional(p.x().round_integer(), p.y().round_integer(),
                item.shape_size(), bn::move(*made_tiles), kind == 0 ? e.weapon_palette : e.target_palette);
        if(!chosen->sprite) { ++impact_probe.dropped; return; }
        chosen->sprite->set_camera(_camera);
        chosen->sprite->set_z_order(depth_z(e.world) - 3);
        chosen->sprite->set_horizontal_flip(e.left);
        if(kind == 0)
        {
            ++impact_probe.contacts;
            impact_probe.hero_mask |= 1 << e.hero;
            impact_probe.source_mask |= 1 << e.source;
            impact_probe.beat_mask |= 1 << int(e.beat);
            impact_probe.last_damage = e.damage;
            if(e.critical) ++impact_probe.criticals;
        }
        else if(kind == 1) ++impact_probe.breakups;
        else ++impact_probe.chips;
        measure();
    }

    void impact_layer::measure()
    {
        impact_probe.active = impact_probe.tiles = impact_probe.large = 0;
        for(const slot& s : _slots) if(s.sprite)
        {
            ++impact_probe.active;
            impact_probe.tiles += s.cost;
            if(s.kind == 1) ++impact_probe.large;
        }
        impact_probe.peak_active = bn::max(impact_probe.peak_active, impact_probe.active);
        impact_probe.peak_tiles = bn::max(impact_probe.peak_tiles, impact_probe.tiles);
        impact_probe.peak_large = bn::max(impact_probe.peak_large, impact_probe.large);
    }

    void impact_layer::update()
    {
        for(slot& s : _slots) if(s.sprite)
        {
            ++s.age;
            int tick = s.age, frame = 0;
            while(frame < 6 && tick >= impact_art::ticks[s.kind][frame]) tick -= impact_art::ticks[s.kind][frame++];
            if(frame == 6) s.sprite.reset();
            else if(frame != s.frame) { s.frame = frame; upload(s, frame); }
        }
        // Resolve the whole frame before admission so chips cannot take slots
        // ahead of another victim's weapon contact or death breakup.
        for(int kind = 0; kind < 3; ++kind) for(const impact_event& e : _queue)
        {
            if(kind == 0 && e.source != 3) spawn(e, 0);
            if(kind == 1 && e.source == 3 && e.material == impact_material::stone) spawn(e, 1);
            if(kind == 2 && e.source != 3 && e.material == impact_material::stone && !e.killed)
            {
                bool died = false;
                for(const impact_event& other : _queue)
                    if(other.source == 3 && other.victim == e.victim) died = true;
                if(!died) spawn(e, 2);
            }
        }
        _queue.clear();
        measure();
    }

    void impact_layer::clear()
    {
        _queue.clear();
        for(slot& s : _slots) s.sprite.reset();
        measure();
        // Victim generations are unique for the run. Keep dedup across rooms.
    }
}
