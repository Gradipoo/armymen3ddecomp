// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_80018aec.hpp"

namespace am3d::exe {

void call_80018aec(std::uint32_t record, std::uint32_t index,
                   std::uint32_t (*load_word)(std::uint32_t address),
                   std::uint16_t (*load_half)(std::uint32_t address),
                   void (*store_word)(std::uint32_t address, std::uint32_t value),
                   void (*store_half)(std::uint32_t address, std::uint16_t value)) {
    const std::uint32_t entry = kClipTable8009e948 + index * 24u;
    store_half(record + 0xcu, static_cast<std::uint16_t>(index));
    store_word(record + 8u, load_word(entry));
    store_half(record + 0xeu, load_half(entry + 4u));
    store_half(record + 0x14u, load_half(entry + 8u));
    store_half(record + 0x12u, load_half(entry + 0xcu));
    store_half(record + 0x10u, load_half(entry + 0x10u));
}

}
