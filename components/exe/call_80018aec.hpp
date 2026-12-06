// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

constexpr std::uint32_t kClipTable8009e948 = 0x8009e948u;

// FUN_80018aec. Copies 24-byte table entry a1 into the child record at a0.
// Stores a1 at +0xc. See docs/research/re/call-80018aec.md.
void call_80018aec(std::uint32_t record, std::uint32_t index,
                   std::uint32_t (*load_word)(std::uint32_t address),
                   std::uint16_t (*load_half)(std::uint32_t address),
                   void (*store_word)(std::uint32_t address, std::uint32_t value),
                   void (*store_half)(std::uint32_t address, std::uint16_t value));

}
