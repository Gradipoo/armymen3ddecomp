// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "gp0_raster.hpp"
#include "gte_projection.hpp"

#include <bitset>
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
// point in A, or the same input at another site when A drew it only
// there. When one input has several projections (one model drawn
// twice), the one with the nearest translation is used. Places in A up
// to two pixels apart count as one. When a position has several places
// in A, the primitive takes the one that moves most like its other
// corners. A primitive moves only when every position has a place and
// none moves farther than max_shift pixels. A primitive that does not move
// still moves the corners it shares with one that does, so their common
// edge stays closed. When at least two corners and half of a primitive
// move that way, its other corners take the mean motion of those, so the
// primitive does not stretch. Everything else is drawn where B put it.
//
// A site whose inputs often miss in A may have moved its local origin.
// When one input shift finds more of the site's inputs in A than no
// shift, it is used for all of them.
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
    std::size_t inferred = 0;     // corners given their primitive's mean motion
};

FrameBlend prepare_frame_blend(const std::vector<std::uint32_t>& words_b,
                               const std::vector<GteProjection>& frame_a,
                               const std::vector<GteProjection>& frame_b, int max_shift = 128);

// t = 0 draws the moved primitives at A's positions, t = 1 is B itself.
void apply_frame_blend(const FrameBlend& blend, double t, std::vector<std::uint32_t>& out);

// Closes cracks in a blended picture. Neighbours that both move do not
// always share a corner (a long edge beside two short ones), so a line of
// the picture underneath can open between them. A run of one or two
// pixels that no command drew, between pixels of two different commands,
// where B itself drew, takes the colour of the pixels beside it. A hole
// inside one textured command stays open. Returns the pixels changed.
std::size_t close_blend_cracks(FillVram& picture, const Gp0Coverage& blended, const Gp0Coverage& frame_b,
                               const GpuDisplay& region);

// Rows of VRAM a batch draws into: the rows of the drawing area (GP0 E3
// and E4) that took most of the batch's command words. A game can draw
// one picture in more than one batch. Army Men 3D's split screen sends
// the top half, then the bottom half one VBlank later, into the same
// buffer. The first batch also sets the bottom area but draws nothing
// there, so only the busiest area counts.
std::bitset<512> batch_draw_rows(const std::vector<std::uint32_t>& words);

}  // namespace am3d::platform
