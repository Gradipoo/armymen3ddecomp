// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

namespace am3d::exe {

// One 6-byte record: three little-endian signed halfwords.
// Retail FUN_800587ac copies three groups of this width. Its source is
// the halfword table at 0x8009f0b4, not a 3MDL payload.
bool call_800587ac(const std::uint8_t* record, std::size_t size, std::int16_t out[3]);

}
