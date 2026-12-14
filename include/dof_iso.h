#ifndef DOF_ISO_H
#define DOF_ISO_H

// 2:1 isometric helpers. Gameplay runs in "world" floor coordinates: a square
// of side 2 * arena_r, drawn as a diamond. Positions are ground points (feet).

#include "bn_fixed_point.h"

namespace dof
{
    // Half size of the floor square in world units (matches scripts/make_standins.py).
    constexpr int arena_r = 56;

    // Screen y of the diamond centre, relative to the screen centre.
    constexpr int arena_screen_y = 8;

    // How far above its ground point the hero sprite's centre is drawn.
    constexpr int hero_lift = 13;

    [[nodiscard]] inline bn::fixed_point project(const bn::fixed_point& world, int lift = 0)
    {
        return bn::fixed_point(world.x() - world.y(), (world.x() + world.y()) / 2 + arena_screen_y - lift);
    }

    // Nearer the viewer (bigger wx + wy) draws on top: lower z order.
    [[nodiscard]] inline int depth_z(const bn::fixed_point& world)
    {
        return -((world.x() + world.y()).round_integer() / 4);
    }

    // D-pad direction (screen) -> world direction. Diagonals run along the
    // isometric grid lines, like the walls; straight presses run across them.
    struct dpad_dir
    {
        bn::fixed wx;
        bn::fixed wy;
        int screen_angle;  // counter-clockwise from east, for rotating effects
    };

    // Indexed [dy + 1][dx + 1].
    constexpr dpad_dir dpad_dirs[3][3] = {
        { { -1, 0, 153 }, { -0.7071, -0.7071, 90 }, { 0, -1, 27 } },
        { { -0.7071, 0.7071, 180 }, { 0, 0, 0 }, { 0.7071, -0.7071, 0 } },
        { { 0, 1, 207 }, { 0.7071, 0.7071, 270 }, { 1, 0, 333 } },
    };

    [[nodiscard]] inline const dpad_dir& dpad(int dx, int dy)
    {
        return dpad_dirs[dy + 1][dx + 1];
    }
}

#endif
