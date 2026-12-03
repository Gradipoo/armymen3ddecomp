// SPDX-License-Identifier: GPL-3.0-or-later
#include "alp1_mission_live_movement.hpp"

#include "alp1_terrain_patch.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace am3d::exe {

std::int32_t alp1_normalize_heading(std::int32_t heading) {
    std::int32_t normalized = heading % 360;
    if (normalized < 0) {
        normalized += 360;
    }
    return normalized;
}

Alp1HeadingStep alp1_cross_forward_step(std::int32_t heading) {
    constexpr double pi = 3.14159265358979323846;
    double degrees = std::fmod(static_cast<double>(heading), 360.0);
    if (degrees < 0.0) {
        degrees += 360.0;
    }
    const double radians = degrees * pi / 180.0;
    Alp1HeadingStep step{};
    step.dx = static_cast<std::int32_t>(std::lround(std::sin(radians) *
                                                    static_cast<double>(kAlp1CrossForwardStep)));
    step.dz = static_cast<std::int32_t>(std::lround(std::cos(radians) *
                                                    static_cast<double>(kAlp1CrossForwardStep)));
    return step;
}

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
    if (dx > 0) {
        world.heading = alp1_normalize_heading(world.heading + kAlp1TurnDegreesPerStep);
    } else if (dx < 0) {
        world.heading = alp1_normalize_heading(world.heading - kAlp1TurnDegreesPerStep);
    }
    if (dy != 0) {
        world.z = move(world.z, -dy * kAlp1DpadAxisStep);
    }
    if ((held_buttons & kAlp1NativeCrossBit) != 0u) {
        const Alp1HeadingStep forward = alp1_cross_forward_step(world.heading);
        world.x = move(world.x, forward.dx);
        world.z = move(world.z, forward.dz);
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
