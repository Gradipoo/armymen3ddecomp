// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

// Cop2 rd 0 is VXY0. Cop2 rd 1 is VZ0. docs/gte_ops.md names those registers.
void call_8007077c(std::uint32_t command, std::uint32_t* vxy0, std::uint32_t* vz0);

}
