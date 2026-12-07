// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

// StopRCnt. Clears one mask bit in the word at (word at 0x800b5e38)+4.
// The mask word is at 0x800b5e40 plus (channel & 0xffff) * 4.
// See docs/research/re/function-batch-2.md.
std::uint32_t call_8007fd60(std::uint32_t channel,
                            std::uint32_t (*load_word)(std::uint32_t address),
                            void (*store_word)(std::uint32_t address, std::uint32_t value));

}
