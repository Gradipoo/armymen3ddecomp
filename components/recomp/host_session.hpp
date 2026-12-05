// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>
#include <filesystem>
#include <string>

namespace am3d::recomp {

// Run original translated code from the EXE entry. Each host frame applies a
// pad snapshot and credits one VBlank. The diagnostic ALP1 mover is not used.
int run_translated_session(const std::string& title, bool hidden, std::uint64_t frame_limit,
                           bool capture, const std::filesystem::path& exe_path);

}  // namespace am3d::recomp
