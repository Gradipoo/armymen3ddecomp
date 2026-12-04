// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <array>
#include <cstdint>
#include <filesystem>

namespace am3d::recomp::detail {

using CdSector = std::array<uint8_t, 2048>;

bool mount_cd_track(const std::filesystem::path &path, uint32_t first, uint32_t count);
bool read_cd_sector(uint32_t lba, CdSector &sector);

} // namespace am3d::recomp::detail
