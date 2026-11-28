// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

// One frame of the record FUN_80011da0 reads. The duration is a half
// from the table at animation +28. The three halves are the record at
// animation +32, eight bytes apart.
struct AnimFrame80011da0 {
    std::int16_t x = 0;
    std::int16_t y = 0;
    std::int16_t z = 0;
    std::int32_t duration = 1;
};

// Forward playback, flag byte 0 clear. This is the loop from the
// fall-through at 0x80011fc0 through the budget subtract at 0x800122f0.
// word_at_4, byte_at_e, and byte_at_f are the fields FUN_80048398 writes.
// When word_at_4 is not 0, an index that becomes byte_at_e + 1 is replaced
// by byte_at_f. A zero word stops at count - 1. Reverse playback and the
// indirect end-of-clip calls are not included.
struct Play80011da0 {
    std::int32_t index = 0;
    std::int32_t time = 0;
    std::uint16_t x = 0;
    std::uint16_t y = 0;
    std::uint16_t z = 0;
};

Play80011da0 call_80011da0(const AnimFrame80011da0* frames, std::int32_t count,
                           std::int32_t index, std::int32_t time, std::int32_t budget,
                           std::int32_t word_at_4 = 0, std::int32_t byte_at_e = 0,
                           std::int32_t byte_at_f = 0);

}
