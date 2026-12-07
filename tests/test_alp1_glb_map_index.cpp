// SPDX-License-Identifier: GPL-3.0-or-later
#include "alp1_glb_map_index.hpp"
#include "alp1_terrain_patch_fixture.hpp"

#include <array>
#include <cstdint>

int main() {
    const auto map = am3d::exe::alp1_terrain_patch_fixture_map();
    const auto glb = am3d::exe::alp1_terrain_patch_fixture_glb();
    const auto parsed = am3d::exe::parse_alp1_glb_map_spans(
        glb.data(), glb.size(), static_cast<std::uint32_t>(map.size()));
    if (!parsed.ok || parsed.spans.size() != 1u || parsed.spans[0].offset != 0x186cu ||
        parsed.spans[0].size != map.size() - 0x186cu) {
        return 1;
    }
    constexpr std::array<std::uint8_t, 24u> measured{
        0x00, 0x0e, 0x00, 0x00, 0x0c, 0x10, 0x00, 0x00, 0x20, 0x12, 0x00, 0x00,
        0x4c, 0x14, 0x00, 0x00, 0x78, 0x16, 0x00, 0x00, 0x6c, 0x18, 0x00, 0x00,
    };
    const auto owner = am3d::exe::parse_alp1_glb_map_spans(measured.data(), measured.size(),
                                                         262164u);
    if (!owner.ok || owner.spans.size() != 6u || owner.spans[5].offset != 0x186cu ||
        owner.spans[5].size != 262164u - 0x186cu) {
        return 2;
    }
    return 0;
}