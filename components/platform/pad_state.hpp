// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::platform {

// Host input snapshot. These fields are not SDK PadGetState return values.
struct PadState {
    bool quit = false;
    // Digital pad bits are active low. All released is 0xffff.
    std::uint16_t buttons = 0xffff;
    bool connected = false;
    // Edge masks are active high and last for one poll only.
    std::uint16_t pressed = 0;
    std::uint16_t released = 0;
    // The two sources before they are folded into buttons. Active low.
    // controller is 0xffff when no controller is attached.
    std::uint16_t keyboard = 0xffff;
    std::uint16_t controller = 0xffff;
    bool has_controller = false;

    std::uint16_t held() const {
        return static_cast<std::uint16_t>(~buttons);
    }
};

// A disconnect releases held controls; a reconnect can create fresh presses.
// See docs/research/re/native-pad-boundary.md for the host policy and evidence.
PadState advance_pad_state(const PadState& previous, bool connected,
                           std::uint16_t buttons, bool quit);

}  // namespace am3d::platform
