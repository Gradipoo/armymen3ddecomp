// SPDX-License-Identifier: GPL-3.0-or-later
// Disc-free checks of the online full view: which calls change, which
// draw call sends each view, and that a hidden view keeps its length.
#include "full_view.hpp"

#include <cstdint>
#include <cstdio>
#include <vector>

using namespace am3d::recomp::detail;

static int failures = 0;

static void check(bool ok, const char* what) {
    if (!ok) {
        std::printf("FAIL %s\n", what);
        ++failures;
    }
}

int main() {
    // 1. Each view's SetGeomOffset, view rectangle and draw environment.
    check(full_view_call(0x8007e130u, 0x80024788u) == FullViewCall::view_offset, "top view offset");
    check(full_view_call(0x8007e130u, 0x80024844u) == FullViewCall::view_offset, "bottom view offset");
    check(full_view_call(0x80076020u, 0x800247acu) == FullViewCall::top_rect, "top rectangle");
    check(full_view_call(0x80076020u, 0x80024858u) == FullViewCall::bottom_rect, "bottom rectangle");
    check(full_view_call(0x8008aafcu, 0x80024fbcu) == FullViewCall::top_env, "top environment");
    check(full_view_call(0x8008aafcu, 0x80022ec0u) == FullViewCall::bottom_env, "bottom environment");

    // 2. The same callees from other places do not change. The single
    //    view at 0x800248e0 and the full-screen list at 0x80022e48 stay.
    check(full_view_call(0x8007e130u, 0x800248e8u) == FullViewCall::none, "single view offset");
    check(full_view_call(0x8008aafcu, 0x80022e50u) == FullViewCall::none, "full-screen environment");
    check(full_view_call(0x80076020u, 0x80024788u) == FullViewCall::none, "callee must match too");

    // 3. The draw calls of the two views. The full-screen list is neither.
    check(full_view_draw(draw_list, 0x80024fe0u) == 0, "top view list");
    check(full_view_draw(draw_list, 0x80022ed8u) == 1, "bottom view list");
    check(full_view_draw(draw_list, 0x80022e68u) == -1, "full-screen list");
    check(full_view_draw(0x80086bbcu, 0x80024fe0u) == -1, "other callee");

    // 4. A hidden view keeps its words. Draw area, texture page and
    //    transfers stay. Fill, polygon, line and rectangle become NOPs.
    std::vector<std::uint32_t> words = {
        0xe3000000u,                                         // draw area top left
        0x02746870u, 0x00000000u, 0x00780200u,               // fill 512x120
        0x20ff0000u, 0x00000000u, 0x00100010u, 0x00000020u,  // flat triangle
        0x4800ff00u, 0x00000000u, 0x00100010u, 0x00200020u, 0x55555555u,  // polyline
        0x80000000u, 0x00000000u, 0x00000000u, 0x00010002u,  // VRAM copy
        0x64808080u, 0x00500020u, 0x7ea05800u, 0x00080028u,  // textured rectangle
        0xa0000000u, 0x00000000u, 0x00010002u, 0x12345678u,  // upload of one word
        0xe1000600u,                                         // texture page
    };
    const auto before = words;
    hide_drawing(words);
    check(words.size() == before.size(), "length kept");
    check(words[0] == before[0], "draw area kept");
    for (std::size_t i = 1; i <= 16 - 4; ++i) check(words[i] == 0u, "drawing hidden");
    for (std::size_t i = 13; i <= 16; ++i) check(words[i] == before[i], "copy kept");
    for (std::size_t i = 17; i <= 20; ++i) check(words[i] == 0u, "rectangle hidden");
    for (std::size_t i = 21; i < words.size(); ++i) check(words[i] == before[i], "upload and state kept");

    // 5. The projecting view: each view's rectangle starts it, the help
    //    overlay's rectangle at 0x8001ca30 and the frame's list end it,
    //    other calls keep it.
    check(full_view_projecting(0x80076020u, 0x800247acu, -1) == 0, "top view projects");
    check(full_view_projecting(0x80035e8cu, 0x8002482cu, 0) == 0, "world draw keeps the view");
    check(full_view_projecting(0x80076020u, 0x80024858u, 0) == 1, "bottom view projects");
    check(full_view_projecting(0x80076020u, 0x8001ca38u, 1) == -1, "other rectangle ends it");
    check(full_view_projecting(draw_list, 0x80024fe0u, 1) == -1, "frame list ends it");

    // 6. Unit placement FUN_8001be8c: the help panel offset and the
    //    prompt text. The help box corners take the GTE offset and stay.
    //    The other text calls (title and unit list) stay.
    check(full_view_call(0x8007e130u, 0x8001ca24u) == FullViewCall::help_offset, "help panel offset");
    check(full_view_call(0x8007100cu, 0x8001cb6cu) == FullViewCall::none, "help box corner stays");
    check(full_view_call(0x8007c4ecu, 0x8001c898u) == FullViewCall::select_prompt, "select prompt");
    check(full_view_call(0x8007c4ecu, 0x8001c868u) == FullViewCall::none, "title text stays");
    check(full_view_call(0x8007c4ecu, 0x8001c8e8u) == FullViewCall::none, "unit names stay");
    check(full_view_call(0x8007c4ecu, 0x8001c924u) == FullViewCall::none, "unit counts stay");
    // The box rows 35 to 97 move with the offset (60 to help_offset_y),
    // and the prompt row 100 moves down. Both stay inside 240 lines.
    check(97u + help_offset_y - 60u < 240u && 100u + prompt_shift < 240u, "moved HUD stays on screen");

    if (failures == 0) std::printf("full_view: ok\n");
    return failures == 0 ? 0 : 1;
}
