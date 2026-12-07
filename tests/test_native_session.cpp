// SPDX-License-Identifier: GPL-3.0-or-later
#include "native_session.hpp"

int main() {
    using namespace am3d::platform;
    NativeSession session;
    PadState pad;
    FillVram vram;
    const am3d::exe::DisplayFillState drawing{0, 0, 0, 0, 512, 240};
    auto frame = [&](std::uint16_t buttons, bool quit = false) {
        pad = advance_pad_state(pad, true, buttons, quit);
        step_native_session(session, pad);
        if (!session.quit) draw_native_session(session, drawing, vram, nullptr, 0);
    };
    frame(0xffffu);
    if (vram.pixel(240, 112) != 0x7fffu) return 1;
    // The marker moves continuously while held, including after its first edge.
    for (int i = 0; i < 32; ++i) frame(0xffdfu);
    if (session.x != 272 || session.y != 112 || session.frames != 33) return 2;
    if (vram.pixel(272, 112) != 0x7fffu || vram.pixel(240, 112) == 0x7fffu) return 3;
    for (int i = 0; i < 32; ++i) frame(0xffffu);
    if (session.x != 272 || session.frames != 65) return 4;
    // A held Cross toggles once; a release followed by a new press toggles again.
    for (int i = 0; i < 4; ++i) frame(0xbfffu);
    if (!session.alternate_color || vram.pixel(272, 112) != 0x001fu) return 5;
    frame(0xffffu);
    frame(0xbfffu);
    if (session.alternate_color || vram.pixel(272, 112) != 0x7fffu) return 6;
    // Opposing directions cancel. Long holds stop at the diagnostic viewport.
    frame(0xff5fu);
    if (session.x != 272) return 7;
    for (int i = 0; i < 600; ++i) frame(0xffdfu);
    if (session.x != 496) return 8;
    const auto frames = session.frames;
    frame(0xffffu, true);
    frame(0xffdfu);
    if (!session.quit || session.frames != frames || session.x != 496) return 9;
    NativeSession start_quit;
    pad = advance_pad_state({}, true, 0xfff7u, false);
    step_native_session(start_quit, pad);
    if (!start_quit.quit || start_quit.frames != 0) return 10;
    return 0;
}
