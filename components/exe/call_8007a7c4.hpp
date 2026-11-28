// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

// Writes a 3 by 3 short matrix with 0x1000 on the diagonal and a zero
// translation at +0x14. See docs/research/re/function-batch-2.md.
void call_8007a7c4(std::uint8_t* matrix);

}
