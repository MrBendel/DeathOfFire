#include "dof_ambient.h"

#include "bn_math.h"

#include "dof_sprite_guard.h"

#include "bn_sprite_items_ambient.h"

namespace dof
{

namespace
{
    constexpr int leaf_frames = 4;
    constexpr int mote_frame = 4;
    constexpr int half_w = 128;     // wrap area, a little past the 240x160 screen
    constexpr int half_h = 88;

    // Foreground leaves move a little faster than the floor (like the weather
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
        p.sprite.set_tiles(bn::sprite_items::ambient.tiles_item(), frame);
    }
}

int ambient_fx::_rand(int lo, int hi)
{
    _seed = _seed * 1103515245u + 12345u;
    return lo + int((_seed >> 16) % unsigned(hi - lo));
}

void ambient_fx::start(int biome)
{
    stop();

    if(biome != 0)
    {
        return;
    }

    _active = true;

    for(int i = 0; i < max_leaves; ++i)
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

bn::fixed_point ambient_fx::sway(int tick) const
{
    if(! _active)
    {
        return bn::fixed_point();
    }

    // Two slow waves of different lengths, so the light never sways in a loop
    // you can spot.
    return bn::fixed_point(wave(tick * 5) * bn::fixed(2.5) + wave(tick * 13 + 400) * bn::fixed(0.8),
                           wave(tick * 4 + 900) * bn::fixed(1.0));
}

void ambient_fx::stop()
{
    _active = false;
    _leaves.clear();
    _motes.clear();
    _has_cam = false;
}

void ambient_fx::update(const bn::fixed_point& cam_pos, int tick)
{
    if(! _active)
    {
        return;
    }

    bn::fixed_point cam_delta = _has_cam ? cam_pos - _last_cam : bn::fixed_point();
    _last_cam = cam_pos;
    _has_cam = true;

    // Leaves fall slantwise, swaying side to side and spinning.
    for(particle& leaf : _leaves)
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
    for(particle& mote : _motes)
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
}

}
