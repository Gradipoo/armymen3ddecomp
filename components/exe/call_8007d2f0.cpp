// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_8007d2f0.hpp"

#include "call_8007fd94.hpp"

namespace am3d::exe {
namespace {

constexpr std::uint32_t kBase = 0x800e1940u;

}

void call_8007d2f0(std::uint32_t index, std::uint32_t value,
                   std::uint32_t (*load_word)(std::uint32_t address),
                   void (*store_word)(std::uint32_t address, std::uint32_t value),
                   void (*store_half)(std::uint32_t address, std::uint16_t value)) {
    if (index >= 4u) {
        return;
    }
    store_word(kBase + index * 20u + 4u, value);
    if (index >= 2u) {
        return;
    }
    call_8007fd94(load_word(kBase + index * 12u + 0x50u), load_word, store_half);
}

}
