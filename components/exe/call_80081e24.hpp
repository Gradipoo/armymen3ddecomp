// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

// Calls CD_vol with the same volume pointer, then returns 1.
// See docs/research/re/function-batch-2.md.
std::uint32_t call_80081e24(const std::uint8_t* volume,
                            std::uint32_t (*load_word)(std::uint32_t address),
                            void (*store_byte)(std::uint32_t address, std::uint32_t value));

}
