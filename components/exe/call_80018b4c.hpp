// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

// Stores a1, a2, and a3 at record+60, +64, and +68, and stores 3 at
// record+8. The delay slot of jr ra performs the last store. v0 is 3.
// Reachable from FUN_80018c28.
std::uint32_t call_80018b4c(std::uint8_t* record, std::uint32_t a1,
                            std::uint32_t a2, std::uint32_t a3);

}
