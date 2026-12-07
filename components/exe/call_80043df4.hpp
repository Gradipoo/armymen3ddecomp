// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

// The sw at 0x80043df4 in FUN_80043d18. Bit 0x80 of the pad half stores
// -128. Bit 0x20 stores 127. Otherwise the store writes the signed byte
// at record +0xa. See docs/research/re/call-80043df4.md.
//
// Up is button index 4 and sets pad bit 0x10 (alpine-free-control.md).
// The same index list names 7 as Left and 5 as Right
// (alpine-button-sweep.md), so bit 0x80 is Left and bit 0x20 is Right.
// The two skips before this store are not applied here.
std::int32_t turn_word_80043df4(std::uint16_t pad_half, std::int8_t stick);

}
