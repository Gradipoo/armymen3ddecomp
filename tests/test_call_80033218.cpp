// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_80033218.hpp"

#include <cstdint>
#include <vector>

namespace {

int g_saw_call = 0;

void record_call(std::uint32_t a0, std::uint32_t a1, std::uint32_t a2, std::uint32_t a3) {
    if (a0 == 0x7eu && a1 == 0x33u && a2 == 0x44u && a3 == 0u) {
        g_saw_call = 1;
    }
}

}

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
    if (negative.word_c != 0x80000000u || negative.compared != 0 || negative.scaled_index != 0u ||
        negative.name_compared != 0) {
        return 1;
    }

    std::vector<std::uint8_t> positive_actor(0x10, 0);
    positive_actor[0x8] = 0x40;
    positive_actor[0xc] = 0x01;
    std::vector<std::uint8_t> slot(4, 0);
    slot[0] = 0x80;
    std::vector<std::uint8_t> record(0x78, 0);
    record[0x74] = 0x90;
    const am3d::exe::Call80033218Prefix matched = am3d::exe::call_80033218(
        0x11u, 0x22u, 0x33u, 0x44u, 0x14u, 0x18u, positive_actor.data(), slot.data(), record.data(),
        "mesh", "mesh");
    if (matched.compared != 1 || matched.word_8 != 0x40u || matched.table_address != 0x40u ||
        matched.table_word != 0x80u || matched.name_word != 0x90u || matched.name_compared != 1 ||
        matched.name_compare != 0 || matched.stack_14 != 0x14u || matched.match_word != 1u ||
        matched.match_copy != 1u) {
        return 1;
    }

    const am3d::exe::Call80033218Prefix unmatched = am3d::exe::call_80033218(
        0x11u, 0x22u, 0x33u, 0x44u, 0x14u, 0x18u, positive_actor.data(), slot.data(), record.data(),
        "mesh", "other");
    if (unmatched.name_compared != 1 || unmatched.name_compare == 0 || unmatched.match_word != 0u ||
        unmatched.match_copy != 0u) {
        return 1;
    }

    const am3d::exe::Call80033218Prefix skipped = am3d::exe::call_80033218(
        0x11u, 0x22u, 0x33u, 0x44u, 0x14u, 0x18u, actor.data(), slot.data(), record.data(), "mesh",
        "mesh");
    if (skipped.compared != 0 || skipped.word_8 != 0u || skipped.name_compared != 0 ||
        skipped.match_word != 0u || skipped.nonzero_c != 0) {
        return 1;
    }

    std::vector<std::uint8_t> linked(0x90, 0);
    record[0x68] = 0x00;
    record[0x69] = 0x02;
    linked[0x88] = 0xfe;
    linked[0x89] = 0xff;
    linked[0x8c] = 0x00;
    linked[0x8d] = 0x03;
    const am3d::exe::Call80033218Prefix taken = am3d::exe::call_80033218(
        0x11u, 0x22u, 0x33u, 0x44u, 0x14u, 0x18u, positive_actor.data(), slot.data(), record.data(),
        "mesh", "mesh", linked.data(), record_call);
    if (taken.nonzero_c != 1 || taken.link_68 != 0x200u || taken.call_a0 != 0x7eu ||
        taken.call_a1 != 0x33u || taken.call_a2 != 0x44u || taken.call_a3 != 0u ||
        taken.call_target != 0x300u || g_saw_call != 1 || taken.match_word != 1u) {
        return 1;
    }
    return 0;
}
