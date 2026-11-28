// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_8007630c.hpp"

namespace am3d::exe {
namespace {

constexpr std::uint32_t kBase = 0x800e15b0u;

}

std::uint32_t call_8007630c(std::uint32_t link, std::uint32_t prim, std::uint32_t color,
                            std::uint32_t (*load_word)(std::uint32_t address),
                            void (*store_word)(std::uint32_t address, std::uint32_t value),
                            std::uint16_t (*load_half)(std::uint32_t address),
                            void (*store_half)(std::uint32_t address, std::uint16_t value),
                            void (*store_byte)(std::uint32_t address, std::uint8_t value)) {
    const std::uint32_t current = load_word(kBase + 0x0cu);
    std::uint32_t buffer = load_word(current);
    if (buffer == 0u) {
        buffer = load_word(kBase + 0x04u);
    }

    store_byte(prim + 3u, 3u);
    store_byte(prim + 7u, 2u);
    store_byte(prim + 4u, static_cast<std::uint8_t>(color));
    store_byte(prim + 5u, static_cast<std::uint8_t>(color >> 8));
    store_byte(prim + 6u, static_cast<std::uint8_t>(color >> 16));

    const std::uint32_t x0 = load_word(kBase + 0x1cu);
    const std::uint32_t y0 = load_word(kBase + 0x24u);
    store_half(prim + 8u, static_cast<std::uint16_t>(load_half(buffer + 4u) + static_cast<std::uint16_t>(x0)));
    store_half(prim + 0xau, static_cast<std::uint16_t>(load_half(buffer + 8u) + static_cast<std::uint16_t>(y0)));
    store_half(prim + 0xcu, static_cast<std::uint16_t>(static_cast<std::uint16_t>(load_word(kBase + 0x20u)) -
                                                       static_cast<std::uint16_t>(x0)));
    store_half(prim + 0xeu, static_cast<std::uint16_t>(static_cast<std::uint16_t>(load_word(kBase + 0x28u)) -
                                                       static_cast<std::uint16_t>(y0)));

    // The length byte at prim+3 is already stored, so the high byte kept here is 3.
    const std::uint32_t prim_tag = load_word(prim);
    const std::uint32_t link_tag = load_word(link);
    store_word(prim, (prim_tag & 0xff000000u) | (link_tag & 0x00ffffffu));
    store_word(link, (load_word(link) & 0xff000000u) | (prim & 0x00ffffffu));
    return prim + 0x10u;
}

}
