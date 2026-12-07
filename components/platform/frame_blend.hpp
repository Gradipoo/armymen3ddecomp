// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "gte_projection.hpp"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace am3d::platform {

// Presentation only. Draws extra pictures between two game frames A and
// B by moving the screen positions in B's GP0 stream back toward where
// the same projected vertices were in A. The simulation never sees it.
//
// A packet position belongs to a projection of B when it holds the same
// screen XY. That projection's code site and input vertex find the same
// point in A. When one input has several projections (one model drawn
// twice), the one with the nearest translation is used. A primitive
// moves only when every one of its positions has exactly one match and
// none moves farther than max_shift pixels. A primitive that does not move
// still moves the corners it shares with one that does, so their common
// edge stays closed. Everything else is drawn where B put it.
struct FrameBlendMove {
    std::size_t word = 0;       // index in the stream
    std::int16_t ax = 0, ay = 0;  // position in A
    std::int16_t bx = 0, by = 0;  // position in B
};

struct FrameBlend {
    std::vector<std::uint32_t> words;  // B's stream
    std::vector<FrameBlendMove> moves;
    std::size_t primitives = 0;   // primitives with screen positions
    std::size_t moved = 0;        // primitives that blend
    std::size_t shared = 0;       // corners moved on primitives that stay
};

FrameBlend prepare_frame_blend(const std::vector<std::uint32_t>& words_b,
                               const std::vector<GteProjection>& frame_a,
                               const std::vector<GteProjection>& frame_b, int max_shift = 64);

// t = 0 draws the moved primitives at A's positions, t = 1 is B itself.
void apply_frame_blend(const FrameBlend& blend, double t, std::vector<std::uint32_t>& out);

}  // namespace am3d::platform
