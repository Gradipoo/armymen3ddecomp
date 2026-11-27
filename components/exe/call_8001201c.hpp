// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

// 0x8001201c through 0x80012030. Multiplies a signed animation half by
// the frame quotient, shifts the low 32 bits right by 16, and adds the
// half already at the destination. FUN_80011da0 clears that half first.
std::uint16_t call_8001201c(std::int16_t half, std::int32_t quotient, std::uint16_t current);

}
