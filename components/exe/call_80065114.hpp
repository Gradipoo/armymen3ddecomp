// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "call_80065144.hpp"

#include <cstdint>

namespace am3d::exe {

// Entry from call_80064f14 when masked second byte is not 0x41 or 0x73.
// Behavior reference: docs/research/re/call-80065114.md.
inline MenuFirstByteBranchResult call_80065114(std::uint32_t compare_word_dd730) {
    return call_80065144(compare_word_dd730);
}

}  // namespace am3d::exe