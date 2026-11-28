// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

// Returns the word at record+20. See docs/research/re/function-batch-2.md.
std::uint32_t call_80064464(const std::uint8_t* record);

}
