// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

// Clears two words at 0x800d268c and 0x800d2690. The base is 0x800d25e0.
// See docs/research/re/function-batch-2.md.
void call_80028838(void (*store_word)(std::uint32_t address, std::uint32_t value));

}
