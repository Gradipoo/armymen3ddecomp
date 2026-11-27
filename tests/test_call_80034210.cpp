// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_80034210.hpp"

#include <cstdint>
#include <vector>

namespace {

std::uint32_t g_seen = 0;

void record_greensarge(std::uint32_t value) {
    g_seen = value;
}

}

int main() {
    std::vector<std::uint8_t> actor(0x20, 0);
    actor[0x1c] = 0x34;
    actor[0x1d] = 0x12;
    actor[0x1e] = 0x00;
    actor[0x1f] = 0x80;
    const am3d::exe::Call80034210Prefix match = am3d::exe::call_80034210(
        0x11u, 0x3b640u, 0x1f29fu, 0x20u, "greensarge1", 0x14u, actor.data(), record_greensarge);
    if (match.actor != 0x11u || match.world_x != 0x3b640u || match.world_z != 0x1f29fu ||
        match.third != 0x20u || match.sixth != 0x14u || match.name_compare != 0 ||
        match.actor_word_1c != 0x80001234u || match.greensarge != 0x800c0170u ||
        g_seen != 0x800c0170u) {
        return 1;
    }
    g_seen = 0;
    const char* other_name = "jeep";
    const auto other_word = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(other_name));
    const am3d::exe::Call80034210Prefix other =
        am3d::exe::call_80034210(0x11u, 0x3b640u, 0x1f29fu, 0x20u, other_name, 0x14u, actor.data(),
                                 record_greensarge);
    if (other.world_x != 0x3b640u || other.world_z != 0x1f29fu || other.name_compare == 0 ||
        other.greensarge != 0 || other.actor_word_1c != 0x80001234u || g_seen != other_word ||
        other_word == 0u) {
        return 1;
    }
    return 0;
}
