// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_80033218.hpp"

#include "call_80010d38.hpp"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace am3d::exe {
namespace {

constexpr std::size_t kActorWord8 = 0x8;
constexpr std::size_t kActorWordC = 0xc;
constexpr std::size_t kRecordName = 0x74;
constexpr std::size_t kRecordLink = 0x68;
constexpr std::size_t kLinkHalf = 0x88;
constexpr std::size_t kLinkTarget = 0x8c;

std::uint32_t load_le(const std::uint8_t* src) {
    return static_cast<std::uint32_t>(src[0]) | (static_cast<std::uint32_t>(src[1]) << 8) |
           (static_cast<std::uint32_t>(src[2]) << 16) | (static_cast<std::uint32_t>(src[3]) << 24);
}

std::int16_t load_le_half(const std::uint8_t* src) {
    const std::uint16_t raw = static_cast<std::uint16_t>(src[0]) |
                              static_cast<std::uint16_t>(static_cast<std::uint16_t>(src[1]) << 8);
    return static_cast<std::int16_t>(raw);
}

void ignore_nonzero(std::uint32_t) {}

void ignore_copy(std::uint32_t, std::uint32_t) {}

}

// Behavior reference: docs/research/re/call-80033218.md,
// docs/research/re/call-8003326c.md, docs/research/re/call-8003329c.md,
// and docs/research/re/call-80033320.md.
Call80033218Prefix call_80033218(std::uint32_t actor, std::uint32_t second, std::uint32_t third,
                                 std::uint32_t fourth, std::uint32_t stack_14, std::uint32_t stack_18,
                                 const std::uint8_t* actor_bytes, const std::uint8_t* slot_bytes,
                                 const std::uint8_t* record_bytes, const char* stack_text,
                                 const char* record_text, const std::uint8_t* linked_bytes,
                                 Call80033320Fn indirect) {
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
    kept.nonzero_c = 0;
    kept.link_68 = 0;
    kept.call_a0 = 0;
    kept.call_a1 = 0;
    kept.call_a2 = 0;
    kept.call_a3 = 0;
    kept.call_target = 0;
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
    // bne at 0x800332a4. A nonzero reloaded word is the taken side at 0x80033320.
    if (kept.match_word == 0) {
        // gap: fall-through at 0x800332ac. The reloaded word is zero.
        return kept;
    }
    kept.nonzero_c = 1;
    // a0 is the slot word. a1 is the stack word from arrival sp + 0x14.
    // The body at 0x80010d38 is the existing note. This call does not enter it.
    std::uint8_t object[kCall80010d38Bytes]{};
    call_80010d38(object, stack_14, nullptr, ignore_nonzero, 0, ignore_copy);
    kept.call_a1 = third;
    kept.call_a2 = fourth;
    kept.call_a3 = 0;
    if (record_bytes != nullptr && linked_bytes != nullptr) {
        kept.link_68 = load_le(record_bytes + kRecordLink);
        const std::int32_t half = load_le_half(linked_bytes + kLinkHalf);
        kept.call_a0 = static_cast<std::uint32_t>(static_cast<std::int32_t>(kept.table_word) + half);
        kept.call_target = load_le(linked_bytes + kLinkTarget);
        if (indirect != nullptr) {
            indirect(kept.call_a0, kept.call_a1, kept.call_a2, kept.call_a3);
        }
    }
    // gap: jalr at 0x80033358. The target is the word at offset 0x8c.
    return kept;
}

}
