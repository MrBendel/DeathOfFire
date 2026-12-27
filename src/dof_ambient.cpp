#include "dof_ambient.h"

#include "bn_math.h"

#include "dof_pace.h"
#include "dof_sprite_guard.h"

#include "bn_sprite_items_ambient.h"
#include "bn_sprite_items_ambient_biome.h"

namespace dof
{

namespace
{
    constexpr int leaf_frames = 4;
    constexpr int mote_frame = 4;
    constexpr int half_w = 128;     // wrap area, a little past the 240x160 screen
    constexpr int half_h = 88;

    // Foreground leaves / blizzard snow move faster than the floor (like the weather
    // layer); motes float at floor depth.
    constexpr bn::fixed leaf_parallax = 1.15;

    bn::fixed wave(int lut_angle)
    {
        return bn::lut_sin(lut_angle & 2047);
    }

    void wrap(bn::fixed_point& p)
    {
        if(p.x() < -half_w) p.set_x(p.x() + half_w * 2);
        else if(p.x() >= half_w) p.set_x(p.x() - half_w * 2);
        if(p.y() < -half_h) p.set_y(p.y() + half_h * 2);
        else if(p.y() >= half_h) p.set_y(p.y() - half_h * 2);
    }
}

void ambient_fx::_show(particle& p, int frame)
{
    if(frame != p.frame)
    {
        p.frame = frame;
        const bn::sprite_tiles_item& tiles = (_kind == ambient_kind::forest)
            ? bn::sprite_items::ambient.tiles_item()
            : bn::sprite_items::ambient_biome.tiles_item();
        p.sprite.set_tiles(tiles, frame);
    }
}

int ambient_fx::_rand(int lo, int hi)
{
    _seed = _seed * 1103515245u + 12345u;
    return lo + int((_seed >> 16) % unsigned(hi - lo));
}

void ambient_fx::start(ambient_kind kind)
{
    stop();

    if(kind == ambient_kind::none)
    {
        return;
    }

    _kind = kind;

    if(kind == ambient_kind::forest)
    {
        for(int i = 0; i < 5; ++i)
        {
            bn::fixed_point p(_rand(-half_w, half_w), _rand(-half_h, half_h));
            bn::optional<bn::sprite_ptr> made = create_decor(bn::sprite_items::ambient, p, i % leaf_frames);
            if(! made)
            {
                break;
            }
            bn::sprite_ptr s = bn::move(*made);
            s.set_bg_priority(2);
            s.set_z_order(-10);
            _leaves.push_back(particle{ bn::move(s), p,
                                        bn::fixed_point(bn::fixed(-_rand(14, 30)) / 100, bn::fixed(_rand(22, 40)) / 100),
                                        _rand(0, 2048), _rand(5, 9), i % leaf_frames });
        }

        for(int i = 0; i < max_motes; ++i)
        {
            bn::fixed_point p(_rand(-half_w, half_w), _rand(-half_h, half_h));
            bn::optional<bn::sprite_ptr> made = create_decor(bn::sprite_items::ambient, p, mote_frame);
            if(! made)
            {
                break;
            }
            bn::sprite_ptr s = bn::move(*made);
            s.set_bg_priority(2);
            s.set_z_order(-10);
            _motes.push_back(particle{ bn::move(s), p, bn::fixed_point(), _rand(0, 2048), _rand(90, 160), mote_frame });
        }
    }
    else if(kind == ambient_kind::frost)
    {
        // Fast foreground blizzard flakes & wind-swept streaks (8 sprites)
        for(int i = 0; i < max_leaves; ++i)
        {
            bn::fixed_point p(_rand(-half_w, half_w), _rand(-half_h, half_h));
            int fr = (i % 3 == 0) ? 0 : 1;  // mix crystalline stars & diagonal wind streaks
            bn::optional<bn::sprite_ptr> made = create_decor(bn::sprite_items::ambient_biome, p, fr);
            if(! made)
            {
                break;
            }
            bn::sprite_ptr s = bn::move(*made);
            s.set_bg_priority(2);
            s.set_z_order(-10);
            _leaves.push_back(particle{ bn::move(s), p,
                                        bn::fixed_point(bn::fixed(-_rand(155, 240)) / 100, bn::fixed(_rand(75, 130)) / 100),
                                        _rand(0, 2048), _rand(8, 16), fr });
        }

        // Mid-depth drifting snow puffs (6 sprites) for layered blizzard depth
        for(int i = 0; i < max_motes; ++i)
        {
            bn::fixed_point p(_rand(-half_w, half_w), _rand(-half_h, half_h));
            bn::optional<bn::sprite_ptr> made = create_decor(bn::sprite_items::ambient_biome, p, 2);
            if(! made)
            {
                break;
            }
            bn::sprite_ptr s = bn::move(*made);
            s.set_bg_priority(2);
            s.set_z_order(-10);
            s.set_blending_enabled(true);
            _motes.push_back(particle{ bn::move(s), p,
                                       bn::fixed_point(bn::fixed(-_rand(80, 125)) / 100, bn::fixed(_rand(40, 75)) / 100),
                                       _rand(0, 2048), _rand(10, 18), 2 });
        }
    }
    else if(kind == ambient_kind::marsh)
    {
        // Slowly rising translucent bog spore wisps (4 sprites)
        for(int i = 0; i < 4; ++i)
        {
            bn::fixed_point p(_rand(-half_w, half_w), _rand(-half_h, half_h));
            bn::optional<bn::sprite_ptr> made = create_decor(bn::sprite_items::ambient_biome, p, 4);
            if(! made)
            {
                break;
            }
            bn::sprite_ptr s = bn::move(*made);
            s.set_bg_priority(2);
            s.set_z_order(-10);
            s.set_blending_enabled(true);
            _leaves.push_back(particle{ bn::move(s), p,
                                        bn::fixed_point(bn::fixed(_rand(6, 16)) / 100, bn::fixed(-_rand(10, 20)) / 100),
                                        _rand(0, 2048), _rand(80, 140), 4 });
        }

        // Bioluminescent swamp fireflies pulsing gently through the mist (6 sprites)
        for(int i = 0; i < max_motes; ++i)
        {
            bn::fixed_point p(_rand(-half_w, half_w), _rand(-half_h, half_h));
            bn::optional<bn::sprite_ptr> made = create_decor(bn::sprite_items::ambient_biome, p, 3);
            if(! made)
            {
                break;
            }
            bn::sprite_ptr s = bn::move(*made);
            s.set_bg_priority(2);
            s.set_z_order(-10);
            _motes.push_back(particle{ bn::move(s), p, bn::fixed_point(), _rand(0, 2048), _rand(75, 135), 3 });
        }
    }
    else if(kind == ambient_kind::cavern)
    {
        // Slow-drifting bioluminescent crystal dust motes twinkling in the dark gorge
        for(int i = 0; i < max_motes; ++i)
        {
            bn::fixed_point p(_rand(-half_w, half_w), _rand(-half_h, half_h));
            bn::optional<bn::sprite_ptr> made = create_decor(bn::sprite_items::ambient_biome, p, 6);
            if(! made)
            {
                break;
            }
            bn::sprite_ptr s = bn::move(*made);
            s.set_bg_priority(2);
            s.set_z_order(-10);
            _motes.push_back(particle{ bn::move(s), p, bn::fixed_point(), _rand(0, 2048), _rand(85, 150), 6 });
        }
    }
    else if(kind == ambient_kind::desert)
    {
        // Brisk wind-whipped golden sand streaks (7 sprites)
        for(int i = 0; i < 7; ++i)
        {
            bn::fixed_point p(_rand(-half_w, half_w), _rand(-half_h, half_h));
            int fr = (i % 3 == 0) ? 11 : 9;
            bn::optional<bn::sprite_ptr> made = create_decor(bn::sprite_items::ambient_biome, p, fr);
            if(! made)
            {
                break;
            }
            bn::sprite_ptr s = bn::move(*made);
            s.set_bg_priority(2);
            s.set_z_order(-10);
            _leaves.push_back(particle{ bn::move(s), p,
                                        bn::fixed_point(bn::fixed(-_rand(120, 195)) / 100, bn::fixed(_rand(38, 76)) / 100),
                                        _rand(0, 2048), _rand(10, 18), fr });
        }

        // Translucent swirling desert sand dust puffs (6 sprites)
        for(int i = 0; i < max_motes; ++i)
        {
            bn::fixed_point p(_rand(-half_w, half_w), _rand(-half_h, half_h));
            bn::optional<bn::sprite_ptr> made = create_decor(bn::sprite_items::ambient_biome, p, 10);
            if(! made)
            {
                break;
            }
            bn::sprite_ptr s = bn::move(*made);
            s.set_bg_priority(2);
            s.set_z_order(-10);
            s.set_blending_enabled(true);
            _motes.push_back(particle{ bn::move(s), p,
                                       bn::fixed_point(bn::fixed(-_rand(55, 95)) / 100, bn::fixed(_rand(18, 42)) / 100),
                                       _rand(0, 2048), _rand(12, 20), 10 });
        }
    }
    else if(kind == ambient_kind::sanctum)
    {
        // Rising glowing volcanic embers swept up by thermal updrafts (8 sprites)
        for(int i = 0; i < max_leaves; ++i)
        {
            bn::fixed_point p(_rand(-half_w, half_w), _rand(-half_h, half_h));
            int fr = (i % 2 == 0) ? 12 : 13;
            bn::optional<bn::sprite_ptr> made = create_decor(bn::sprite_items::ambient_biome, p, fr);
            if(! made)
            {
                break;
            }
            bn::sprite_ptr s = bn::move(*made);
            s.set_bg_priority(2);
            s.set_z_order(-10);
            _leaves.push_back(particle{ bn::move(s), p,
                                        bn::fixed_point(bn::fixed(_rand(14, 34)) / 100, bn::fixed(-_rand(45, 92)) / 100),
                                        _rand(0, 2048), _rand(45, 85), fr });
        }

        // Slow-drifting dark volcanic ash flecks (5 sprites)
        for(int i = 0; i < 5; ++i)
        {
            bn::fixed_point p(_rand(-half_w, half_w), _rand(-half_h, half_h));
            bn::optional<bn::sprite_ptr> made = create_decor(bn::sprite_items::ambient_biome, p, 14);
            if(! made)
            {
                break;
            }
            bn::sprite_ptr s = bn::move(*made);
            s.set_bg_priority(2);
            s.set_z_order(-10);
            s.set_blending_enabled(true);
            _motes.push_back(particle{ bn::move(s), p,
                                       bn::fixed_point(bn::fixed(_rand(10, 24)) / 100, bn::fixed(-_rand(16, 32)) / 100),
                                       _rand(0, 2048), _rand(14, 24), 14 });
        }
    }

    _shown = _leaves.size() + _motes.size();
    _shown_wait = 0;
}

bn::fixed_point ambient_fx::sway(int tick) const
{
    if(_kind == ambient_kind::none)
    {
        return bn::fixed_point();
    }
    if(_kind == ambient_kind::frost)
    {
        // Surging alpine blizzard gusts
        return bn::fixed_point(wave(tick * 9) * bn::fixed(4.5) + wave(tick * 21 + 300) * bn::fixed(1.5),
                               wave(tick * 7 + 700) * bn::fixed(2.0));
    }
    if(_kind == ambient_kind::desert)
    {
        // Brisk surging golden sandstorm gusts
        return bn::fixed_point(wave(tick * 7) * bn::fixed(3.8) + wave(tick * 17 + 200) * bn::fixed(1.2),
                               wave(tick * 5 + 500) * bn::fixed(1.4));
    }
    if(_kind == ambient_kind::sanctum)
    {
        // Slow rising volcanic heat-convection sway
        return bn::fixed_point(wave(tick * 5) * bn::fixed(2.2),
                               wave(tick * 6 + 300) * bn::fixed(1.6));
    }
    if(_kind == ambient_kind::marsh)
    {
        // Slow, dreamy rolling bog fog undulations
        return bn::fixed_point(wave(tick * 3) * bn::fixed(3.5),
                               wave(tick * 4 + 600) * bn::fixed(2.0));
    }

    // Forest / Cavern: two slow waves of different lengths so drift never loops visibly
    return bn::fixed_point(wave(tick * 5) * bn::fixed(2.5) + wave(tick * 13 + 400) * bn::fixed(0.8),
                           wave(tick * 4 + 900) * bn::fixed(1.0));
}

void ambient_fx::stop()
{
    _kind = ambient_kind::none;
    _leaves.clear();
    _motes.clear();
    _has_cam = false;
    _shown = 0;
}

bn::span<ambient_fx::particle> ambient_fx::_flying(bn::vector<particle, max_leaves>& all)
{
    return bn::span<particle>(all.data(), bn::min(all.size(), _shown));
}

bn::span<ambient_fx::particle> ambient_fx::_floating(bn::vector<particle, max_motes>& all)
{
    return bn::span<particle>(all.data(), bn::clamp(_shown - _leaves.size(), 0, all.size()));
}

// One particle at a time, so the air thins out instead of blinking empty.
void ambient_fx::_thin_out()
{
    int wanted = pace::particles(_leaves.size() + _motes.size());
    pace_probe.particles = _shown;
    if(_shown == wanted)
    {
        return;
    }

    bool more = _shown < wanted;
    if(--_shown_wait > 0)
    {
        return;
    }
    _shown_wait = more ? 8 : 2;

    int index = more ? _shown : _shown - 1;
    particle& p = index < _leaves.size() ? _leaves[index] : _motes[index - _leaves.size()];
    if(more)
    {
        // Back in from the side, not out of nowhere.
        p.pos = bn::fixed_point(half_w - 1, _rand(-half_h, half_h));
        p.sprite.set_position(p.pos);
    }
    p.sprite.set_visible(more);
    _shown += more ? 1 : -1;
    pace_probe.particles = _shown;
}

void ambient_fx::update(const bn::fixed_point& cam_pos, int tick)
{
    if(_kind == ambient_kind::none)
    {
        return;
    }

    _thin_out();

    bn::fixed_point cam_delta = _has_cam ? cam_pos - _last_cam : bn::fixed_point();
    _last_cam = cam_pos;
    _has_cam = true;

    if(_kind == ambient_kind::forest)
    {
        // Leaves fall slantwise, swaying side to side and spinning.
        for(particle& leaf : _flying(_leaves))
        {
            leaf.phase += 24;
            bn::fixed sway = wave(leaf.phase) * bn::fixed(0.45);
            leaf.pos += leaf.vel + bn::fixed_point(sway, 0) - cam_delta * leaf_parallax;
            if(leaf.pos.y() >= half_h)
            {
                leaf.pos.set_x(_rand(-half_w, half_w + 60));
            }
            wrap(leaf.pos);
            leaf.sprite.set_position(leaf.pos.x().round_integer(), leaf.pos.y().round_integer());
            int spin = (tick + leaf.phase / 8) / leaf.period;
            _show(leaf, spin % leaf_frames);
        }

        // Pollen motes wander slowly and pulse: bright, dim, faint, gone, back.
        for(particle& mote : _floating(_motes))
        {
            mote.phase += 5;
            bn::fixed_point drift(wave(mote.phase) * bn::fixed(0.2), wave(mote.phase * 2 + 512) * bn::fixed(0.12) - bn::fixed(0.05));
            mote.pos += drift - cam_delta;
            wrap(mote.pos);
            mote.sprite.set_position(mote.pos.x().round_integer(), mote.pos.y().round_integer());

            int t = (tick + mote.phase) % mote.period;
            int step = t * 8 / mote.period;     // 0..7
            static constexpr int glow[8] = { 0, 0, 1, 2, -1, -1, 2, 1 };
            int g = glow[step];
            if(mote.sprite.visible() != (g >= 0))
            {
                mote.sprite.set_visible(g >= 0);
            }
            if(g >= 0)
            {
                _show(mote, mote_frame + g);
            }
        }
        return;
    }

    if(_kind == ambient_kind::frost)
    {
        // Surging alpine blizzard gust factor
        bn::fixed gust = wave(tick * 6) * bn::fixed(0.55);

        for(particle& flake : _flying(_leaves))
        {
            flake.phase += 36;
            bn::fixed turb_x = gust + wave(flake.phase) * bn::fixed(0.35);
            bn::fixed turb_y = wave(flake.phase + 512) * bn::fixed(0.22);
            flake.pos += flake.vel + bn::fixed_point(turb_x, turb_y) - cam_delta * leaf_parallax;
            if(flake.pos.y() >= half_h || flake.pos.x() < -half_w)
            {
                // Re-enter cleanly from top or right edge
                if((flake.phase & 1) == 0)
                {
                    flake.pos.set_y(-half_h);
                    flake.pos.set_x(_rand(-half_w, half_w));
                }
                else
                {
                    flake.pos.set_x(half_w - 1);
                    flake.pos.set_y(_rand(-half_h, half_h));
                }
            }
            wrap(flake.pos);
            flake.sprite.set_position(flake.pos.x().round_integer(), flake.pos.y().round_integer());
        }

        for(particle& puff : _floating(_motes))
        {
            puff.phase += 20;
            bn::fixed turb = wave(puff.phase) * bn::fixed(0.25) + gust * bn::fixed(0.5);
            puff.pos += puff.vel + bn::fixed_point(turb, 0) - cam_delta;
            wrap(puff.pos);
            puff.sprite.set_position(puff.pos.x().round_integer(), puff.pos.y().round_integer());
        }
        return;
    }

    if(_kind == ambient_kind::marsh)
    {
        // Slow rising translucent bog spores
        for(particle& spore : _flying(_leaves))
        {
            spore.phase += 8;
            bn::fixed sway = wave(spore.phase) * bn::fixed(0.18);
            spore.pos += spore.vel + bn::fixed_point(sway, 0) - cam_delta * leaf_parallax;
            wrap(spore.pos);
            spore.sprite.set_position(spore.pos.x().round_integer(), spore.pos.y().round_integer());
        }

        // Bioluminescent swamp fireflies wandering & pulsing warmly
        for(particle& fly : _floating(_motes))
        {
            fly.phase += 7;
            bn::fixed_point drift(wave(fly.phase) * bn::fixed(0.28),
                                  wave(fly.phase * 2 + 400) * bn::fixed(0.18) - bn::fixed(0.03));
            fly.pos += drift - cam_delta;
            wrap(fly.pos);
            fly.sprite.set_position(fly.pos.x().round_integer(), fly.pos.y().round_integer());

            int t = (tick + fly.phase) % fly.period;
            int step = t * 8 / fly.period;
            static constexpr int glow[8] = { 0, 0, 1, 2, -1, 2, 1, 0 };
            int g = glow[step];
            if(fly.sprite.visible() != (g >= 0))
            {
                fly.sprite.set_visible(g >= 0);
            }
            if(g >= 0)
            {
                _show(fly, 3 + g);
            }
        }
        return;
    }

    if(_kind == ambient_kind::cavern)
    {
        // Gentle subterranean crystal dust motes twinkling in the gloom
        for(particle& mote : _floating(_motes))
        {
            mote.phase += 5;
            bn::fixed_point drift(wave(mote.phase) * bn::fixed(0.16),
                                  wave(mote.phase * 2 + 512) * bn::fixed(0.10) - bn::fixed(0.04));
            mote.pos += drift - cam_delta;
            wrap(mote.pos);
            mote.sprite.set_position(mote.pos.x().round_integer(), mote.pos.y().round_integer());

            int t = (tick + mote.phase) % mote.period;
            int step = t * 8 / mote.period;
            static constexpr int glow[8] = { 0, 1, 2, -1, -1, 2, 1, 0 };
            int g = glow[step];
            if(mote.sprite.visible() != (g >= 0))
            {
                mote.sprite.set_visible(g >= 0);
            }
            if(g >= 0)
            {
                _show(mote, 6 + g);
            }
        }
        return;
    }

    if(_kind == ambient_kind::desert)
    {
        // Surging desert sandstorm gusts
        bn::fixed gust = wave(tick * 5) * bn::fixed(0.45);
        for(particle& sand : _flying(_leaves))
        {
            sand.phase += 28;
            bn::fixed turb_x = gust + wave(sand.phase) * bn::fixed(0.30);
            bn::fixed turb_y = wave(sand.phase + 512) * bn::fixed(0.16);
            sand.pos += sand.vel + bn::fixed_point(turb_x, turb_y) - cam_delta * leaf_parallax;
            wrap(sand.pos);
            sand.sprite.set_position(sand.pos.x().round_integer(), sand.pos.y().round_integer());
        }
        for(particle& dust : _floating(_motes))
        {
            dust.phase += 16;
            bn::fixed turb = wave(dust.phase) * bn::fixed(0.22) + gust * bn::fixed(0.45);
            dust.pos += dust.vel + bn::fixed_point(turb, 0) - cam_delta;
            wrap(dust.pos);
            dust.sprite.set_position(dust.pos.x().round_integer(), dust.pos.y().round_integer());
        }
        return;
    }

    if(_kind == ambient_kind::sanctum)
    {
        // Rising glowing volcanic embers flickering bright & medium as they ascend
        for(particle& ember : _flying(_leaves))
        {
            ember.phase += 18;
            bn::fixed sway_x = wave(ember.phase) * bn::fixed(0.32);
            ember.pos += ember.vel + bn::fixed_point(sway_x, 0) - cam_delta * leaf_parallax;
            if(ember.pos.y() < -half_h)
            {
                ember.pos.set_y(half_h - 1);
                ember.pos.set_x(_rand(-half_w, half_w));
            }
            wrap(ember.pos);
            ember.sprite.set_position(ember.pos.x().round_integer(), ember.pos.y().round_integer());

            int t = (tick + ember.phase) % ember.period;
            int step = t * 6 / ember.period;
            static constexpr int pulse[6] = { 0, 0, 1, 1, 0, 1 };
            _show(ember, 12 + pulse[step]);
        }

        // Slow-drifting volcanic ash flecks
        for(particle& ash : _floating(_motes))
        {
            ash.phase += 10;
            bn::fixed sway_x = wave(ash.phase) * bn::fixed(0.20);
            ash.pos += ash.vel + bn::fixed_point(sway_x, 0) - cam_delta;
            wrap(ash.pos);
            ash.sprite.set_position(ash.pos.x().round_integer(), ash.pos.y().round_integer());
        }
    }
}

}
