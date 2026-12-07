// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

// Word stored at object offset 0x28 before jal FUN_800587ac.
// at_0x24 and at_0x2c are the words at those offsets on entry.
// a2 nonzero clears the word at 0x2c before the add.
// at_0x2c_out is that word after the clear.
std::int32_t call_80058908(std::int32_t at_0x24, std::int32_t at_0x2c, int a2,
                           std::int32_t& at_0x2c_out);

}
