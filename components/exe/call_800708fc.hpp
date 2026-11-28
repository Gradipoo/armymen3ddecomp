// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

// Scratch bytes start at 0x1f800380. The stores are halfwords at +0x4, +0x18, and +0x2c.
void call_800708fc(std::uint32_t command, std::uint8_t* scratch);

}
