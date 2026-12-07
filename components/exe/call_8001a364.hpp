// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

// Copies 16 halfwords from src into dest+160. The counter starts at 15 and
// the loop stops after the decrement that reaches -1. This body is not
// retail-checked. See docs/research/re/function-batch-tier3.md.
void call_8001a364(std::uint32_t dest, std::uint32_t src,
                   std::uint16_t (*load_half)(std::uint32_t address),
                   void (*store_half)(std::uint32_t address, std::uint16_t value));

}
