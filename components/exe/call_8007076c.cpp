// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_8007076c.hpp"

namespace am3d::exe {

// Behavior reference: docs/research/re/call-8007076c.md.
// One store from the handler at 0x8007076c: scratch+0x54.
void call_8007076c(std::uint32_t command, std::uint32_t* scratch) {
    scratch[0x54u / 4u] = command >> 8;
}

}
