// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>

namespace am3d::exe {

// Retail order at 0x80025af4. Each step is 0x80063780 (replace from '.' )
// then 0x80063668 (file size). The bytes in the exe are lowercase.
inline constexpr const char* kMissionPackSuffixes[] = {
    ".tms", ".mdl", ".glb", ".obj", ".ai", ".map", ".scn", ".txt",
};
inline constexpr std::size_t kMissionPackSuffixCount = 8u;

// Writes stem + index + ".xxx", then replaces from the dot. Returns false
// when the buffer cannot hold the result.
bool mission_pack_name(char* out, std::size_t cap, const char* stem, int index,
                       const char* suffix);

struct MissionPackFile {
    char name[16]{};
    std::uint32_t bytes = 0;
    bool present = false;
};

struct MissionPackResult {
    MissionPackFile files[kMissionPackSuffixCount]{};
    bool map_present = false;
    bool tms_present = false;
    std::uint32_t map_bytes = 0;
    std::uint32_t tms_bytes = 0;
    // First little-endian word of a .tms file. ALP1's owner file is 64.
    // Each following slot is 16 bytes and holds one TIM name.
    std::uint32_t tms_name_slots = 0;
    bool tms_header_ok = false;
};

// Looks up DATA/<NAME> with the directory's uppercase spelling.
// stem "ALP" and index 1 match the disc names ALP1.*.
MissionPackResult load_mission_pack_from_disc_root(const std::filesystem::path& disc_root,
                                                   const char* stem, int index);

}  // namespace am3d::exe
