#include "dof_motor.h"

#include "bn_math.h"

#include "dof_iso.h"

namespace dof
{

namespace
{
    motor_tuning live_tuning;
    constexpr motor_tuning factory_tuning;

    bn::fixed length(const bn::fixed_point& v)
    {
        // Scale up before the square root to keep precision on small vectors.
        bn::fixed len2 = v.x() * v.x() + v.y() * v.y();
        return bn::fixed(bn::sqrt(len2 * 256)) / 16;
    }
}

motor_tuning& tuning()
{
    return live_tuning;
}

const motor_tuning& default_tuning()
{
    return factory_tuning;
}

void hero_motor::reset(const bn::fixed_point& pos, int face_x, int face_y)
{
    *this = hero_motor();
    _pos = pos;
    _face_x = face_x;
    _face_y = face_y;
    _charges = tuning().dash_charges;
}

void hero_motor::_start_dash(const motor_input& input, const motor_tuning& t)
{
    _chained = _dashing;
    _dash_started = true;
    _dashing = true;
    _dash_t = 0;
    _buffer = 0;
    --_charges;

    if(input.dx != 0 || input.dy != 0)
    {
        _face_x = input.dx;
        _face_y = input.dy;
    }

    _dash_face_x = _face_x;
    _dash_face_y = _face_y;
    const dpad_dir& d = dpad(_face_x, _face_y);
    _dash_dir = bn::fixed_point(d.wx, d.wy);
    _recharge = t.recharge_frames;
}

void hero_motor::update(const motor_input& input, const motor_tuning& t, int wall_margin, int bound_r)
{
    _dash_started = false;
    _chained = false;
    bool has_input = input.dx != 0 || input.dy != 0;
    bn::fixed run_speed = bn::fixed(t.run_speed_x100) / 100;

    if(_charges > t.dash_charges)
    {
        _charges = t.dash_charges;
    }

    // Input buffer: a dash pressed slightly too early still happens.
    if(input.dash_pressed)
    {
        _buffer = t.buffer_frames + 1;
    }
    else if(_buffer > 0)
    {
        --_buffer;
    }

    bool can_dash = _charges > 0 && (! _dashing || _dash_t >= t.chain_after);

    if(_buffer > 0 && can_dash)
    {
        _start_dash(input, t);
    }

    if(_dashing)
    {
        // Fast start, easing down to the exit speed: covers dash_distance in dash_frames.
        int frames = bn::max(t.dash_frames, 1);
        bn::fixed v_end = run_speed * t.exit_speed_pct / 100;
        bn::fixed v0 = bn::fixed(2 * t.dash_distance) / frames - v_end;

        if(v0 < v_end)
        {
            v0 = v_end;
        }

        bn::fixed v = frames == 1 ? v0 : v0 + (v_end - v0) * _dash_t / (frames - 1);
        _vel = bn::fixed_point(_dash_dir.x() * v, _dash_dir.y() * v);
        ++_dash_t;

        if(_dash_t >= frames)
        {
            _dashing = false;
            _iframes = t.iframes_after;
            _recharge = t.recharge_frames;

            if(has_input)
            {
                // Carry momentum into the run, in the direction now held.
                const dpad_dir& d = dpad(input.dx, input.dy);
                _vel = bn::fixed_point(d.wx * v_end, d.wy * v_end);
            }
            else
            {
                _vel = bn::fixed_point(_dash_dir.x() * v_end / 2, _dash_dir.y() * v_end / 2);
            }
        }
    }
    else
    {
        if(has_input)
        {
            _face_x = input.dx;
            _face_y = input.dy;
        }

        if(_iframes > 0)
        {
            --_iframes;
        }

        if(_charges < t.dash_charges && --_recharge <= 0)
        {
            _charges = t.dash_charges;
        }

        // Run: steer velocity toward the target at a fixed rate.
        bn::fixed_point target;

        if(has_input)
        {
            const dpad_dir& d = dpad(input.dx, input.dy);
            target = bn::fixed_point(d.wx * run_speed, d.wy * run_speed);
        }

        bn::fixed accel = run_speed / bn::max(has_input ? t.accel_frames : t.stop_frames, 1);

        if(has_input && _vel.x() * target.x() + _vel.y() * target.y() < 0)
        {
            accel = accel * t.turn_boost_x10 / 10;  // reversing: grip harder so turns stay snappy
        }

        bn::fixed_point delta = target - _vel;
        bn::fixed delta_len = length(delta);

        if(delta_len <= accel)
        {
            _vel = target;
        }
        else
        {
            _vel += bn::fixed_point(delta.x() * accel / delta_len, delta.y() * accel / delta_len);
        }
    }

    _pos += _vel;

    // Walls: stop the component pushing into them.
    bn::fixed lo = -bound_r + wall_margin;
    bn::fixed hi = bound_r - wall_margin;

    if(_pos.x() < lo || _pos.x() > hi)
    {
        _pos.set_x(bn::clamp(_pos.x(), lo, hi));
        _vel.set_x(0);
    }

    if(_pos.y() < lo || _pos.y() > hi)
    {
        _pos.set_y(bn::clamp(_pos.y(), lo, hi));
        _vel.set_y(0);
    }

    _speed = length(_vel);
}

}
