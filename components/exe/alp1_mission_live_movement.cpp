// SPDX-License-Identifier: GPL-3.0-or-later
#include "alp1_mission_live_movement.hpp"

#include "alp1_terrain_patch.hpp"

#include <algorithm>
#include <limits>

namespace am3d::exe {

void step_alp1_live_buttons(MissionMovementStartState& world, std::uint16_t held_buttons) {
    const auto move = [](std::int32_t value, std::int32_t delta) {
        return static_cast<std::int32_t>(std::clamp<std::int64_t>(
            std::int64_t(value) + delta, std::numeric_limits<std::int32_t>::min(),
            std::numeric_limits<std::int32_t>::max()));
    };
    const int dx =
        int((held_buttons >> 5) & 1u) - int((held_buttons >> 7) & 1u);
    const int dy =
        int((held_buttons >> 6) & 1u) - int((held_buttons >> 4) & 1u);
    if (dx != 0) {
        world.x = move(world.x, dx * kAlp1DpadAxisStep);
    }
    if (dy != 0) {
        world.z = move(world.z, -dy * kAlp1DpadAxisStep);
    }
    if ((held_buttons & kAlp1NativeCrossBit) != 0u) {
        world.z = move(world.z, kAlp1CrossForwardStep);
    }
}

void step_alp1_live_buttons_bounded(MissionMovementStartState& world,
                                    std::uint16_t held_buttons,
                                    const Alp1TerrainPatch* patch) {
    const MissionMovementStartState before = world;
    step_alp1_live_buttons(world, held_buttons);
    if (patch != nullptr && !alp1_world_inside_terrain_patch(world, *patch)) {
        world = before;
    }
}

}  // namespace am3d::exe