// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

// Stores a1 at 0x800e1940 + index * 20 + 4 when index is below 4.
// Index 0 and 1 also call ResetRCnt with the word at 0x800e1940 + index * 12 + 0x50.
// See docs/research/re/function-batch-tier2.md.
void call_8007d2f0(std::uint32_t index, std::uint32_t value,
                   std::uint32_t (*load_word)(std::uint32_t address),
                   void (*store_word)(std::uint32_t address, std::uint32_t value),
                   void (*store_half)(std::uint32_t address, std::uint16_t value));

}
