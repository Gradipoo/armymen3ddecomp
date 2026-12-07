// SPDX-License-Identifier: GPL-3.0-or-later
// Not retail-checked. The countdown is compared after the block stores.
#include "call_80071f54.hpp"

namespace am3d::exe {
namespace {

constexpr std::uint32_t kBase = 0x80073508u;

}

void call_80071f54(void (*store_word)(std::uint32_t address, std::uint32_t value)) {
    std::uint32_t cursor = kBase;
    std::int32_t remaining = 31;
    do {
        for (int word = 0; word < 8; ++word) {
            store_word(cursor + static_cast<std::uint32_t>(word * 4), 0u);
        }
        cursor += 32u;
    } while (remaining-- != 0);
}

}
