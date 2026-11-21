// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

// Taken path from call_80065114 after compare with dd730.
// Behavior reference: docs/research/re/call-80065130.md.
void call_80065130(std::uint32_t& menu_table_index, std::uint32_t& stack_word_20,
                   std::uint32_t fp);

}  // namespace am3d::exe