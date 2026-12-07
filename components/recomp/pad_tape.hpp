// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>
#include <filesystem>
#include <vector>

namespace am3d::recomp {

// One connected-pad host frame. Active-low digital words. All released is
// 0xffff. Player-slot order is pad 1 then pad 2.
struct TwoPadFrame {
    std::uint16_t pad1 = 0xffff;
    std::uint16_t pad2 = 0xffff;
};

// Whitespace-separated hexadecimal words. One file is one controller.
std::vector<std::uint16_t> load_pad_tape(const std::filesystem::path& path);
void save_pad_tape(const std::filesystem::path& path, const std::vector<std::uint16_t>& words);

// Pairs in player-slot order, one pair per VBlank. Whitespace may wrap.
std::vector<TwoPadFrame> load_two_pad_tape(const std::filesystem::path& path);
void save_two_pad_tape(const std::filesystem::path& path, const std::vector<TwoPadFrame>& frames);

}  // namespace am3d::recomp
