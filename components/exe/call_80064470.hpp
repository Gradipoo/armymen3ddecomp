// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

// Returns the word at record+16. Reachable from FUN_80023c18.
std::uint32_t call_80064470(const std::uint8_t* record);

}
