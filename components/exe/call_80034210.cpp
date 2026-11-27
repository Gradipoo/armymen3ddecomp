// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_80034210.hpp"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace am3d::exe {
namespace {

constexpr std::uint32_t kGreensarge = 0x800c0170u;
constexpr std::size_t kActorWord1c = 0x1c;

std::uint32_t load_le(const std::uint8_t* src) {
    return static_cast<std::uint32_t>(src[0]) | (static_cast<std::uint32_t>(src[1]) << 8) |
           (static_cast<std::uint32_t>(src[2]) << 16) | (static_cast<std::uint32_t>(src[3]) << 24);
}

std::int16_t load_le_half(const std::uint8_t* src) {
    const std::uint16_t raw = static_cast<std::uint16_t>(src[0]) |
                              static_cast<std::uint16_t>(static_cast<std::uint16_t>(src[1]) << 8);
    return static_cast<std::int16_t>(raw);
}

void ignore_greensarge(std::uint32_t) {}

void ignore_copy(std::uint32_t, std::uint32_t) {}

}

// Behavior reference: docs/research/re/call-80034210.md,
// docs/research/re/call-80034260.md, docs/research/re/call-8003426c.md,
// and docs/research/re/call-80034290.md.
Call80034210Prefix call_80034210(std::uint32_t actor, std::uint32_t world_x, std::uint32_t world_z,
                                 std::uint32_t third, const char* name, std::uint32_t sixth,
                                 const std::uint8_t* actor_bytes, Call80010d74Fn greensarge_side,
                                 const std::uint8_t* linked_bytes, const std::uint8_t* table_bytes,
                                 Call80034290Fn indirect) {
    Call80034210Prefix kept;
    kept.actor = actor;
    kept.world_x = world_x;
    kept.world_z = world_z;
    kept.third = third;
    kept.sixth = sixth;
    kept.name_compare = 1;
    kept.actor_word_1c = 0;
    kept.greensarge = 0;
    kept.zero_s2 = 0;
    kept.zero_s2_a0 = 0;
    kept.zero_s2_a1 = 0;
    kept.zero_s2_a2 = 0;
    kept.zero_s2_a3 = 0;
    kept.zero_s2_target = 0;
    kept.zero_s2_link = 0;
    if (name != nullptr) {
        kept.name_compare = std::strcmp(name, "greensarge1");
    }
    if (actor_bytes != nullptr) {
        kept.actor_word_1c = load_le(actor_bytes + kActorWord1c);
    }
    // A matching name selects the greensarge literal. Any other name keeps s0.
    const std::uint32_t second =
        kept.name_compare == 0
            ? kGreensarge
            : static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(name));
    if (kept.name_compare == 0) {
        kept.greensarge = kGreensarge;
    }
    // a1 is nonzero on both traced sides, so the callee takes its nonzero path.
    // The body at 0x80010d38 is the existing note. This call does not enter it.
    if (second != 0) {
        // left_v0 is not known here. The local object keeps the new store off a null pointer.
        std::uint8_t object[kCall80010d38Bytes]{};
        call_80010d38(object, second, nullptr,
                      greensarge_side != nullptr ? greensarge_side : ignore_greensarge, 0,
                      ignore_copy);
    }
    // beq at 0x8003427c. s2 is sixth. Zero is the taken side at 0x80034290.
    if (sixth != 0) {
        // gap: fall-through at 0x80034284. This side is not traced.
        return kept;
    }
    kept.zero_s2 = 1;
    if (linked_bytes == nullptr || table_bytes == nullptr) {
        return kept;
    }
    // v0 is the actor word at 0x1c. The next load uses the object at that address.
    const std::uint32_t linked = kept.actor_word_1c;
    kept.zero_s2_link = load_le(linked_bytes + kCall80034290Link);
    const std::int32_t half = load_le_half(table_bytes + kCall80034290Half);
    kept.zero_s2_a0 = static_cast<std::uint32_t>(static_cast<std::int32_t>(linked) + half);
    kept.zero_s2_a1 = world_x;
    kept.zero_s2_a2 = world_z;
    kept.zero_s2_a3 = 0;
    kept.zero_s2_target = load_le(table_bytes + kCall80034290Target);
    // zero_s2_link is the word at offset 0x68. table_bytes is that object on the host.
    if (indirect != nullptr) {
        indirect(kept.zero_s2_a0, kept.zero_s2_a1, kept.zero_s2_a2, kept.zero_s2_a3);
    }
    // gap: jalr at 0x800342b4. The target is the word at table offset 0x8c.
    return kept;
}

}
