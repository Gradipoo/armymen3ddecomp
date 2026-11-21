// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "mission_movement_slice.hpp"

#include <cstdint>

namespace am3d::exe {

// Matches prototype task 8 Cross frames. Not cited from retail gameplay yet.
constexpr std::int32_t kAlp1CrossForwardStep = 16;
constexpr std::int32_t kAlp1DpadAxisStep = 1;
// Host turn rate until a retail value is cited.
constexpr std::int32_t kAlp1TurnDegreesPerStep = 5;
// SDL active-low Cross on the native pad boundary.
constexpr std::uint16_t kAlp1NativeCrossBit = 1u << 14;

struct Alp1HeadingStep {
    std::int32_t dx = 0;
    std::int32_t dz = 0;
};

// Host stand-in: PAD low heading word is treated as degrees modulo 360.
// Heading zero is +Z, increasing toward +X. See native-alp1-live-movement.md.
Alp1HeadingStep alp1_cross_forward_step(std::int32_t heading);
std::int32_t alp1_normalize_heading(std::int32_t heading);

struct Alp1TerrainPatch;

// Behavior reference: docs/research/re/native-alp1-live-movement.md.
void step_alp1_live_buttons(MissionMovementStartState& world, std::uint16_t held_buttons);
// When patch is non-null, a step that leaves the patch bounds is rejected.
void step_alp1_live_buttons_bounded(MissionMovementStartState& world, std::uint16_t held_buttons,
                                    const Alp1TerrainPatch* patch);

}  // namespace am3d::exe