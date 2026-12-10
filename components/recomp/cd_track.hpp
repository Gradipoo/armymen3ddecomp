// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <array>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

#include "toy_kit.hpp"

namespace am3d::recomp::detail {

using CdSector = std::array<uint8_t, 2048>;
using CdRawSector = std::array<uint8_t, 2352>;

void set_cd_mods_dir(const std::filesystem::path &path);
bool mount_cd_track(const std::filesystem::path &path, uint32_t first, uint32_t count,
                    const std::vector<uint32_t> &positions);
bool read_cd_sector(uint32_t lba, CdSector &sector);
// The bytes of a mounted mod file by its disc path, such as
// "DATA/BIGSHOE.INI", in any case. False when no mod supplies it.
bool read_cd_mod_file(const std::string &path, std::vector<uint8_t> &bytes);
// The toy packs of the mods folder, with their model ids. See toy_kit.hpp.
const std::vector<ToyPack> &cd_toy_packs();
bool read_cd_raw_sector(uint32_t lba, CdRawSector &sector);
// CD audio. The cue lists one file per track. Each file starts where the
// one before it ends, so a Setloc position (absolute minus 150, as the
// data track uses it) falls in exactly one file. Data tracks read as
// silence.
bool mount_cd_audio(const std::filesystem::path &cue);
bool read_cd_audio_sector(uint32_t lba, CdRawSector &sector);
uint8_t cd_last_track_bcd();
bool cd_track_time(uint8_t track_bcd, uint8_t &minutes, uint8_t &seconds);

} // namespace am3d::recomp::detail
