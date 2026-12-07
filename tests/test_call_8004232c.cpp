// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_8004232c.hpp"

#include <cstdint>

int main() {
    if (am3d::exe::capture_event_80042718(0u) != 4u) {
        return 1;
    }
    if (am3d::exe::capture_event_80042718(1u) != 5u) {
        return 2;
    }
    if (am3d::exe::player_wins_screen_80024190(4u) != 5u) {
        return 3;
    }
    if (am3d::exe::player_wins_screen_80024190(5u) != 6u) {
        return 4;
    }
    if (am3d::exe::player_wins_screen_80024190(6u) != 0u) {
        return 5;
    }

    const std::int32_t flag_x = 93;
    const std::int32_t flag_y = 199;
    const std::int32_t hit_x = flag_x << 10;
    const std::int32_t hit_y = 0x3ffff - (flag_y << 10);
    if (!am3d::exe::flag_return_hit_800426b4(hit_x, hit_y, flag_x, flag_y)) {
        return 6;
    }
    const std::int32_t miss_y = 0x3ffff - (196 << 10);
    if (am3d::exe::flag_return_hit_800426b4(hit_x, miss_y, flag_x, flag_y)) {
        return 7;
    }
    if (am3d::exe::flag_return_hit_800426b4(hit_x, hit_y, 35, 117)) {
        return 8;
    }
    return 0;
}
