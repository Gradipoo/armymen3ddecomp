// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

// MulMatrix0 on the three matrices, ApplyMatrixLV from the second
// translation into the third, then add the first translation.
// SDK names those two calls. This address has no SDK name.
// See docs/research/re/function-batch-2.md.
void call_8007afa0(std::uint8_t* left, std::uint8_t* right, std::uint8_t* out,
                   void (*mul_matrix0)(std::uint8_t* left, std::uint8_t* right, std::uint8_t* out),
                   void (*apply_matrix_lv)(std::uint8_t* matrix, std::uint8_t* in_vector,
                                           std::uint8_t* out_vector));

}
