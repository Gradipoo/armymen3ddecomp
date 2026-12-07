// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

// CD_vol. Writes command bytes through the pointers at 0x800b6274,
// 0x800b6278, 0x800b627c, and 0x800b6280. Returns 0.
// See docs/research/re/function-batch-2.md.
std::uint32_t call_80082efc(const std::uint8_t* volume,
                            std::uint32_t (*load_word)(std::uint32_t address),
                            void (*store_byte)(std::uint32_t address, std::uint32_t value));

}
