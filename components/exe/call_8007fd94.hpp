// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

// ResetRCnt. Clears the halfword at (word at 0x800b5e3c) + (channel & 0xffff) * 16
// when that slot is below 3. Returns 1 on that path and 0 otherwise.
// See docs/research/re/function-batch-tier2.md.
std::uint32_t call_8007fd94(std::uint32_t channel, std::uint32_t (*load_word)(std::uint32_t address),
                            void (*store_half)(std::uint32_t address, std::uint16_t value));

}
