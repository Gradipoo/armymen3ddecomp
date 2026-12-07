// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

// Clears 32 blocks of 8 words at 0x80073508. The counter starts at 31 and is
// compared after each block, so the zero compare happens on the 32nd block.
// The immediate cannot take zero trips. This body is not retail-checked.
// See docs/research/re/function-batch-tier3.md.
void call_80071f54(void (*store_word)(std::uint32_t address, std::uint32_t value));

}
