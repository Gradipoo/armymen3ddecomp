// SPDX-License-Identifier: GPL-3.0-or-later
#include "alp1_mission_live_movement.hpp"

int main() {
    const auto north = am3d::exe::alp1_cross_forward_step(0);
    if (north.dx != 0 || north.dz != am3d::exe::kAlp1CrossForwardStep) {
        return 1;
    }
    const auto east = am3d::exe::alp1_cross_forward_step(90);
    if (east.dx != am3d::exe::kAlp1CrossForwardStep || east.dz != 0) {
        return 2;
    }
    const auto spawn = am3d::exe::alp1_cross_forward_step(50);
    if (spawn.dx != 12 || spawn.dz != 10) {
        return 3;
    }
    am3d::exe::MissionMovementStartState world{0, 0, 350};
    constexpr std::uint16_t kRightHeld = 1u << 5;
    am3d::exe::step_alp1_live_buttons(world, kRightHeld);
    if (world.heading != 355) {
        return 4;
    }
    am3d::exe::step_alp1_live_buttons(world, kRightHeld);
    if (world.heading != 0) {
        return 5;
    }
    if (world.x != 0 || world.z != 0) {
        return 6;
    }
    return 0;
}