// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "call_80011da0.hpp"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace am3d::exe {

// FUN_80048398 reads one clip from a cursor. FUN_800266c8 places that
// cursor after the 3MDL section. FUN_800113cc then walks clips in order.
// Row 0 of the table at 0x800987c4 stores the second clip at slot 2
// with scale 0x20. That is clip ordinal 1. The file offset is not an input.
//
// frames has count - 1 records. count is the clip byte passed to
// FUN_80011da0. Byte 3 of a clip header selects stride 6 when it is 3,
// otherwise stride 4. No other record type is decoded.
bool read_lca_clip(const std::uint8_t* payload, std::size_t size, int ordinal,
                   std::int32_t scale, std::vector<AnimFrame80011da0>& frames,
                   std::int32_t& count);

// RIFLE.LCA inside an ALP1.MDL image. Ordinal 1, scale 0x20.
bool read_rifle_walk_clip(const std::uint8_t* mdl, std::size_t size,
                          std::vector<AnimFrame80011da0>& frames, std::int32_t& count);

}
