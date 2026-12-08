// SPDX-License-Identifier: GPL-3.0-or-later
#include "full_view.hpp"

#include "gp0_commands.hpp"

namespace am3d::recomp::detail {

// Call sites in FUN_80023c18 and the DrawSync callback FUN_80022e78.
// Addresses and arguments are in docs/research/re/online-full-view.md.
namespace {
constexpr std::uint32_t set_geom_offset = 0x8007e130u;
constexpr std::uint32_t set_def_draw_env = 0x8008aafcu;
constexpr std::uint32_t view_rect = 0x80076020u;
// The text call of unit placement FUN_8001be8c.
constexpr std::uint32_t draw_text = 0x8007c4ecu;
}  // namespace

FullViewCall full_view_call(std::uint32_t target, std::uint32_t ra) {
    switch (target) {
    case set_geom_offset:
        if (ra == 0x80024788u || ra == 0x80024844u) return FullViewCall::view_offset;
        if (ra == 0x8001ca24u) return FullViewCall::help_offset;
        break;
    case draw_text:
        if (ra == 0x8001c898u) return FullViewCall::select_prompt;
        break;
    case view_rect:
        if (ra == 0x800247acu) return FullViewCall::top_rect;
        if (ra == 0x80024858u) return FullViewCall::bottom_rect;
        break;
    case set_def_draw_env:
        if (ra == 0x80024fbcu) return FullViewCall::top_env;
        if (ra == 0x80022ec0u) return FullViewCall::bottom_env;
        break;
    default:
        break;
    }
    return FullViewCall::none;
}

int full_view_draw(std::uint32_t target, std::uint32_t ra) {
    if (target != draw_list) return -1;
    if (ra == 0x80024fe0u) return 0;
    if (ra == 0x80022ed8u) return 1;
    return -1;
}

int full_view_projecting(std::uint32_t target, std::uint32_t ra, int view) {
    if (target == draw_list) return -1;
    if (target != view_rect) return view;
    switch (full_view_call(target, ra)) {
    case FullViewCall::top_rect: return 0;
    case FullViewCall::bottom_rect: return 1;
    default: return -1;
    }
}

void hide_drawing(std::vector<std::uint32_t>& words) {
    for (std::size_t i = 0; i < words.size();) {
        const std::size_t length = am3d::platform::gp0_command_words(words.data() + i, words.size() - i);
        if (length == 0) break;
        // psx-spx GPU commands: 0x02 fill, 0x20 to 0x7f polygons, lines
        // and rectangles. 0x00 is a NOP.
        const unsigned op = words[i] >> 24;
        if (op == 0x02u || (op >= 0x20u && op < 0x80u)) {
            for (std::size_t k = 0; k < length; ++k) words[i + k] = 0u;
        }
        i += length;
    }
}

}  // namespace am3d::recomp::detail
