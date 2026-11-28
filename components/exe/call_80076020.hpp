// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

// Orders two x words and two y words into 0x800e15b0, then clamps each
// against the words at +0x10 and +0x14. Compares are unsigned.
// See docs/research/re/function-batch-tier2.md.
void call_80076020(std::uint32_t left, std::uint32_t right, std::uint32_t top, std::uint32_t bottom,
                   std::uint32_t (*load_word)(std::uint32_t address),
                   void (*store_word)(std::uint32_t address, std::uint32_t value));

}
