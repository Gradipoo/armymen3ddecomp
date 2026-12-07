// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

// Writes a length byte and a 0xe100 command word. A nonzero third argument
// sets bit 9. A nonzero second argument sets bit 10. The fourth argument
// keeps bits 0x9ff.
// See docs/research/re/function-batch-tier2.md.
std::uint32_t call_8008ac7c(std::uint32_t prim, std::uint32_t enable_bit10, std::uint32_t enable_bit9,
                            std::uint32_t field, void (*store_byte)(std::uint32_t address, std::uint8_t value),
                            void (*store_word)(std::uint32_t address, std::uint32_t value));

}
