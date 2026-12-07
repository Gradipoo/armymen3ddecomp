// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

// Scratch is the 19 words at 0x1f800380. block null means a3 is 0.
void call_80070c3c(std::uint32_t command, const std::uint32_t* block,
                   std::uint32_t* scratch);

}
