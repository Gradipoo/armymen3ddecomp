// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

// Scratch bytes start at 0x1f800380. The stores are halfwords at +0xc, +0x20, and +0x34.
void call_8007091c(std::uint32_t command, std::uint8_t* scratch);

}
