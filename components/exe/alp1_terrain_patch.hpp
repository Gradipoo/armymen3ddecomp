// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "mission_movement_slice.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <optional>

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

// One ground-query triangle from the Downed Chopper start.
// See docs/research/re/alp1-spawn-ground-triangle.md.
struct Alp1SpawnGroundTriangle {
    static constexpr int cell_size = 0x400;
    static constexpr int query_column_fraction = 0x214;
    static constexpr int query_row_fraction = 0xc3;
    std::array<int, 3> elevations{};
};

std::optional<Alp1SpawnGroundTriangle> load_alp1_spawn_ground_triangle(
    const std::filesystem::path& disc_root);

// Behavior reference: docs/research/re/alp1-terrain-patch.md.
Alp1TerrainPatchResult parse_alp1_terrain_patch_from_map(
    const std::uint8_t* map_bytes, std::size_t map_size, std::int32_t origin_x,
    std::int32_t origin_z);
Alp1TerrainPatchResult load_alp1_terrain_patch_from_disc_root(
    const std::filesystem::path& disc_root, std::int32_t spawn_x,
    std::int32_t spawn_z);

struct Alp1TerrainPatchBounds {
    std::int32_t min_x = 0;
    std::int32_t max_x = 0;
    std::int32_t min_z = 0;
    std::int32_t max_z = 0;
};

Alp1TerrainPatchBounds alp1_terrain_patch_bounds(const Alp1TerrainPatch& patch);
bool alp1_world_inside_terrain_patch(const MissionMovementStartState& world,
                                     const Alp1TerrainPatch& patch);

}  // namespace am3d::exe
