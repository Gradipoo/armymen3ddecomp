// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

// For each pointer at base+0x20, stores 2 at that pointer + 0x78. The count
// is the signed word at base+0x30, and it is read again each trip. A count
// that is not positive skips the loop. This body is not retail-checked.
// See docs/research/re/function-batch-tier3.md.
void call_800361d0(std::uint32_t base,
                   std::uint32_t (*load_word)(std::uint32_t address),
                   void (*store_word)(std::uint32_t address, std::uint32_t value));

}
