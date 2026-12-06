// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_8004232c.hpp"

namespace am3d::exe {

std::uint32_t capture_event_80042718(std::uint32_t carry_slot) {
    return carry_slot == 0u ? 4u : 5u;
}

bool flag_return_hit_800426b4(std::int32_t actor_x, std::int32_t actor_y,
                              std::int32_t flag_x, std::int32_t flag_y) {
    const std::int32_t x0 = (flag_x - 1) << 10;
    const std::int32_t y_span = (flag_y + 1) << 10;
    const std::int32_t y0 = 0x3ffff - y_span;
    const std::int32_t x1 = x0 + 0x800;
    const std::int32_t y1 = y0 + 0x800;
    return x0 < actor_x && actor_x < x1 && y0 < actor_y && actor_y < y1;
}

std::uint32_t player_wins_screen_80024190(std::uint32_t capture_event) {
    if (capture_event == 4u) {
        return 5u;
    }
    if (capture_event == 5u) {
        return 6u;
    }
    return 0u;
}

}  // namespace am3d::exe
