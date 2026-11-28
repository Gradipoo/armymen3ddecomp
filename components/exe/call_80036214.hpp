// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

// Same walk as call_800361d0, storing 1 at each pointer + 0x78. This body is
// not retail-checked. See docs/research/re/function-batch-tier3.md.
void call_80036214(std::uint32_t base,
                   std::uint32_t (*load_word)(std::uint32_t address),
                   void (*store_word)(std::uint32_t address, std::uint32_t value));

}
