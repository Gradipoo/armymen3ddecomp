// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_80034210.hpp"

#include <cstdint>
#include <vector>

namespace {

std::uint32_t g_seen = 0;
std::uint32_t g_a0 = 0;
std::uint32_t g_a1 = 0;
std::uint32_t g_a2 = 0;
std::uint32_t g_a3 = 1;

void record_greensarge(std::uint32_t value) {
    g_seen = value;
}

void record_indirect(std::uint32_t a0, std::uint32_t a1, std::uint32_t a2, std::uint32_t a3) {
    g_a0 = a0;
    g_a1 = a1;
    g_a2 = a2;
    g_a3 = a3;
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
        match.zero_s2 != 0 || g_seen != 0x800c0170u) {
        return 1;
    }
    g_seen = 0;
    const char* other_name = "jeep";
    const auto other_word = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(other_name));
    const am3d::exe::Call80034210Prefix other =
        am3d::exe::call_80034210(0x11u, 0x3b640u, 0x1f29fu, 0x20u, other_name, 0x14u, actor.data(),
                                 record_greensarge);
    if (other.world_x != 0x3b640u || other.world_z != 0x1f29fu || other.name_compare == 0 ||
        other.greensarge != 0 || other.actor_word_1c != 0x80001234u || other.zero_s2 != 0 ||
        g_seen != other_word || other_word == 0u) {
        return 1;
    }

    std::vector<std::uint8_t> linked(0x6c, 0);
    linked[0x68] = 0x40;
    linked[0x69] = 0x20;
    linked[0x6a] = 0x00;
    linked[0x6b] = 0x80;
    std::vector<std::uint8_t> table(0x90, 0);
    table[0x88] = 0xf0;
    table[0x89] = 0xff;
    table[0x8c] = 0x00;
    table[0x8d] = 0x00;
    table[0x8e] = 0x01;
    table[0x8f] = 0x80;
    const am3d::exe::Call80034210Prefix zero = am3d::exe::call_80034210(
        0x11u, 0x3b640u, 0x1f29fu, 0x20u, "greensarge1", 0u, actor.data(), record_greensarge,
        linked.data(), table.data(), record_indirect);
    if (zero.zero_s2 != 1 || zero.zero_s2_link != 0x80002040u || zero.zero_s2_a0 != 0x80001224u ||
        zero.zero_s2_a1 != 0x3b640u || zero.zero_s2_a2 != 0x1f29fu || zero.zero_s2_a3 != 0u ||
        zero.zero_s2_target != 0x80010000u || zero.greensarge != 0x800c0170u ||
        g_a0 != 0x80001224u || g_a1 != 0x3b640u || g_a2 != 0x1f29fu || g_a3 != 0u) {
        return 1;
    }
    const am3d::exe::Call80034210Prefix zero_other = am3d::exe::call_80034210(
        0x11u, 0x3b640u, 0x1f29fu, 0x20u, other_name, 0u, actor.data(), record_greensarge,
        linked.data(), table.data(), record_indirect);
    if (zero_other.zero_s2 != 1 || zero_other.name_compare == 0 ||
        zero_other.zero_s2_a0 != 0x80001224u || zero_other.greensarge != 0u) {
        return 1;
    }
    return 0;
}
