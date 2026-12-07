// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

// The two rewrites at the end of FUN_80048398. The cursor walk is
// read_lca_clip. Scale 0x20 makes a positive duration (old + 1) * 33.
// A negative product adds 31 before the arithmetic shift, matching sra.
std::int32_t call_80048398_duration(std::int32_t old_duration, std::int32_t scale);
std::int16_t call_80048398_displacement(std::int16_t raw, std::int32_t old_duration);

}
