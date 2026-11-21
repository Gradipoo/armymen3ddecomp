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
    return 0;
}