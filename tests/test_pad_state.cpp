// SPDX-License-Identifier: GPL-3.0-or-later
#include "pad_state.hpp"

int main() {
    using am3d::platform::advance_pad_state;
    am3d::platform::PadState pad{};
    // Up and Cross use the existing SDL digital pad bit layout.
    constexpr std::uint16_t up = 0x0010u;
    constexpr std::uint16_t cross = 0x4000u;
    pad = advance_pad_state(pad, true, 0xffffu, false);
    if (!pad.connected || pad.held() || pad.pressed || pad.released) return 1;
    pad = advance_pad_state(pad, true, static_cast<std::uint16_t>(~up), false);
    if (pad.held() != up || pad.pressed != up || pad.released) return 2;
    pad = advance_pad_state(pad, true, static_cast<std::uint16_t>(~up), false);
    if (pad.pressed || pad.released || pad.held() != up) return 3;
    pad = advance_pad_state(pad, true, static_cast<std::uint16_t>(~cross), false);
    if (pad.held() != cross || pad.pressed != cross || pad.released != up) return 4;
    pad = advance_pad_state(pad, true, static_cast<std::uint16_t>(~(up | cross)), false);
    if (pad.held() != (up | cross) || pad.pressed != up || pad.released) return 5;
    // Ignore stale raw bits after unplugging and release all held controls once.
    pad = advance_pad_state(pad, false, 0u, false);
    if (pad.connected || pad.buttons != 0xffffu || pad.pressed ||
        pad.released != (up | cross)) return 6;
    pad = advance_pad_state(pad, false, 0u, false);
    if (pad.pressed || pad.released || pad.held()) return 7;
    pad = advance_pad_state(pad, true, static_cast<std::uint16_t>(~cross), false);
    if (!pad.connected || pad.pressed != cross || pad.released) return 8;
    pad = advance_pad_state(pad, true, 0xffffu, true);
    if (!pad.quit || pad.released != cross || pad.pressed) return 9;
    pad = advance_pad_state(pad, true, 0xffffu, false);
    if (!pad.quit || pad.released || pad.pressed) return 10;
    return 0;
}
