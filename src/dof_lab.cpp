// The Movement Lab: an endless empty floor to make moving feel good before anything else.
//
//   SELECT  open / close the tuning panel (up/down pick, left/right change, A reset one)
//   L       slow motion on / off
//   R       back to the centre
//   START   back to the title

#include "dof_scenes.h"

#include "bn_core.h"
#include "bn_keypad.h"
#include "bn_string.h"
#include "bn_vector.h"
#include "bn_camera_ptr.h"
#include "bn_sprite_ptr.h"
#include "bn_regular_bg_ptr.h"
#include "bn_bg_palettes.h"
#include "bn_sprite_text_generator.h"

#include "bn_regular_bg_items_lab_floor.h"
#include "bn_sound_items.h"

#include "common_variable_8x8_sprite_font.h"

#include "dof_iso.h"
#include "dof_motor.h"
#include "dof_avatar.h"

namespace dof
{

namespace
{
    struct knob
    {
        const char* name;
        int motor_tuning::* field;
        int step;
        int min;
        int max;
        int decimals;  // 2: value is shown divided by 100
    };

    constexpr knob knobs[] = {
        { "Run speed", &motor_tuning::run_speed_x100, 5, 30, 400, 2 },
        { "Accel frames", &motor_tuning::accel_frames, 1, 1, 40, 0 },
        { "Stop frames", &motor_tuning::stop_frames, 1, 1, 40, 0 },
        { "Turn grip x10", &motor_tuning::turn_boost_x10, 2, 10, 60, 0 },
        { "Even screen %", &motor_tuning::screen_even_pct, 10, 0, 100, 0 },
        { "Dash distance", &motor_tuning::dash_distance, 2, 6, 100, 0 },
        { "Dash frames", &motor_tuning::dash_frames, 1, 2, 40, 0 },
        { "Dash full speed %", &motor_tuning::dash_hold_pct, 5, 0, 100, 0 },
        { "Dash charges", &motor_tuning::dash_charges, 1, 1, 4, 0 },
        { "Recharge frames", &motor_tuning::recharge_frames, 2, 0, 180, 0 },
        { "Chain after", &motor_tuning::chain_after, 1, 0, 30, 0 },
        { "Input buffer", &motor_tuning::buffer_frames, 1, 0, 30, 0 },
        { "Dash aim frames", &motor_tuning::aim_frames, 1, 0, 8, 0 },
        { "Diagonal grace", &motor_tuning::diag_grace, 1, 0, 10, 0 },
        { "Exit speed %", &motor_tuning::exit_speed_pct, 10, 0, 200, 0 },
        { "I-frames after", &motor_tuning::iframes_after, 1, 0, 30, 0 },
    };

    constexpr int knobs_count = sizeof(knobs) / sizeof(knobs[0]);

    bn::string<24> format_value(const knob& k, int value)
    {
        bn::string<24> s;

        if(k.decimals == 2)
        {
            s += bn::to_string<8>(value / 100);
            s += ".";
            int frac = value % 100;

            if(frac < 10)
            {
                s += "0";
            }

            s += bn::to_string<8>(frac);
        }
        else
        {
            s += bn::to_string<8>(value);
        }

        return s;
    }

    class lab
    {

    public:
        explicit lab(int hero_variant) :
            _camera(bn::camera_ptr::create(0, 0)),
            _bg(bn::regular_bg_items::lab_floor.create_bg(0, 0)),
            _avatar(_camera),
            _text(common::variable_8x8_sprite_font)
        {
            _bg.set_camera(_camera);
            _avatar.set_hero_variant(hero_variant);
            _motor.reset(bn::fixed_point(0, 0), 0, 1);
            show_help();
        }

        scene run()
        {
            fade_from_black();

            while(true)
            {
                if(bn::keypad::start_pressed())
                {
                    fade_to_black();
                    return scene::title;
                }

                if(bn::keypad::select_pressed())
                {
                    toggle_panel();
                }

                if(_panel_open)
                {
                    update_panel();
                }
                else
                {
                    if(bn::keypad::l_pressed())
                    {
                        _slow = ! _slow;
                        show_help();
                    }

                    if(bn::keypad::r_pressed())
                    {
                        _motor.reset(bn::fixed_point(0, 0), _motor.face_x(), _motor.face_y());
                        _avatar.clear_effects();
                        _cam_pos = bn::fixed_point();
                        _camera.set_position(0, 0);
                    }

                    // In slow motion the world steps every 4th frame; input is still read every frame.
                    _pending.dash_pressed |= bn::keypad::b_pressed();
                    ++_frame;

                    if(! _slow || _frame % 4 == 0)
                    {
                        _pending.dx = int(bn::keypad::right_held()) - int(bn::keypad::left_held());
                        _pending.dy = int(bn::keypad::down_held()) - int(bn::keypad::up_held());
                        _motor.update(_pending, tuning(), 0, endless);

                        if(_motor.dash_started())
                        {
                            bn::sound_items::sfx_dash.play(_motor.chained() ? 0.6 : 0.45, _motor.chained() ? 1.25 : 1, 0);
                        }

                        _avatar.update(_motor, tuning().dash_charges);
                        update_camera();
                        _pending = motor_input();
                    }
                }

                bn::core::update();
            }
        }

    private:
        bn::camera_ptr _camera;
        bn::regular_bg_ptr _bg;
        hero_motor _motor;
        hero_avatar _avatar;
        bn::sprite_text_generator _text;
        bn::vector<bn::sprite_ptr, 16> _help;
        bn::vector<bn::sprite_ptr, 100> _panel;
        motor_input _pending;
        int _selected = 0;
        int _hold = 0;
        int _frame = 0;
        bool _panel_open = false;
        bool _slow = false;
        bn::fixed_point _cam_pos;

        // The floor repeats, so the hero never meets a wall here.
        static constexpr int endless = 30000;

        void update_camera()
        {
            // Follow with a little lead in the direction of travel, so a dash
            // opens up space ahead instead of running off the screen edge.
            bn::fixed_point lead(_motor.pos().x() + _motor.vel().x() * 6, _motor.pos().y() + _motor.vel().y() * 6);
            bn::fixed_point target = project(lead, hero_lift);
            _cam_pos += (target - _cam_pos) / 8;
            _camera.set_position(_cam_pos.x().round_integer(), _cam_pos.y().round_integer());
        }

        void show_help()
        {
            _help.clear();
            _text.set_center_alignment();
            _text.generate(0, 70, _slow ? "SLOW MOTION   L normal speed" : "SELECT tune   L slow-mo   R recentre",
                           _help);
            _text.set_right_alignment();
            _text.generate(116, -74, "MOVEMENT LAB", _help);
        }

        void toggle_panel()
        {
            _panel_open = ! _panel_open;
            bn::sound_items::sfx_select.play(0.4);

            if(_panel_open)
            {
                dim_bg(0.6);
                _help.clear();
                draw_panel();
            }
            else
            {
                dim_bg(0);
                _panel.clear();
                show_help();
            }
        }

        void draw_panel()
        {
            _panel.clear();
            motor_tuning& t = tuning();
            int first = bn::max(0, bn::min(_selected - 4, knobs_count - 9));

            for(int row = 0; row < 9 && first + row < knobs_count; ++row)
            {
                int i = first + row;
                const knob& k = knobs[i];
                int y = -60 + row * 12;
                _text.set_left_alignment();
                bn::string<32> label = i == _selected ? "> " : "   ";
                label += k.name;
                _text.generate(-104, y, label, _panel);
                _text.set_right_alignment();
                bn::string<24> value = format_value(k, t.*(k.field));

                if(t.*(k.field) != default_tuning().*(k.field))
                {
                    value += " *";
                }

                _text.generate(104, y, value, _panel);
            }

            _text.set_center_alignment();
            _text.generate(0, 58, "left/right change   A default", _panel);
            _text.generate(0, 70, "SELECT back to moving   * = changed", _panel);
        }

        void update_panel()
        {
            bool dirty = false;

            if(bn::keypad::up_pressed())
            {
                _selected = (_selected + knobs_count - 1) % knobs_count;
                dirty = true;
            }
            else if(bn::keypad::down_pressed())
            {
                _selected = (_selected + 1) % knobs_count;
                dirty = true;
            }

            // Left/right: one step per press, then repeating while held.
            int dir = int(bn::keypad::right_held()) - int(bn::keypad::left_held());

            if(dir == 0)
            {
                _hold = 0;
            }
            else
            {
                ++_hold;

                if(_hold == 1 || (_hold > 16 && _hold % 3 == 0))
                {
                    const knob& k = knobs[_selected];
                    int& value = tuning().*(k.field);
                    value = bn::clamp(value + dir * k.step, k.min, k.max);
                    dirty = true;
                }
            }

            if(bn::keypad::a_pressed())
            {
                const knob& k = knobs[_selected];
                tuning().*(k.field) = default_tuning().*(k.field);
                dirty = true;
            }

            if(dirty)
            {
                draw_panel();
            }
        }
    };
}

scene lab_scene(int hero_variant)
{
    lab l(hero_variant);
    return l.run();
}

}
