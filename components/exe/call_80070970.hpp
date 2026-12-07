// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

// records is the a1 table. Each record is two words.
// Scratch bytes start at 0x1f800380.
// rd12, rd17, rd13, and rd18 are the four cop2 data words.
void call_80070970(std::uint32_t command, const std::uint32_t* records,
                   std::uint8_t* scratch, std::uint32_t* rd12, std::uint32_t* rd17,
                   std::uint32_t* rd13, std::uint32_t* rd18);

}
