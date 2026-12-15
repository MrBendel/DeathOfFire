#include "dof_motor.h"

#include "bn_math.h"

#include "dof_iso.h"

namespace dof
{

motor_probe_t motor_probe;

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

    // Dash speed shape: 1 while holding full speed, then easing out to 0.
    bn::fixed dash_shape(int i, int frames, int hold_pct)
    {
        int hold = frames * hold_pct / 100;

        if(i < hold)
        {
            return 1;
        }

        int ease = frames - hold;
        bn::fixed r = 1 - bn::fixed(i - hold + 1) / (ease + 1);
        return r * r;
    }

    bool is_diagonal(int dx, int dy)
    {
        return dx != 0 && dy != 0;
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

bn::fixed direction_scale(int dx, int dy, int screen_even_pct)
{
    // 2:1 isometric draws a straight up/down run at half the screen speed of a
    // left/right one, and a diagonal at 1/1.26 of it. Pull them towards even.
    if(dy == 0)
    {
        return 1;
    }

    bn::fixed full = dx == 0 ? bn::fixed(2) : bn::fixed(1.2649);
    return 1 + (full - 1) * screen_even_pct / 100;
}

void hero_motor::reset(const bn::fixed_point& pos, int face_x, int face_y)
{
    *this = hero_motor();
    _pos = pos;
    _face_x = face_x;
    _face_y = face_y;
    _charges = tuning().dash_charges;
}

void hero_motor::_aim_dash(int ax, int ay, const motor_tuning& t)
{
    if(ax != 0 || ay != 0)
    {
        _face_x = ax;
        _face_y = ay;
    }

    _dash_face_x = _face_x;
    _dash_face_y = _face_y;
    const dpad_dir& d = dpad(_face_x, _face_y);
    _dash_dir = bn::fixed_point(d.wx, d.wy);
    _dash_scale = direction_scale(_face_x, _face_y, t.screen_even_pct);
}

void hero_motor::_start_dash(int ax, int ay, const motor_tuning& t)
{
    _chained = _dashing;
    _dash_started = true;
    _dashing = true;
    _dash_t = 0;
    _dash_travel = 0;
    _buffer = 0;
    --_charges;
    _aim_dash(ax, ay, t);
    _recharge = t.recharge_frames;
}

void hero_motor::update(const motor_input& input, const motor_tuning& t, int wall_margin, int bound_r)
{
    _dash_started = false;
    _chained = false;
    _dash_ended = false;
    _started_running = false;
    _skidded = false;
    bn::fixed run_speed = bn::fixed(t.run_speed_x100) / 100;

    if(_charges > t.dash_charges)
    {
        _charges = t.dash_charges;
    }

    // Where the player means to go. A d-pad lets go of a diagonal one side at a
    // time, so a cardinal that was half of a diagonal moments ago still counts
    // as that diagonal; without this the hero stops facing the wrong way.
    int ax = input.dx;
    int ay = input.dy;

    if(is_diagonal(ax, ay))
    {
        _diag_x = ax;
        _diag_y = ay;
        _since_diag = 0;
    }
    else
    {
        if(_since_diag < 99)
        {
            ++_since_diag;
        }

        bool part_of_diag = (ax == 0 || ax == _diag_x) && (ay == 0 || ay == _diag_y);

        if(_since_diag <= t.diag_grace && part_of_diag)
        {
            ax = _diag_x;
            ay = _diag_y;
        }
    }

    bool has_input = input.dx != 0 || input.dy != 0;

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
        _start_dash(has_input ? ax : 0, has_input ? ay : 0, t);
    }
    else if(_dashing && _dash_t < t.aim_frames && has_input && (ax != _dash_face_x || ay != _dash_face_y))
    {
        // Direction pressed a frame or two after the dash button: re-aim, and
        // redo the frames already dashed so it never visibly sets off wrong.
        bn::fixed old_scale = _dash_scale;
        _pos -= bn::fixed_point(_dash_dir.x() * _dash_travel, _dash_dir.y() * _dash_travel);
        _aim_dash(ax, ay, t);
        _dash_travel = _dash_travel * _dash_scale / old_scale;
        _pos += bn::fixed_point(_dash_dir.x() * _dash_travel, _dash_dir.y() * _dash_travel);
    }

    if(_dashing)
    {
        // Full speed for the hold, then ease out to the exit speed; the peak
        // speed is solved so the dash always covers dash_distance.
        int frames = bn::max(t.dash_frames, 1);
        bn::fixed distance = bn::fixed(t.dash_distance) * _dash_scale;
        bn::fixed v_end = run_speed * _dash_scale * t.exit_speed_pct / 100;
        bn::fixed shape_sum;

        for(int i = 0; i < frames; ++i)
        {
            shape_sum += dash_shape(i, frames, t.dash_hold_pct);
        }

        bn::fixed v_peak = v_end;

        if(shape_sum > 0 && distance > v_end * frames)
        {
            v_peak = v_end + (distance - v_end * frames) / shape_sum;
        }

        bn::fixed v = v_end + (v_peak - v_end) * dash_shape(_dash_t, frames, t.dash_hold_pct);
        _vel = bn::fixed_point(_dash_dir.x() * v, _dash_dir.y() * v);
        _dash_travel += v;
        ++_dash_t;

        if(_dash_t >= frames)
        {
            _dashing = false;
            _dash_ended = true;
            _iframes = t.iframes_after;
            _recharge = t.recharge_frames;

            if(has_input)
            {
                // Carry momentum into the run, in the direction now held.
                const dpad_dir& d = dpad(ax, ay);
                bn::fixed carry = run_speed * direction_scale(ax, ay, t.screen_even_pct) * t.exit_speed_pct / 100;
                _vel = bn::fixed_point(d.wx * carry, d.wy * carry);
                _face_x = ax;
                _face_y = ay;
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
            _face_x = ax;
            _face_y = ay;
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
        bn::fixed dir_speed = run_speed;

        if(has_input)
        {
            const dpad_dir& d = dpad(ax, ay);
            dir_speed = run_speed * direction_scale(ax, ay, t.screen_even_pct);
            target = bn::fixed_point(d.wx * dir_speed, d.wy * dir_speed);

            if(_speed < run_speed / 8)
            {
                _started_running = true;
            }
        }

        bn::fixed accel = dir_speed / bn::max(has_input ? t.accel_frames : t.stop_frames, 1);

        if(has_input && _vel.x() * target.x() + _vel.y() * target.y() < 0)
        {
            accel = accel * t.turn_boost_x10 / 10;  // reversing: grip harder so turns stay snappy
            _skidded = _speed > run_speed * 3 / 4;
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

    motor_probe.x = _pos.x().data();
    motor_probe.y = _pos.y().data();
    motor_probe.speed = _speed.data();
    motor_probe.dash_t = _dashing ? _dash_t : -1;
    motor_probe.charges = _charges;
    motor_probe.face = (_face_y + 1) * 3 + _face_x + 1;
}

}
