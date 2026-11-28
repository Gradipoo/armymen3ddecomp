// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

// Stores two halfwords at 0x800d25ec and 0x800d25ee.
// See docs/research/re/function-batch-2.md.
void call_80028868(std::uint32_t first, std::uint32_t second,
                   void (*store_half)(std::uint32_t address, std::uint32_t value));

}
