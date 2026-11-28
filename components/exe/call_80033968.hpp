// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

// Same pointer chase as call_80033954, at inner offset 28. The result is
// 255 minus that arithmetic shift. Callee of FUN_80023c18.
std::uint32_t call_80033968(std::uint32_t record,
                             std::uint32_t (*load_word)(std::uint32_t address));

}
