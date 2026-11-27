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

void ignore_greensarge(std::uint32_t) {}

void ignore_copy(std::uint32_t, std::uint32_t) {}

}

// Behavior reference: docs/research/re/call-80034210.md,
// docs/research/re/call-80034260.md, and docs/research/re/call-8003426c.md.
Call80034210Prefix call_80034210(std::uint32_t actor, std::uint32_t world_x, std::uint32_t world_z,
                                 std::uint32_t third, const char* name, std::uint32_t sixth,
                                 const std::uint8_t* actor_bytes, Call80010d74Fn greensarge_side) {
    Call80034210Prefix kept;
    kept.actor = actor;
    kept.world_x = world_x;
    kept.world_z = world_z;
    kept.third = third;
    kept.sixth = sixth;
    kept.name_compare = 1;
    kept.actor_word_1c = 0;
    kept.greensarge = 0;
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
    // gap: beq at 0x8003427c compares s2 with zero. The side is not known.
    return kept;
}

}
