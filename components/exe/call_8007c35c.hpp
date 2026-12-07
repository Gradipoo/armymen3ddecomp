// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

// Updates the word at gp+56 and returns it. The header GP is 0, so the
// absolute address is the runtime GP plus 56 and stays unnamed.
// Reachable from FUN_80018c28.
// v1 = (word >> 1) | (word << 31); v1 ^= word; word -= v1.
std::uint32_t call_8007c35c(std::uint32_t& word_at_gp_plus_56);

}
