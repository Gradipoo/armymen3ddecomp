// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

// Steps the counter at 0x800e18b8+0x10. The product is a signed 32-bit multiply.
// The counter is cleared when the incremented value equals the word at +0x18.
// See docs/research/re/function-batch-tier2.md.
void call_8007c25c(std::uint32_t (*load_word)(std::uint32_t address),
                   void (*store_word)(std::uint32_t address, std::uint32_t value));

}
