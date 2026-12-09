// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace am3d::recomp {

// The files an online match can read, relative to the extracted disc
// folder, with '/' between parts, in byte order: every file under DATA,
// MISSION.INI and the executable. Names that start with '.' are left out
// (a desktop can add those). Movies are left out because a match does not
// play them. See docs/research/re/two-player-maps.md#gameplay-inputs.
// A file a mod adds under DATA, or beside MISSION.INI, is an input too
// (docs/research/re/mod-files.md).
std::vector<std::string> gameplay_inputs(const std::filesystem::path& disc_dir,
                                         const std::string& exe_name,
                                         const std::filesystem::path& mods_dir = {});

// The lockstep hash of those files through resolver_hash, each read from
// mods_dir first and then disc_dir. Empty when a file cannot be read.
std::string gameplay_hash(const std::string& mods_dir, const std::filesystem::path& disc_dir,
                          const std::string& exe_name);

}  // namespace am3d::recomp
