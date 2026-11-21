// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "mission_movement_slice.hpp"

#include <cstdint>

namespace am3d::exe {

// Matches prototype task 8 Cross frames. Not cited from retail gameplay yet.
constexpr std::int32_t kAlp1CrossForwardStep = 16;
constexpr std::int32_t kAlp1DpadAxisStep = 1;
// SDL active-low Cross on the native pad boundary.
constexpr std::uint16_t kAlp1NativeCrossBit = 1u << 14;

struct Alp1TerrainPatch;

// Behavior reference: docs/research/re/native-alp1-live-movement.md.
void step_alp1_live_buttons(MissionMovementStartState& world, std::uint16_t held_buttons);
// When patch is non-null, a step that leaves the patch bounds is rejected.
void step_alp1_live_buttons_bounded(MissionMovementStartState& world, std::uint16_t held_buttons,
                                    const Alp1TerrainPatch* patch);

}  // namespace am3d::exe