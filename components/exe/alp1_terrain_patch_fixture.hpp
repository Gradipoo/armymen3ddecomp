// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "alp1_terrain_patch.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace am3d::exe {

// Synthetic MAP bytes large enough for the cited patch anchor.
inline std::vector<std::uint8_t> alp1_terrain_patch_fixture_map() {
    constexpr std::size_t kMapSize =
        static_cast<std::size_t>(kAlp1TerrainPatchSpanStart) +
        static_cast<std::size_t>(kAlp1TerrainPatchInSpanOffset) +
        kAlp1TerrainPatchSampleBytes;
    std::vector<std::uint8_t> map(kMapSize, 0u);
    for (std::size_t i = 0u; i < kAlp1TerrainPatchWidth * kAlp1TerrainPatchHeight; ++i) {
        const std::int16_t value = static_cast<std::int16_t>(static_cast<std::int16_t>(i) * 3);
        const std::size_t off =
            static_cast<std::size_t>(kAlp1TerrainPatchSpanStart) +
            static_cast<std::size_t>(kAlp1TerrainPatchInSpanOffset) + i * 2u;
        map[off] = static_cast<std::uint8_t>(value & 0xffu);
        map[off + 1u] = static_cast<std::uint8_t>((value >> 8) & 0xffu);
    }
    return map;
}

// Minimal GLB table: one span start then a zero terminator dword.
inline std::array<std::uint8_t, 8u> alp1_terrain_patch_fixture_glb() {
    std::array<std::uint8_t, 8u> glb{};
    glb[0] = static_cast<std::uint8_t>(kAlp1TerrainPatchSpanStart & 0xffu);
    glb[1] = static_cast<std::uint8_t>((kAlp1TerrainPatchSpanStart >> 8) & 0xffu);
    glb[2] = static_cast<std::uint8_t>((kAlp1TerrainPatchSpanStart >> 16) & 0xffu);
    glb[3] = static_cast<std::uint8_t>((kAlp1TerrainPatchSpanStart >> 24) & 0xffu);
    return glb;
}

}  // namespace am3d::exe