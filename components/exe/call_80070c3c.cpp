// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_80070c3c.hpp"

namespace am3d::exe {

// Behavior reference: docs/research/re/call-8006f798.md.
// One store from the handler at 0x80070c3c: scratch+0x40.
// The other stores in that handler are not here.
void call_80070c3c(std::uint32_t command, const std::uint32_t* block,
                   std::uint32_t* scratch) {
    if (block == nullptr) {
        return;
    }
    const std::uint32_t offset = (command >> 19) & 0x1fe0u;
    const std::uint32_t word = block[(offset + 0x1cu) / 4u];
    scratch[0x40u / 4u] = word >> 18;
}

}
