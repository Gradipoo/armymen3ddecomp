// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

// Packs two 11-bit fields under the constant 0xe5000000.
// See docs/research/re/function-batch-2.md.
std::uint32_t call_800879cc(std::uint32_t x, std::uint32_t y);

}
