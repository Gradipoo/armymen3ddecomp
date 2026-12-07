// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

// Inserts index into the list headed at 0x800abe98. Each record is 20 bytes
// at 0x800aa018. The signed word at offset 0 is the key. The word at offset
// 16 is the next index, and -1 ends the list. The new record is linked before
// the first key that is strictly greater. This body is not retail-checked.
// See docs/research/re/function-batch-tier3.md.
void call_80037d14(std::uint32_t index,
                   std::uint32_t (*load_word)(std::uint32_t address),
                   void (*store_word)(std::uint32_t address, std::uint32_t value));

}
