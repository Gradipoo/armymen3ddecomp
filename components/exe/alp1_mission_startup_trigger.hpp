// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "mission_movement_slice.hpp"

#include <cstddef>
#include <cstdint>
#include <filesystem>

namespace am3d::exe {

constexpr std::size_t kAlp1TxtStartupScanBytes = 4096u;

// Behavior reference: docs/research/re/alp1-mission-startup-trigger.md.
bool alp1_txt_has_startup_trigger(const std::uint8_t* data, std::size_t size);
bool load_alp1_startup_trigger_from_disc_root(const std::filesystem::path& disc_root);

}  // namespace am3d::exe