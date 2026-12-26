#ifndef DOF_IMPACT_H
#define DOF_IMPACT_H

#include "bn_array.h"
#include "bn_camera_ptr.h"
#include "bn_fixed_point.h"
#include "bn_optional.h"
#include "bn_sprite_ptr.h"
#include "bn_sprite_palette_ptr.h"
#include "bn_tile.h"
#include "bn_vector.h"
#include "dof_impact_art.h"

namespace bn { class sprite_item; }
namespace dof
{
    enum class impact_beat { normal, heavy, spin, lunge, ranged };
    enum class impact_material { soft, spirit, metal, slime, stone, wood };

    // Copied values and retained palette handles: never an enemy/vector pointer.
    // source: 0 melee, 1 knife outward, 2 knife return, 3 canonical death.
    struct impact_event
    {
        int victim, attack, source, hero;
        impact_material material;
        impact_beat beat;
        bn::fixed_point world;
        bn::sprite_palette_ptr weapon_palette, target_palette;
        bool left, killed, critical;
        int damage;
    };

    struct impact_probe_t
    {
        int submitted = 0, duplicates = 0, dropped = 0;
        int contacts = 0, chips = 0, breakups = 0;
        int active = 0, tiles = 0, large = 0;
        int peak_active = 0, peak_tiles = 0, peak_large = 0;
        int hero_mask = 0, source_mask = 0, beat_mask = 0;
        int queued_peak = 0, last_damage = 0, criticals = 0;
    };
    extern impact_probe_t impact_probe;

    class impact_layer
    {
    public:
        explicit impact_layer(const bn::camera_ptr& camera);
        void submit(const impact_event& event);
        void update();
        void clear();

    private:
        struct key { int victim, attack, source; };
        struct slot
        {
            // Stable, private backing buffers avoid both shared-frame mutation
            // and allocating a second VRAM frame during animation transitions.
            // The two sizes keep apart: tiles just let go stay known by address
            // until the next update, and asking there for another size stops the game.
            bn::array<bn::tile, 16 + 4> tiles;
            bn::optional<bn::sprite_ptr> sprite;
            const bn::sprite_item* item = nullptr;
            int age = 0, frame = 0, kind = 0, cost = 0;
        };
        bn::camera_ptr _camera;
        bn::array<slot, impact_art::sprite_capacity> _slots;
        bn::vector<impact_event, impact_art::queue_capacity> _queue;
        bn::vector<key, 64> _recent;
        void spawn(const impact_event& event, int kind);
        void upload(slot& effect, int frame);
        void measure();
    };
}
#endif
