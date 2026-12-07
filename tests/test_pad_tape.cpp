// SPDX-License-Identifier: GPL-3.0-or-later
#include "pad_tape.hpp"
#include "runtime.hpp"
#include "runtime_internal.hpp"

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

constexpr std::uint16_t kIdle = 0xffffu;
constexpr std::uint16_t kUp = 0xffefu;
constexpr std::uint16_t kDown = 0xffbfu;

int fail(int code) { return code; }

std::filesystem::path fixture_dir() {
    const auto path = std::filesystem::path("pad-tape-fixture");
    std::filesystem::create_directories(path);
    return path;
}

}  // namespace

int main() {
    using am3d::recomp::TwoPadFrame;
    using am3d::recomp::apply_host_pad;
    using am3d::recomp::apply_host_pad2;
    using am3d::recomp::load_pad_tape;
    using am3d::recomp::load_two_pad_tape;
    using am3d::recomp::save_pad_tape;
    using am3d::recomp::save_two_pad_tape;
    using am3d::recomp::detail::digital_pad2_buttons;
    using am3d::recomp::detail::digital_pad2_connected;
    using am3d::recomp::detail::digital_pad_buttons;
    using am3d::recomp::detail::digital_pad_connected;

    // Short press, hold, and release on each slot. Slot 1 is Up. Slot 2 is Down.
    const std::vector<TwoPadFrame> played{
        {kIdle, kIdle}, {kUp, kIdle}, {kUp, kDown}, {kIdle, kDown}, {kIdle, kIdle},
    };
    const auto dir = fixture_dir();
    const auto combined = dir / "pads.tape";
    const auto tape1 = dir / "pad1.tape";
    const auto tape2 = dir / "pad2.tape";
    save_two_pad_tape(combined, played);
    std::vector<std::uint16_t> slot1;
    std::vector<std::uint16_t> slot2;
    for (const auto& frame : played) {
        slot1.push_back(frame.pad1);
        slot2.push_back(frame.pad2);
    }
    save_pad_tape(tape1, slot1);
    save_pad_tape(tape2, slot2);

    const auto loaded = load_two_pad_tape(combined);
    if (loaded.size() != played.size()) return fail(1);
    for (std::size_t index = 0; index < played.size(); ++index) {
        if (loaded[index].pad1 != played[index].pad1 || loaded[index].pad2 != played[index].pad2) {
            return fail(2);
        }
    }
    if (load_pad_tape(tape1) != slot1) return fail(3);
    if (load_pad_tape(tape2) != slot2) return fail(4);

    std::vector<std::uint16_t> from_pairs1;
    std::vector<std::uint16_t> from_pairs2;
    for (const auto& frame : loaded) {
        from_pairs1.push_back(frame.pad1);
        from_pairs2.push_back(frame.pad2);
    }
    if (from_pairs1 != slot1 || from_pairs2 != slot2) return fail(5);

    apply_host_pad(true, kIdle);
    apply_host_pad2(true, kIdle);
    if (!digital_pad_connected || digital_pad_buttons != kIdle) return fail(6);
    if (!digital_pad2_connected || digital_pad2_buttons != kIdle) return fail(7);

    apply_host_pad(true, loaded[1].pad1);
    apply_host_pad2(true, loaded[1].pad2);
    if (digital_pad_buttons != kUp || digital_pad2_buttons != kIdle) return fail(8);

    apply_host_pad(true, loaded[2].pad1);
    apply_host_pad2(true, loaded[2].pad2);
    if (digital_pad_buttons != kUp || digital_pad2_buttons != kDown) return fail(9);

    apply_host_pad(true, loaded[3].pad1);
    apply_host_pad2(true, loaded[3].pad2);
    if (digital_pad_buttons != kIdle || digital_pad2_buttons != kDown) return fail(10);

    apply_host_pad(true, loaded[4].pad1);
    apply_host_pad2(true, loaded[4].pad2);
    if (digital_pad_buttons != kIdle || digital_pad2_buttons != kIdle) return fail(11);

    try {
        save_two_pad_tape(dir / "odd.tape", {});
        return fail(12);
    } catch (const std::invalid_argument&) {
    }
    {
        std::ofstream odd(dir / "odd.tape", std::ios::binary | std::ios::trunc);
        odd << "ffff ffef ffef\n";
    }
    try {
        load_two_pad_tape(dir / "odd.tape");
        return fail(13);
    } catch (const std::invalid_argument&) {
    }
    return 0;
}
