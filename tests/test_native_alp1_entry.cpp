// SPDX-License-Identifier: GPL-3.0-or-later
#include "alp1_mission_startup_trigger_fixture.hpp"
#include "native_session.hpp"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <vector>

namespace {
struct Scratch {
    std::filesystem::path root = std::filesystem::temp_directory_path() /
        ("am3d-native-alp1-" + std::to_string(
            std::chrono::steady_clock::now().time_since_epoch().count()));
    Scratch() {
        if (!std::filesystem::create_directory(root)) throw std::runtime_error("scratch exists");
    }
    ~Scratch() { std::error_code error; std::filesystem::remove_all(root, error); }
};
}

int main() {
    using namespace am3d::platform;
    NativeSession session;
    enter_alp1_session(session, {});
    if (!session.alp1 || session.spawn_from_pad || session.world.x ||
        session.world.z || session.world.heading || session.frames) return 1;
    Scratch scratch;
    // Explicit owner roots must not silently use a synthetic spawn on failure.
    try { enter_alp1_session(session, scratch.root); return 2; }
    catch (const std::runtime_error&) {}
    std::filesystem::create_directory(scratch.root / "DATA");
    const auto pad_path = scratch.root / "DATA/ALP1.PAD";
    { std::ofstream out(pad_path, std::ios::binary); out << "short"; }
    try { enter_alp1_session(session, scratch.root); return 3; }
    catch (const std::runtime_error&) {}
    // Original synthetic record. High words deliberately differ from low words.
    std::vector<std::uint8_t> bytes(0x30);
    bytes[0x20] = 120; bytes[0x22] = 0xab;
    bytes[0x24] = 0x2c; bytes[0x25] = 1; bytes[0x27] = 0xcd;
    bytes[0x28] = 80; bytes[0x2a] = 0xef;
    { std::ofstream out(pad_path, std::ios::binary | std::ios::trunc);
      out.write(reinterpret_cast<const char*>(bytes.data()), bytes.size()); }
    enter_alp1_session(session, scratch.root);
    if (!session.spawn_from_pad || session.world.x != 120 || session.world.z != 300 ||
        session.world.heading != 80 || session.spawn.x != 120 || session.frames) return 4;
    PadState pad;
    // Up advances world Z; right advances heading.
    pad = advance_pad_state(pad, true, 0xffcfu, false);
    for (int i = 0; i < 32; ++i) step_native_session(session, pad);
    if (session.world.x != 120 || session.world.z != 332 || session.world.heading != 240 ||
        session.x != 240u || session.y != 112u) return 5;
    pad = advance_pad_state(pad, true, 0xffffu, false);
    step_native_session(session, pad);
    if (session.world.x != 120 || session.world.z != 332) return 6;
    // World coordinates keep advancing even when the diagnostic viewport clips.
    session.world.x = std::numeric_limits<std::int32_t>::max();
    pad = advance_pad_state(pad, true, 0xffdfu, false);
    step_native_session(session, pad);
    if (session.world.x != std::numeric_limits<std::int32_t>::max() || session.x != 240u) return 7;
    enter_alp1_session(session, {});
    if (session.spawn_from_pad || session.world.x || session.world.z || session.frames ||
        session.x != 240 || session.y != 112) return 8;
    const auto txt_fixture = am3d::exe::alp1_mission_startup_trigger_fixture_txt();
    { std::ofstream out(scratch.root / "DATA/ALP1.TXT", std::ios::binary);
      out.write(txt_fixture.data(), static_cast<std::streamsize>(txt_fixture.size())); }
    enter_alp1_session(session, scratch.root);
    if (!session.startup_trigger_armed || session.startup_trigger_fired) return 9;
    PadState idle;
    idle = advance_pad_state(idle, true, 0xffffu, false);
    step_native_session(session, idle);
    if (!session.startup_trigger_fired || !session.startup_marker_green || session.frames != 1u) {
        return 10;
    }
    return 0;
}
