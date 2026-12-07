// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::platform {

// Bit index in PadState::buttons. A cleared bit means the control is held.
constexpr unsigned kPadBitDpadUp = 4u;
constexpr unsigned kPadBitDpadDown = 6u;
constexpr unsigned kPadBitDpadLeft = 7u;
constexpr unsigned kPadBitDpadRight = 5u;
constexpr unsigned kPadBitCross = 13u;

// Legacy synthetic diagnostic mapping, not SDK connection status.
// Direction/action values are provisional fixture inputs. Live gameplay uses
// PadState buttons and edges instead; see native-pad-boundary.md.
std::uint32_t menu_scan_pad_get_state(std::uint32_t port, std::uint16_t buttons);

}  // namespace am3d::platform