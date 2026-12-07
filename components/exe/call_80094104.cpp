// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_80094104.hpp"

namespace am3d::exe {
namespace {

std::uint32_t load_word(const std::uint8_t* address) {
    return static_cast<std::uint32_t>(address[0]) |
           (static_cast<std::uint32_t>(address[1]) << 8) |
           (static_cast<std::uint32_t>(address[2]) << 16) |
           (static_cast<std::uint32_t>(address[3]) << 24);
}

}

std::uint32_t call_80094104(const std::uint8_t* attr,
                            void (*spu_set_voice_attr)(const std::uint8_t* attr),
                            std::uint32_t (*spu_set_key)(std::uint32_t on, std::uint32_t voice)) {
    spu_set_voice_attr(attr);
    return spu_set_key(1u, load_word(attr));
}

}
