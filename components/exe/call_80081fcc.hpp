// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

// CdPosToInt. Three BCD bytes become minute * 4500 + second * 75 + sector,
// then subtract 150. See docs/research/re/function-batch-2.md.
std::uint32_t call_80081fcc(const std::uint8_t* position);

}
