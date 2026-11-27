// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_80033218.hpp"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace am3d::exe {
namespace {

constexpr std::size_t kActorWord8 = 0x8;
constexpr std::size_t kActorWordC = 0xc;
constexpr std::size_t kRecordName = 0x74;

std::uint32_t load_le(const std::uint8_t* src) {
    return static_cast<std::uint32_t>(src[0]) | (static_cast<std::uint32_t>(src[1]) << 8) |
           (static_cast<std::uint32_t>(src[2]) << 16) | (static_cast<std::uint32_t>(src[3]) << 24);
}

}

// Behavior reference: docs/research/re/call-80033218.md,
// docs/research/re/call-8003326c.md, and docs/research/re/call-8003329c.md.
Call80033218Prefix call_80033218(std::uint32_t actor, std::uint32_t second, std::uint32_t third,
                                 std::uint32_t fourth, std::uint32_t stack_14, std::uint32_t stack_18,
                                 const std::uint8_t* actor_bytes, const std::uint8_t* slot_bytes,
                                 const std::uint8_t* record_bytes, const char* stack_text,
                                 const char* record_text) {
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
    kept.word_8 = 0;
    kept.table_address = 0;
    kept.table_word = 0;
    kept.name_word = 0;
    kept.name_compared = 0;
    kept.name_compare = 0;
    kept.match_word = 0;
    kept.match_copy = 0;
    if (actor_bytes != nullptr) {
        kept.word_c = load_le(actor_bytes + kActorWordC);
        const auto signed_word = static_cast<std::int32_t>(kept.word_c);
        kept.compared = static_cast<std::int32_t>(kept.index) < signed_word ? 1 : 0;
    }
    // The delay slot shifts the zero index. Both sides leave that result at zero.
    kept.scaled_index = kept.index << 2;
    // beq at 0x80033264. A nonzero slt result is this fall-through.
    if (kept.compared == 0) {
        // gap: taken target at 0x8003329c. The word at offset 0xc is not greater than zero.
        return kept;
    }
    if (actor_bytes != nullptr) {
        kept.word_8 = load_le(actor_bytes + kActorWord8);
    }
    kept.table_address = kept.word_8 + kept.scaled_index;
    if (slot_bytes != nullptr) {
        kept.table_word = load_le(slot_bytes);
    }
    if (record_bytes != nullptr) {
        kept.name_word = load_le(record_bytes + kRecordName);
    }
    // jal at 0x80033284 is strcmp. a0 is the stack word. a1 is the word at offset 0x74.
    if (stack_text != nullptr && record_text != nullptr) {
        kept.name_compared = 1;
        kept.name_compare = std::strcmp(stack_text, record_text);
    }
    // beq at 0x8003328c. A zero strcmp result is the taken side at 0x8003329c.
    if (kept.name_compared == 0 || kept.name_compare != 0) {
        // gap: fall-through at 0x80033294. strcmp did not return zero.
        return kept;
    }
    if (actor_bytes != nullptr) {
        kept.match_word = load_le(actor_bytes + kActorWordC);
    }
    // The delay slot copies that word into a2.
    kept.match_copy = kept.match_word;
    // gap: bne at 0x800332a4 compares zero with the reloaded word. The side is not known.
    return kept;
}

}
