// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "call_80011da0.hpp"
#include "call_8004a0d8.hpp"

#include <cstdint>

namespace am3d::exe {

// Inputs for call_80011da0, call_80011fe8, call_8001201c,
// call_8008d44c, call_8008c23c, and call_8004a0d8.
//
// call_80011da0 reads index, time, count, and each AnimFrame80011da0
// (halves x, y, z, and duration). call_80011fe8 divides by that
// duration. call_8001201c scales those halves. call_8008d44c takes
// heading as its third angle. vx and vy stay 0. call_8008c23c rotates
// the playback vector. call_8004a0d8 adds into position (x, z, third).
//
// frames is filled by FUN_80048398, not by constants. count is the
// length of that record. The budget argument of call_80011da0 is not
// part of the record.
struct AlpineWalkState {
    std::int32_t index = 0;
    std::int32_t time = 0;
    const AnimFrame80011da0* frames = nullptr;
    std::int32_t count = 0;
    std::int16_t heading = 0;
    // FUN_80048398 writes these from the clip cursor. Zero keeps the
    // stop at count - 1. A nonzero word copies byte_at_f when the index
    // becomes byte_at_e + 1. See call-80011da0-anim4.md.
    std::int32_t word_at_4 = 0;
    std::int32_t byte_at_e = 0;
    std::int32_t byte_at_f = 0;
    // Budget for call_80011da0. The native step fills this from vsync_sample.
    std::int32_t budget = 0x32;
    Call8004a0d8Result position{};
};

// One forward tick of FUN_80011da0 with budget 0x32, then RotMatrix_gte,
// ApplyMatrixSV, and the position add. Heading is the 12-bit third angle.
// Reverse playback is not included. When word_at_4 is not 0, an index
// that becomes byte_at_e + 1 is replaced by byte_at_f. Turning is
// call_80044220, which runs after this step.
void step_alpine_forward(AlpineWalkState& state);

}
