// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_80018724.hpp"
namespace am3d::exe {
void call_80018724(std::uint16_t& half_at_9a, std::uint16_t half_at_8009f874) {
    half_at_9a = static_cast<std::uint16_t>(half_at_9a - half_at_8009f874);
    // gap: blez at 0x80018754 compares the sign-extended difference with 0.
}
}
