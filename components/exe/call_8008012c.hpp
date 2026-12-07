// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

// Counts bytes until a zero byte. A null address returns 0 and does not load.
// This body is not retail-checked. See docs/research/re/function-batch-tier3.md.
std::int32_t call_8008012c(std::uint32_t address,
                           std::int8_t (*load_byte)(std::uint32_t address));

}
