// SPDX-License-Identifier: GPL-3.0-or-later
#include "native_session.hpp"

#include <array>
#include <iostream>

namespace {

using am3d::platform::NativeSession;

constexpr std::uint16_t up = 1u << 4;
constexpr std::uint16_t right = 1u << 5;
constexpr std::uint16_t left = 1u << 7;

// X, Z, 12-bit heading, turn accumulator, clip index, clip time, VSync counter.
using Checkpoint = std::array<std::int64_t, 7>;

struct Frame {
    std::uint16_t held;
    bool connected;
    Checkpoint expected;
};

// Each row supplies one host VSync. The movement subset samples every
// third VSync. The tape includes turning, release, and a disconnected pad.
constexpr Frame tape[] = {
    {up, true, {1024, 2096, 0, 0, 0, 50, 50}},
    {up, true, {1024, 2096, 0, 0, 0, 50, 50}},
    {up | left, true, {1024, 2096, 0, 0, 0, 50, 50}},
    {up | left, true, {1014, 2148, 9, 50, 1, 34, 100}},
    {up | left, true, {1014, 2148, 9, 50, 1, 34, 100}},
    {0, true, {1014, 2148, 9, 50, 1, 34, 100}},
    {left, true, {1014, 2148, 28, 100, 1, 34, 150}},
    {left, true, {1014, 2148, 28, 100, 1, 34, 150}},
    {left, false, {1014, 2148, 28, 100, 1, 34, 150}},
    {left, false, {1014, 2148, 28, 0, 1, 34, 200}},
    {up | right, true, {1014, 2148, 28, 0, 1, 34, 200}},
    {up | right, true, {1014, 2148, 28, 0, 1, 34, 200}},
    {up | right, true, {987, 2178, 18, -50, 1, 84, 250}},
    {up, true, {987, 2178, 18, -50, 1, 84, 250}},
    {0, true, {987, 2178, 18, -50, 1, 84, 250}},
    {up, true, {992, 2254, 18, 0, 0, 35, 300}},
    {up, false, {992, 2254, 18, 0, 0, 35, 300}},
    {0, true, {992, 2254, 18, 0, 0, 35, 300}},
    {0, true, {992, 2254, 18, 0, 0, 35, 350}},
};

NativeSession start_session() {
    NativeSession session;
    am3d::platform::enter_alp1_session(session, {});
    session.world.x = 1000;
    session.world.z = 2000;
    session.walk_frames = {{32, 128, 0, 66}, {-48, 64, 0, 99}};
    session.walk.count = 3;
    session.walk.word_at_4 = 1;
    session.walk.byte_at_e = 1;
    return session;
}

Checkpoint checkpoint(const NativeSession& session) {
    return {session.world.x, session.world.z, session.heading.heading, session.heading.turn,
            session.walk.index, session.walk.time, session.clock.counter};
}

bool check(const NativeSession& session, const Checkpoint& expected, std::uint64_t frame,
           const char* mode) {
    const auto actual = checkpoint(session);
    if (actual == expected && session.frames == frame && !session.quit) return true;
    std::cerr << mode << " checkpoint at VSync " << frame << " (actual frame "
              << session.frames << ", quit " << session.quit << ")\n";
    std::cerr << "Expected: ";
    for (const auto value : expected) std::cerr << value << ' ';
    std::cerr << "\nActual:   ";
    for (const auto value : actual) std::cerr << value << ' ';
    std::cerr << '\n';
    return false;
}

}

int main() {
    using namespace am3d::platform;
    auto headless = start_session();
    auto rendered = start_session();
    PadState pad;
    FillVram vram;
    const am3d::exe::DisplayFillState drawing{0, 0, 0, 0, 512, 240};

    std::uint64_t frame = 0;
    for (const auto& input : tape) {
        ++frame;
        pad = advance_pad_state(pad, input.connected, static_cast<std::uint16_t>(~input.held), false);
        step_native_session(headless, pad);
        step_native_session(rendered, pad);
        draw_native_session(rendered, drawing, vram, nullptr, 0);
        if (!check(headless, input.expected, frame, "headless") ||
            !check(rendered, input.expected, frame, "rendered")) return 1;
    }
    return 0;
}
