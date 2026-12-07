// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

// StartRCnt. ORs one mask into the word at (word at 0x800b5e38)+4.
// The mask word is at 0x800b5e40 plus (channel & 0xffff) * 4.
// The return is 1 when that low halfword is below 3, and 0 otherwise.
// The store still happens in both cases.
// See docs/research/re/function-batch-3.md.
std::uint32_t call_8007fd30(std::uint32_t channel,
                            std::uint32_t (*load_word)(std::uint32_t address),
                            void (*store_word)(std::uint32_t address, std::uint32_t value));

}
