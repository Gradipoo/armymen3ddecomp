// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_80033218.hpp"

#include <cstddef>
#include <cstdint>

namespace am3d::exe {
namespace {

constexpr std::size_t kActorWordC = 0xc;

std::uint32_t load_le(const std::uint8_t* src) {
    return static_cast<std::uint32_t>(src[0]) | (static_cast<std::uint32_t>(src[1]) << 8) |
           (static_cast<std::uint32_t>(src[2]) << 16) | (static_cast<std::uint32_t>(src[3]) << 24);
}

}

// Behavior reference: docs/research/re/call-80033218.md.
Call80033218Prefix call_80033218(std::uint32_t actor, std::uint32_t second, std::uint32_t third,
                                 std::uint32_t fourth, std::uint32_t stack_14, std::uint32_t stack_18,
                                 const std::uint8_t* actor_bytes) {
    Call80033218Prefix kept;
    kept.actor = actor;
    kept.second = second;
    kept.third = third;
    kept.fourth = fourth;
    kept.stack_14 = stack_14;
    kept.stack_18 = stack_18;
    kept.index = 0;
    kept.word_c = 0;
    kept.compared = 0;
    kept.scaled_index = 0;
    if (actor_bytes != nullptr) {
        kept.word_c = load_le(actor_bytes + kActorWordC);
        const auto signed_word = static_cast<std::int32_t>(kept.word_c);
        kept.compared = static_cast<std::int32_t>(kept.index) < signed_word ? 1 : 0;
    }
    // The delay slot shifts the zero index. Both sides leave that result at zero.
    kept.scaled_index = kept.index << 2;
    // gap: beq at 0x80033264 compares the slt result with zero. The side is not known.
    return kept;
}

}
