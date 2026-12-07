// SPDX-License-Identifier: GPL-3.0-or-later
#include "alp1_terrain_patch.hpp"
#include "alp1_terrain_patch_fixture.hpp"

int main() {
    const auto map = am3d::exe::alp1_terrain_patch_fixture_map();
    const auto parsed = am3d::exe::parse_alp1_terrain_patch_from_map(
        map.data(), map.size(), 42, 1244);
    if (!parsed.ok || parsed.patch.origin_x != 42 || parsed.patch.origin_z != 1244 ||
        parsed.patch.samples[0] != 0 || parsed.patch.samples[1] != 3 ||
        parsed.patch.samples[2] != 6) {
        return 1;
    }
    const auto short_map = map;
    if (am3d::exe::parse_alp1_terrain_patch_from_map(short_map.data(), 0x1000u, 0, 0).ok) {
        return 2;
    }
    return 0;
}