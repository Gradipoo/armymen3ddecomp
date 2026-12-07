// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

// Fills a 16-byte primitive from the buffer at 0x800e15b0 and links it.
// A zero word at the current buffer is replaced by the word at +4.
// See docs/research/re/function-batch-tier2.md.
std::uint32_t call_8007630c(std::uint32_t link, std::uint32_t prim, std::uint32_t color,
                            std::uint32_t (*load_word)(std::uint32_t address),
                            void (*store_word)(std::uint32_t address, std::uint32_t value),
                            std::uint16_t (*load_half)(std::uint32_t address),
                            void (*store_half)(std::uint32_t address, std::uint16_t value),
                            void (*store_byte)(std::uint32_t address, std::uint8_t value));

}
