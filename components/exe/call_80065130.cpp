// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_80065130.hpp"

namespace am3d::exe {

void call_80065130(std::uint32_t& menu_table_index, std::uint32_t& stack_word_20,
                   std::uint32_t fp) {
    menu_table_index += 6u;
    stack_word_20 |= fp;
}

}  // namespace am3d::exe