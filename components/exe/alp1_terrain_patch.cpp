// SPDX-License-Identifier: GPL-3.0-or-later
#include "alp1_terrain_patch.hpp"

#include "alp1_glb_map_index.hpp"
#include "disc_data_file_read.hpp"

#include <cstdint>
#include <vector>

namespace am3d::exe {
namespace {

constexpr std::size_t kMapReadCap = 512u * 1024u;

std::int16_t read_s16(const std::uint8_t* data, std::size_t offset) {
    return static_cast<std::int16_t>(
        static_cast<std::uint16_t>(data[offset]) |
        (static_cast<std::uint16_t>(data[offset + 1u]) << 8u));
}

}  // namespace

std::optional<Alp1SpawnGroundTriangle> load_alp1_spawn_ground_triangle(
    const std::filesystem::path& disc_root) {
    // MAP load and neighbor offsets at 0x8002717c through 0x80027204.
    constexpr std::size_t cell = 0x1fbc8;
    constexpr std::size_t previous_row = cell - 0x400;
    std::vector<std::uint8_t> bytes(cell + 4);
    const auto read = am3d::platform::read_disc_data_file(
        disc_root / MissionSliceDeclaration::kMapPath, bytes.size(), bytes.data());
    if (!read.ok || read.bytes_read < bytes.size() || (bytes[cell] & 8u) != 0u) {
        return std::nullopt;
    }
    const auto elevation = [&bytes](std::size_t offset) {
        return read_s16(bytes.data(), offset) & 0x1fe0;
    };
    return Alp1SpawnGroundTriangle{{
        elevation(cell), elevation(previous_row), elevation(previous_row + 4)}};
}

Alp1TerrainPatchResult parse_alp1_terrain_patch_from_map(
    const std::uint8_t* map_bytes, std::size_t map_size, std::int32_t origin_x,
    std::int32_t origin_z) {
    Alp1TerrainPatchResult result{};
    if (map_bytes == nullptr) {
        return result;
    }
    const std::size_t base =
        static_cast<std::size_t>(kAlp1TerrainPatchSpanStart) +
        static_cast<std::size_t>(kAlp1TerrainPatchInSpanOffset);
    const std::size_t end = base + kAlp1TerrainPatchSampleBytes;
    if (end > map_size) {
        return result;
    }
    result.patch.origin_x = origin_x;
    result.patch.origin_z = origin_z;
    for (std::size_t row = 0u; row < kAlp1TerrainPatchHeight; ++row) {
        for (std::size_t col = 0u; col < kAlp1TerrainPatchWidth; ++col) {
            const std::size_t index = row * kAlp1TerrainPatchWidth + col;
            const std::size_t off = base + index * 2u;
            result.patch.samples[index] = read_s16(map_bytes, off);
        }
    }
    result.ok = true;
    return result;
}

Alp1TerrainPatchResult load_alp1_terrain_patch_from_disc_root(
    const std::filesystem::path& disc_root, std::int32_t spawn_x,
    std::int32_t spawn_z) {
    const auto index = load_alp1_glb_map_spans_from_disc_root(disc_root);
    if (!index.ok || index.spans.empty()) {
        return {};
    }
    const std::filesystem::path map_path = disc_root / MissionSliceDeclaration::kMapPath;
    std::vector<std::uint8_t> map_buffer(kMapReadCap);
    const am3d::platform::DiscDataFileReadResult map_read = am3d::platform::read_disc_data_file(
        map_path, kMapReadCap, map_buffer.data());
    if (!map_read.ok || map_read.bytes_read == 0u) {
        return {};
    }
    const std::int32_t origin_x = spawn_x - 8;
    const std::int32_t origin_z = spawn_z - 8;
    return parse_alp1_terrain_patch_from_map(map_buffer.data(), map_read.bytes_read, origin_x,
                                             origin_z);
}

Alp1TerrainPatchBounds alp1_terrain_patch_bounds(const Alp1TerrainPatch& patch) {
    Alp1TerrainPatchBounds bounds{};
    bounds.min_x = patch.origin_x;
    bounds.min_z = patch.origin_z;
    bounds.max_x = patch.origin_x + static_cast<std::int32_t>(kAlp1TerrainPatchWidth) - 1;
    bounds.max_z = patch.origin_z + static_cast<std::int32_t>(kAlp1TerrainPatchHeight) - 1;
    return bounds;
}

bool alp1_world_inside_terrain_patch(const MissionMovementStartState& world,
                                     const Alp1TerrainPatch& patch) {
    const Alp1TerrainPatchBounds bounds = alp1_terrain_patch_bounds(patch);
    return world.x >= bounds.min_x && world.x <= bounds.max_x && world.z >= bounds.min_z &&
           world.z <= bounds.max_z;
}

}  // namespace am3d::exe
