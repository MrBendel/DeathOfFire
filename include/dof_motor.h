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
        int accel_frames = 3;       // frames from standing to top speed
        int stop_frames = 3;        // frames from top speed to standing
        int turn_boost_x10 = 20;    // extra grip when reversing (x10: 20 = twice as fast)
        int screen_even_pct = 40;   // 0: same floor speed every way; 100: same screen speed every way
        int dash_distance = 30;     // world units covered by one dash
        int dash_frames = 8;        // how long a dash lasts
        int dash_hold_pct = 55;     // % of the dash spent at full speed before easing out
        int dash_charges = 2;       // dashes in a row before recharging (2 = double dash)
        int recharge_frames = 30;   // frames after the last dash ends until charges refill
        int chain_after = 5;        // frames into a dash before the next one can start
        int buffer_frames = 8;      // an early press still counts for this long
        int aim_frames = 2;         // a dash can still be re-aimed this many frames in
        int diag_grace = 3;         // frames a released diagonal still counts (d-pads let go one side first)
        int exit_speed_pct = 90;    // % of run speed carried out of a dash
        int iframes_after = 2;      // invulnerable frames after a dash ends
    };

    // Speed multiplier for a d-pad direction (see screen_even_pct).
    [[nodiscard]] bn::fixed direction_scale(int dx, int dy, int screen_even_pct);

    // The last motor update, in a fixed place in RAM for the test harness
    // (watch dof::motor_probe). Values are raw 20.12 fixed point.
    struct motor_probe_t
    {
        int x;
        int y;
        int speed;
        int dash_t;     // frames into the current dash, -1 when not dashing
        int charges;
        int face;       // (face_y + 1) * 3 + face_x + 1
    };

    extern motor_probe_t motor_probe;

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

        // True only on the frame a dash ends without chaining into another.
        [[nodiscard]] bool dash_ended() const
        {
            return _dash_ended;
        }

        // True only on the frame the hero sets off from standing.
        [[nodiscard]] bool started_running() const
        {
            return _started_running;
        }

        // True only on the frame a fast run is reversed (a skid).
        [[nodiscard]] bool skidded() const
        {
            return _skidded;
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
        bn::fixed _dash_scale = 1;
        bn::fixed _dash_travel;     // distance covered by the current dash so far
        int _face_x = 0;
        int _face_y = 1;
        int _dash_face_x = 0;
        int _dash_face_y = 1;
        int _charges = 2;
        int _recharge = 0;
        int _buffer = 0;
        int _dash_t = 0;
        int _iframes = 0;
        int _diag_x = 0;
        int _diag_y = 0;
        int _since_diag = 99;
        bool _dashing = false;
        bool _dash_started = false;
        bool _chained = false;
        bool _dash_ended = false;
        bool _started_running = false;
        bool _skidded = false;

        void _aim_dash(int ax, int ay, const motor_tuning& tuning);
        void _start_dash(int ax, int ay, const motor_tuning& tuning);
    };
}

#endif
