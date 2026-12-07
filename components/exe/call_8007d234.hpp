// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

// Boot entry in call-8007d234.md. a0 is 2 and the word at 0x800e196c is 0.
int call_8007d234();

// sw at 0x80023d54. Unsigned difference of two a0=2 returns.
// A difference below 0x65 is kept. A larger one becomes 0x64.
// See docs/research/re/call-80023d54.md.
std::uint32_t call_80023d54(std::uint32_t earlier, std::uint32_t later);

}
