// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_8007c25c.hpp"

namespace am3d::exe {
namespace {

constexpr std::uint32_t kBase = 0x800e18b8u;

}

void call_8007c25c(std::uint32_t (*load_word)(std::uint32_t address),
                   void (*store_word)(std::uint32_t address, std::uint32_t value)) {
    const std::uint32_t counter = load_word(kBase + 0x10u);
    const std::uint32_t factor = load_word(kBase + 0x14u);
    const auto product = static_cast<std::int32_t>(static_cast<std::int64_t>(static_cast<std::int32_t>(counter)) *
                                                   static_cast<std::int64_t>(static_cast<std::int32_t>(factor)));
    const std::uint32_t mixed = load_word(kBase + 0x0cu) + static_cast<std::uint32_t>(product);
    const std::uint32_t next = counter + 1u;
    const std::uint32_t limit = load_word(kBase + 0x18u);
    store_word(kBase + 0x10u, next);
    store_word(kBase + 0x04u, mixed);
    store_word(kBase + 0x08u, mixed + factor);
    if (next == limit) {
        store_word(kBase + 0x10u, 0u);
    }
}

}
