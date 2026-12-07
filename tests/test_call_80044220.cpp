// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_80043df4.hpp"
#include "call_80044220.hpp"
#include "alpine_walk_state.hpp"
#include "native_session.hpp"
#include "pad_state.hpp"

#include <cstdint>

namespace {

void hold(am3d::platform::NativeSession& session, am3d::platform::PadState& pad,
          std::uint16_t buttons) {
    pad = am3d::platform::advance_pad_state(pad, true, buttons, false);
    am3d::platform::step_native_session(session, pad);
}

am3d::platform::NativeSession walk_session(std::int16_t heading) {
    am3d::platform::NativeSession session;
    session.alp1 = true;
    session.walk_frames.push_back({0, 256, 0, 1000});
    session.walk_frames.push_back({0, 256, 0, 1000});
    session.walk.count = 2;
    session.heading.heading = heading;
    session.world.x = 1000;
    session.world.z = 2000;
    return session;
}

}

int main() {
    if (am3d::exe::turn_word_80043df4(0x80u, 0) != -128) {
        return 1;
    }
    if (am3d::exe::turn_word_80043df4(0xa0u, 3) != -128) {
        return 2;
    }
    if (am3d::exe::turn_word_80043df4(0x20u, 0) != 127) {
        return 3;
    }
    if (am3d::exe::turn_word_80043df4(0, -4) != -4) {
        return 4;
    }

    am3d::exe::Heading80044220 left;
    left.input = -128;
    left.scale = 0x32;
    am3d::exe::call_80044220(left);
    if (left.heading != 9 || left.turn != 50) {
        return 5;
    }
    am3d::exe::call_80044220(left);
    if (left.heading != 0x1c || left.turn != 100) {
        return 6;
    }
    const std::int32_t later_scale[] = {0x32, 0x32, 0x32, 0x22, 0x21, 0x21};
    const std::int16_t later_heading[] = {57, 96, 144, 181, 221, 266};
    const std::int32_t later_turn[] = {150, 200, 250, 284, 317, 350};
    for (int i = 0; i < 6; ++i) {
        left.scale = later_scale[i];
        am3d::exe::call_80044220(left);
        if (left.heading != later_heading[i] || left.turn != later_turn[i]) {
            return 18;
        }
    }

    am3d::exe::Heading80044220 right;
    right.input = 127;
    right.scale = 0x32;
    am3d::exe::call_80044220(right);
    if (right.heading != 4086 || right.turn != -50) {
        return 7;
    }
    am3d::exe::call_80044220(right);
    if (right.heading != 4066 || right.turn != -100) {
        return 8;
    }

    am3d::exe::Heading80044220 cleared;
    cleared.heading = 9;
    cleared.turn = 50;
    cleared.input = -128;
    cleared.rate_cleared = true;
    am3d::exe::call_80044220(cleared);
    if (cleared.heading != 9 || cleared.turn != 0) {
        return 9;
    }

    am3d::platform::PadState pad;
    am3d::platform::NativeSession turning = walk_session(0);
    hold(turning, pad, 0xff7fu);
    if (turning.heading.heading != 9 || turning.world.x != 1000 || turning.world.z != 2000 ||
        turning.world.heading != 0) {
        return 10;
    }
    hold(turning, pad, 0xff7fu);
    hold(turning, pad, 0xff7fu);
    if (turning.heading.heading != 9 || turning.frames != 3u) {
        return 11;
    }
    hold(turning, pad, 0xff7fu);
    if (turning.heading.heading != 0x1c) {
        return 12;
    }

    am3d::platform::NativeSession straight = walk_session(0);
    am3d::platform::NativeSession turned = walk_session(0x1c);
    am3d::platform::PadState up_a;
    am3d::platform::PadState up_b;
    hold(straight, up_a, 0xffefu);
    hold(turned, up_b, 0xffefu);
    if (straight.world.x == turned.world.x && straight.world.z == turned.world.z) {
        return 13;
    }
    if (straight.world.x != 1000 || straight.world.z != 2012) {
        return 14;
    }
    if (turned.world.x != 999 || turned.world.z != 2011) {
        return 15;
    }
    am3d::platform::NativeSession right_turn = walk_session(0);
    am3d::platform::PadState right_pad;
    hold(right_turn, right_pad, 0xffdfu);
    if (right_turn.heading.heading != 4086 || right_turn.world.heading != 0) {
        return 16;
    }
    am3d::exe::Heading80044220 skipped;
    skipped.heading = 9;
    skipped.turn = 50;
    skipped.input = -128;
    skipped.skipped = true;
    am3d::exe::call_80044220(skipped);
    if (skipped.heading != 9 || skipped.turn != 50) {
        return 17;
    }
    return 0;
}
