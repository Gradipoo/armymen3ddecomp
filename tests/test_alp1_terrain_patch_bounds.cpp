// SPDX-License-Identifier: GPL-3.0-or-later
#include "alp1_mission_live_movement.hpp"
#include "alp1_terrain_patch.hpp"

int main() {
    am3d::exe::Alp1TerrainPatch patch{};
    patch.origin_x = 42;
    patch.origin_z = 1244;
    const auto bounds = am3d::exe::alp1_terrain_patch_bounds(patch);
    if (bounds.min_x != 42 || bounds.max_x != 57 || bounds.min_z != 1244 || bounds.max_z != 1259) {
        return 1;
    }
    am3d::exe::MissionMovementStartState world{50, 1259, 50};
    constexpr std::uint16_t kCrossHeld = am3d::exe::kAlp1NativeCrossBit;
    constexpr std::uint16_t kRightHeld = 1u << 5;
    am3d::exe::step_alp1_live_buttons_bounded(world, kCrossHeld, &patch);
    if (world.z != 1259) {
        return 2;
    }
    world = {50, 1259, 50};
    constexpr std::uint16_t kUpHeld = 1u << 4;
    am3d::exe::step_alp1_live_buttons_bounded(world, kUpHeld, &patch);
    if (world.z != 1259) {
        return 3;
    }
    world = {50, 1243, 0};
    am3d::exe::step_alp1_live_buttons_bounded(world, kCrossHeld, &patch);
    if (world.z != 1259 || world.x != 50) {
        return 4;
    }
    world = {50, 1252, 50};
    am3d::exe::step_alp1_live_buttons_bounded(world, kCrossHeld, &patch);
    if (world.z != 1252) {
        return 5;
    }
    return 0;
}