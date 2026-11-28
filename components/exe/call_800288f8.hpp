// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

// Stores two words at 0x800d26a0 and 0x800d26a4.
// See docs/research/re/function-batch-2.md.
void call_800288f8(std::uint32_t first, std::uint32_t second,
                   void (*store_word)(std::uint32_t address, std::uint32_t value));

}
