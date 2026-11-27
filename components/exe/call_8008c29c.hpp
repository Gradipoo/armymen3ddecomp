// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

// 0x8008c29c, TransMatrix. Copies three words from the vector to
// matrix offsets 20, 24, and 28. Returns the matrix pointer.
std::uint32_t* call_8008c29c(std::uint32_t* matrix, const std::uint32_t* vec);

}
