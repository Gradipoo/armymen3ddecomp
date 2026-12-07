// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

// Writes three bytes at record+4, +5, and +6 from the selector in a2.
// 0 is 00 ff 00, 1 is ff ff 00, 2 is 00 00 ff, 3 is ff ff ff, and every
// other word is ff 00 00. The jump from selector 1 lands in the selector 0
// tail. That edge does not repeat. a0 is unused. This body is not
// retail-checked. See docs/research/re/function-batch-tier3.md.
void call_80032bec(std::uint32_t record,
                   std::uint32_t mode,
                   void (*store_byte)(std::uint32_t address, std::uint8_t value));

}
