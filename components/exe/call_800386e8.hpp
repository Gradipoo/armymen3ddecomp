// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

// Claims one 16-byte record from the table at 0x800aa298. Offset 12 is the
// free flag. A zero flag is stored as 1 and the record address is returned.
// Two hundred taken records return 0. This body is not retail-checked.
// See docs/research/re/call-800386e8.md.
std::uint32_t call_800386e8(std::uint32_t (*load_word)(std::uint32_t address),
                            void (*store_word)(std::uint32_t address, std::uint32_t value));

}
