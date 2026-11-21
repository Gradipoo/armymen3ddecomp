// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "mission_movement_slice.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>

namespace am3d::exe {

constexpr std::size_t kAlp1TerrainPatchWidth = 16u;
constexpr std::size_t kAlp1TerrainPatchHeight = 16u;
constexpr std::size_t kAlp1TerrainPatchSampleBytes =
    kAlp1TerrainPatchWidth * kAlp1TerrainPatchHeight * 2u;
// Measured owner span-5 anchor. See docs/research/re/alp1-terrain-patch.md.
constexpr std::uint32_t kAlp1TerrainPatchSpanStart = 0x186cu;
constexpr std::uint32_t kAlp1TerrainPatchInSpanOffset = 0x11200u;

struct Alp1TerrainPatch {
    std::int32_t origin_x = 0;
    std::int32_t origin_z = 0;
    std::array<std::int16_t, kAlp1TerrainPatchWidth * kAlp1TerrainPatchHeight> samples{};
};

struct Alp1TerrainPatchResult {
    bool ok = false;
    Alp1TerrainPatch patch{};
};

// Behavior reference: docs/research/re/alp1-terrain-patch.md.
Alp1TerrainPatchResult parse_alp1_terrain_patch_from_map(
    const std::uint8_t* map_bytes, std::size_t map_size, std::int32_t origin_x,
    std::int32_t origin_z);
Alp1TerrainPatchResult load_alp1_terrain_patch_from_disc_root(
    const std::filesystem::path& disc_root, std::int32_t spawn_x,
    std::int32_t spawn_z);

}  // namespace am3d::exe