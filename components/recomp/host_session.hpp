// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>
#include <filesystem>
#include <string>

#include "host_settings.hpp"
#include "online_menu.hpp"

namespace am3d::recomp {

// Run original translated code from the EXE entry. Each host frame applies a
// pad snapshot and credits one VBlank. The diagnostic ALP1 mover is not used.
// The window, fullscreen, scaling and keyboard and mouse bindings come
// from settings. Only the resulting pad word reaches the guest.
// When online is not null and the original frontend runs, the 2 Players
// menu gets the Online entry. Confirming Host game or Join game ends the
// session and stores the choice there.
int run_translated_session(const std::string& title, bool hidden, std::uint64_t frame_limit,
                           bool capture, const std::filesystem::path& exe_path,
                           const am3d::platform::HostSettings& settings =
                               am3d::platform::default_host_settings(),
                           OnlineChoice* online = nullptr);

}  // namespace am3d::recomp
