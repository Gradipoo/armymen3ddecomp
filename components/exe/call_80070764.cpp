// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_80070764.hpp"

namespace am3d::exe {

// Behavior reference: docs/research/re/call-80070764.md.
// One store from the handler at 0x80070764: scratch+0x50.
void call_80070764(std::uint32_t command, std::uint32_t* scratch) {
    scratch[0x50u / 4u] = command >> 8;
}

}
