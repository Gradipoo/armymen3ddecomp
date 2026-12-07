// SPDX-License-Identifier: GPL-3.0-or-later
#include "alp1_mission_live_movement.hpp"
#include "mission_movement_slice.hpp"
#include "native_session.hpp"
#include "pad_state.hpp"

int main() {
    am3d::exe::MissionMovementStartState world{50, 1252, 50};
    am3d::platform::PadState pad;
    constexpr std::uint16_t kAllReleased = 0xffffu;
    constexpr std::uint16_t kCrossHeld = static_cast<std::uint16_t>(
        ~am3d::exe::kAlp1NativeCrossBit);
    for (int i = 0; i < 4; ++i) {
        pad = am3d::platform::advance_pad_state(pad, true, kAllReleased, false);
        am3d::platform::NativeSession session;
        session.alp1 = true;
        session.world = world;
        am3d::platform::step_native_session(session, pad);
        world = session.world;
    }
    if (world.x != 50 || world.z != 1252) {
        return 1;
    }
    for (int i = 0; i < 4; ++i) {
        pad = am3d::platform::advance_pad_state(pad, true, kCrossHeld, false);
        am3d::platform::NativeSession session;
        session.alp1 = true;
        session.world = world;
        am3d::platform::step_native_session(session, pad);
        world = session.world;
    }
    const auto step = am3d::exe::alp1_cross_forward_step(50);
    if (world.x != 50 + 4 * step.dx || world.z != 1252 + 4 * step.dz) {
        return 2;
    }
    am3d::exe::MissionPadScript script{};
    script.length = 8u;
    for (std::size_t i = 0u; i < 4u; ++i) {
        script.s2[i] = am3d::exe::MissionPadScript::kPadIdleS2;
    }
    for (std::size_t i = 4u; i < 8u; ++i) {
        script.s2[i] = am3d::exe::MissionPadScript::kPadCrossS2;
    }
    am3d::exe::MissionMovementStartState scripted{50, 1252, 50};
    am3d::exe::MissionMovementStartState scripted_out{};
    const auto run =
        am3d::exe::run_mission_movement_frames(script, scripted, scripted_out);
    if (run.frames_run != 8u || scripted_out.z != world.z || scripted_out.x != world.x) {
        return 3;
    }
    return 0;
}