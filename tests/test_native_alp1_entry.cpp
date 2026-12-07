// SPDX-License-Identifier: GPL-3.0-or-later
#include "alp1_mission_startup_trigger_fixture.hpp"
#include "native_session.hpp"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <limits>
#include <cstring>
#include <stdexcept>
#include <string>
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
    // Synthetic words exercise the cited offsets and mask with unrelated flag bits.
    constexpr std::size_t cell = 0x1fbc8;
    std::vector<std::uint8_t> map(cell + 4);
    map[cell] = 0x63; map[cell + 1] = 0xa1;
    map[cell - 0x400] = 0x65; map[cell - 0x3ff] = 0x61;
    map[cell - 0x3fc] = 0x06; map[cell - 0x3fb] = 0xe2;
    const auto write_map = [&](std::size_t size) {
        std::ofstream out(scratch.root / "DATA/ALP1.MAP", std::ios::binary);
        out.write(reinterpret_cast<const char*>(map.data()), size);
    };
    write_map(map.size());
    enter_alp1_session(session, scratch.root);
    if (!session.spawn_ground ||
        session.spawn_ground->elevations != std::array<int, 3>{0x160, 0x160, 0x200}) return 11;
    FillVram vram;
    draw_native_session(session, {0, 256}, vram, nullptr, 0);
    if (vram.pixel(260, 256 + 97) == vram.pixel(280, 256 + 97)) return 12;
    write_map(cell + 3);
    enter_alp1_session(session, scratch.root);
    if (session.spawn_ground) return 13;
    draw_native_session(session, {0, 256}, vram, nullptr, 0);
    if (vram.pixel(260, 256 + 97) != vram.pixel(280, 256 + 97) ||
        vram.pixel(210, 256 + 110) == vram.pixel(280, 256 + 97)) return 14;
    map[cell] |= 8;
    write_map(map.size());
    enter_alp1_session(session, scratch.root);
    if (session.spawn_ground) return 15;
    std::vector<std::uint8_t> scn(0x90, 0);
    scn[0x60] = 1;
    scn[0x64] = 0x05;
    scn[0x65] = 0x80;
    scn[0x68] = 0xa2;
    scn[0x69] = 0x1d;
    scn[0x6c] = 0x5b;
    scn[0x6d] = 0x10;
    scn[0x73] = 12;
    const char* actor = "GreenSarge1";
    for (int i = 0; actor[i] != 0; ++i)
        scn[0x74 + i] = static_cast<std::uint8_t>(actor[i]);
    { std::ofstream out(scratch.root / "DATA/ALP1.SCN", std::ios::binary);
      out.write(reinterpret_cast<const char*>(scn.data()), static_cast<std::streamsize>(scn.size())); }
    enter_alp1_session(session, scratch.root);
    if (!session.scenario_player || session.spawn.x != 120 || session.world.x != 0x3b640 ||
        session.world.z != 0x1f29f || session.world.heading != 0 ||
        std::strcmp(session.model_name, "greensarge") != 0)
        return 16;
    return 0;
}
