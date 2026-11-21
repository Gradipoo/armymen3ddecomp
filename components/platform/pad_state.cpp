// SPDX-License-Identifier: GPL-3.0-or-later
#include "pad_state.hpp"

namespace am3d::platform {

PadState advance_pad_state(const PadState& previous, bool connected,
                           std::uint16_t buttons, bool quit) {
    PadState next{};
    next.connected = connected;
    next.buttons = connected ? buttons : 0xffffu;
    next.quit = previous.quit || quit;
    const std::uint16_t old = previous.connected ? previous.held() : 0u;
    const std::uint16_t changed = old ^ next.held();
    next.pressed = changed & next.held();
    next.released = changed & next.buttons;
    return next;
}

}  // namespace am3d::platform
