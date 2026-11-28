// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

// Returns the word at record+8. See docs/research/re/function-batch-2.md.
std::uint32_t call_8006444c(const std::uint8_t* record);

}
