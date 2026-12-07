// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

// GetRCnt. The table word is at 0x800b5e3c. A low 16-bit channel of 3 or more
// returns 0. A smaller channel returns the halfword at table + channel * 16.
// See docs/research/re/function-batch-tier2.md.
std::uint32_t call_8007fcf8(std::uint32_t channel, std::uint32_t (*load_word)(std::uint32_t address),
                            std::uint16_t (*load_half)(std::uint32_t address));

}
