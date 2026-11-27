// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_80033218.hpp"

#include <cstdint>
#include <vector>

int main() {
    std::vector<std::uint8_t> actor(0x10, 0);
    actor[0xc] = 0x01;
    const am3d::exe::Call80033218Prefix positive = am3d::exe::call_80033218(
        0x11u, 0x22u, 0x33u, 0x44u, 0x14u, 0x18u, actor.data());
    if (positive.actor != 0x11u || positive.second != 0x22u || positive.third != 0x33u ||
        positive.fourth != 0x44u || positive.stack_14 != 0x14u || positive.stack_18 != 0x18u ||
        positive.index != 0u || positive.word_c != 1u || positive.compared != 1 ||
        positive.scaled_index != 0u) {
        return 1;
    }

    actor[0xc] = 0;
    const am3d::exe::Call80033218Prefix zero =
        am3d::exe::call_80033218(0x11u, 0x22u, 0x33u, 0x44u, 0x14u, 0x18u, actor.data());
    if (zero.compared != 0 || zero.scaled_index != 0u || zero.index != 0u) {
        return 1;
    }

    actor[0xc] = 0x00;
    actor[0xd] = 0x00;
    actor[0xe] = 0x00;
    actor[0xf] = 0x80;
    const am3d::exe::Call80033218Prefix negative =
        am3d::exe::call_80033218(0x11u, 0x22u, 0x33u, 0x44u, 0x14u, 0x18u, actor.data());
    if (negative.word_c != 0x80000000u || negative.compared != 0 || negative.scaled_index != 0u) {
        return 1;
    }
    return 0;
}
