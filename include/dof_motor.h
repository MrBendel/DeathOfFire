#ifndef DOF_MOTOR_H
#define DOF_MOTOR_H

// The hero's movement: running, dashing and chained dashes. Shared by the
// Movement Lab and the real game so tuning in one is tuning in both.

#include "bn_fixed_point.h"

namespace dof
{
    // Every number here can be changed live in the Movement Lab (SELECT).
    struct motor_tuning
    {
        int run_speed_x100 = 125;   // top run speed, world units per frame x100
        int accel_frames = 5;       // frames from standing to top speed
        int stop_frames = 4;        // frames from top speed to standing
        int turn_boost_x10 = 20;    // extra grip when reversing (x10: 20 = twice as fast)
        int dash_distance = 30;     // world units covered by one dash
        int dash_frames = 9;        // how long a dash lasts
        int dash_charges = 2;       // dashes in a row before recharging (2 = double dash)
        int recharge_frames = 30;   // frames after the last dash ends until charges refill
        int chain_after = 4;        // frames into a dash before the next one can start
        int buffer_frames = 8;      // an early press still counts for this long
        int exit_speed_pct = 90;    // % of run speed carried out of a dash
        int iframes_after = 2;      // invulnerable frames after a dash ends
    };

    // The live tuning (RAM only), edited by the Movement Lab.
    motor_tuning& tuning();

    // Factory defaults, for "reset" in the lab.
    const motor_tuning& default_tuning();

    struct motor_input
    {
        int dx = 0;                 // d-pad, screen space: -1, 0, 1
        int dy = 0;
        bool dash_pressed = false;
    };

    class hero_motor
    {

    public:
        void reset(const bn::fixed_point& pos, int face_x, int face_y);

        void update(const motor_input& input, const motor_tuning& tuning, int wall_margin = 4, int bound_r = 56);

        [[nodiscard]] const bn::fixed_point& pos() const
        {
            return _pos;
        }

        void set_pos(const bn::fixed_point& p)
        {
            _pos = p;
        }

        [[nodiscard]] const bn::fixed_point& vel() const
        {
            return _vel;
        }

        // Last d-pad direction held (screen space), used for facing.
        [[nodiscard]] int face_x() const
        {
            return _face_x;
        }

        [[nodiscard]] int face_y() const
        {
            return _face_y;
        }

        [[nodiscard]] bool dashing() const
        {
            return _dashing;
        }

        [[nodiscard]] int dash_x() const
        {
            return _dash_face_x;
        }

        [[nodiscard]] int dash_y() const
        {
            return _dash_face_y;
        }

        // True only on the frame a dash starts / a dash chains from another.
        [[nodiscard]] bool dash_started() const
        {
            return _dash_started;
        }

        [[nodiscard]] bool chained() const
        {
            return _chained;
        }

        [[nodiscard]] int charges() const
        {
            return _charges;
        }

        [[nodiscard]] bool invulnerable() const
        {
            return _dashing || _iframes > 0;
        }

        // Current ground speed in world units per frame.
        [[nodiscard]] bn::fixed speed() const
        {
            return _speed;
        }

    private:
        bn::fixed_point _pos;
        bn::fixed_point _vel;
        bn::fixed_point _dash_dir;
        bn::fixed _speed;
        int _face_x = 0;
        int _face_y = 1;
        int _dash_face_x = 0;
        int _dash_face_y = 1;
        int _charges = 2;
        int _recharge = 0;
        int _buffer = 0;
        int _dash_t = 0;
        int _iframes = 0;
        bool _dashing = false;
        bool _dash_started = false;
        bool _chained = false;

        void _start_dash(const motor_input& input, const motor_tuning& tuning);
    };
}

#endif
