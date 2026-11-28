// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

// Returns the word at gp+0x3c. The header GP is 0, so the absolute
// address stays unnamed. See docs/research/re/function-batch-2.md.
std::uint32_t call_8007e124(std::uint32_t word_at_gp_plus_0x3c);

}
