// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace am3d::recomp::detail {

// Full view for online play. The split screen draws each player's view
// into a 120-line half. In full view both peers draw both views at full
// height with the single-player HUD, so the game does the same work on
// both and lockstep holds. Each host then rasterizes only its own
// player's view. See docs/research/re/online-full-view.md.

// The mode word. 4 is the two-player split screen, 3 the campaign.
constexpr std::uint32_t mode_word = 0x8009f820u;
constexpr std::uint32_t split_mode = 4u;
constexpr std::uint32_t single_mode = 3u;

// The soldier submit. It places the HUD from the mode word.
constexpr std::uint32_t soldier_submit = 0x800216e0u;
// The object draw FUN_800278ec, reached through each object's table. It
// projects the object's bounding sphere and draws it only when the
// sphere's screen Y range meets 0 to 120 in mode 4, or 0 to 240 in any
// other mode (inline constant at 0x80027a54). A full view is 240 lines,
// so it runs as mode 3 up to its first call after that test.
constexpr std::uint32_t object_draw = 0x800278ecu;
// The first call after the test, FUN_800274fc, by callee and return
// address. The mode word goes back to 4 here.
constexpr std::uint32_t object_drawn = 0x800274fcu;
constexpr std::uint32_t object_drawn_ra = 0x80027aa8u;

// Waits for the GPU, then sends one ordering table with DrawOTag.
constexpr std::uint32_t draw_list = 0x8007c11cu;

// Projection centre of a full view, in lines from the top. The split
// screen centres each half (60). The campaign centres its frame (120),
// but the split-screen camera then shows ground the game culls as too
// close along the bottom lines, so a full view sits the centre lower.
constexpr std::uint32_t view_offset_y = 0x90u;

// Argument changes, by callee and return address.
enum class FullViewCall {
    none,
    view_offset,   // SetGeomOffset of a view: a1 becomes view_offset_y
    top_rect,      // view rectangle of the top view: a3 becomes 240
    bottom_rect,   // view rectangle of the bottom view: a2 becomes 0
    top_env,       // SetDefDrawEnv of the top view: height 240
    bottom_env,    // SetDefDrawEnv of the bottom view: from the buffer top, height 240
    help_offset,   // SetGeomOffset of the placement help panel: a1 becomes help_offset_y
    select_prompt, // the PRESS SELECT BUTTON FOR HELP text: a1 moves down prompt_shift
};

// Unit placement (FUN_8001be8c) lays its HUD out in a 120-line half. In
// a full view the title, unit list and map stay at the top, the help
// panel moves to the middle and the prompt to the bottom. The panel's
// text and its box both take the GTE offset, so one SetGeomOffset moves
// both.
constexpr std::uint32_t help_offset_y = 0x78u;
constexpr std::uint32_t prompt_shift = 120u;

FullViewCall full_view_call(std::uint32_t target, std::uint32_t ra);

// The view whose ordering table this call draws, 0 or 1, else -1.
int full_view_draw(std::uint32_t target, std::uint32_t ra);

// The view whose world the game is projecting after this call, from the
// view before it. A view rectangle starts view 0 or 1, any other
// rectangle or the frame's ordering table ends it (-1). Frame blending
// keeps only the shown view's projections.
int full_view_projecting(std::uint32_t target, std::uint32_t ra, int view);

// Replaces the polygons, lines, rectangles and fills in a GP0 stream with
// NOP words, so the stream keeps its length and its GPU time. Transfers
// and drawing state stay.
void hide_drawing(std::vector<std::uint32_t>& words);

}  // namespace am3d::recomp::detail
