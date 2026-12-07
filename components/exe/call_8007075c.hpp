// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

// Scratch is the words at 0x1f800380. The checked field is +0x4c.
void call_8007075c(std::uint32_t command, std::uint32_t* scratch);

}
