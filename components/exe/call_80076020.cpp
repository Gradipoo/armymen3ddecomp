// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_80076020.hpp"

namespace am3d::exe {
namespace {

constexpr std::uint32_t kBase = 0x800e15b0u;

}

void call_80076020(std::uint32_t left, std::uint32_t right, std::uint32_t top, std::uint32_t bottom,
                   std::uint32_t (*load_word)(std::uint32_t address),
                   void (*store_word)(std::uint32_t address, std::uint32_t value)) {
    if (left < right) {
        store_word(kBase + 0x1cu, left);
        store_word(kBase + 0x20u, right);
    } else {
        store_word(kBase + 0x1cu, right);
        store_word(kBase + 0x20u, left);
    }
    if (top < bottom) {
        store_word(kBase + 0x24u, top);
        store_word(kBase + 0x28u, bottom);
    } else {
        store_word(kBase + 0x24u, bottom);
        store_word(kBase + 0x28u, top);
    }

    const std::uint32_t limit_x = load_word(kBase + 0x10u);
    if (limit_x < load_word(kBase + 0x1cu)) {
        store_word(kBase + 0x1cu, limit_x);
    }
    if (limit_x < load_word(kBase + 0x20u)) {
        store_word(kBase + 0x20u, limit_x);
    }
    const std::uint32_t limit_y = load_word(kBase + 0x14u);
    if (limit_y < load_word(kBase + 0x24u)) {
        store_word(kBase + 0x24u, limit_y);
    }
    if (limit_y < load_word(kBase + 0x28u)) {
        store_word(kBase + 0x28u, limit_y);
    }
}

}
