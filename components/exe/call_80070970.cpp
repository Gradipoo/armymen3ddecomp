// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_80070970.hpp"

namespace am3d::exe {
namespace {

void store_half(std::uint8_t* scratch, int offset, std::uint16_t value) {
    scratch[offset] = static_cast<std::uint8_t>(value);
    scratch[offset + 1] = static_cast<std::uint8_t>(value >> 8);
}

void load_record(const std::uint32_t* records, std::uint32_t index, std::uint8_t* scratch,
                 int flag, int half, int bit, std::uint32_t* loaded, std::uint32_t* moved) {
    const std::uint32_t* record = records + (index * 2u);
    scratch[flag] = 0xffu;
    *loaded = record[0];
    *moved = record[1];
    store_half(scratch, half, static_cast<std::uint16_t>(*moved >> 16));
    scratch[bit] = static_cast<std::uint8_t>((*moved >> 8) & 0x80u);
}

}

// Behavior reference: docs/research/re/call-80070970.md.
// Two records from the handler at 0x80070970.
void call_80070970(std::uint32_t command, const std::uint32_t* records,
                   std::uint8_t* scratch, std::uint32_t* rd12, std::uint32_t* rd17,
                   std::uint32_t* rd13, std::uint32_t* rd18) {
    const auto shifted = command >> 8;
    load_record(records, shifted >> 12, scratch, 0x5c, 0x64, 0x7c, rd12, rd17);
    load_record(records, shifted & 0xfffu, scratch, 0x5d, 0x66, 0x7d, rd13, rd18);
}

}
