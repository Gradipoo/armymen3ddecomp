// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

// 0x8008ad7c, rcos. One turn is 4096. The result is cosine at radius 4096.
std::int32_t call_8008ad7c(std::int32_t angle);

}
