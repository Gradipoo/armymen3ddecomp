// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_8007075c.hpp"

namespace am3d::exe {

// Behavior reference: docs/research/re/call-8007075c.md.
// One store from the handler at 0x8007075c: scratch+0x4c.
void call_8007075c(std::uint32_t command, std::uint32_t* scratch) {
    scratch[0x4cu / 4u] = command >> 8;
}

}
