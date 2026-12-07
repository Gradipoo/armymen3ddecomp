// SPDX-License-Identifier: GPL-3.0-or-later
#include "alp1_terrain_patch.hpp"
#include "alp1_pad_spawn.hpp"

#include <cstdlib>
#include <filesystem>

namespace {

bool have_owner_map() {
    const std::filesystem::path map = std::filesystem::path("disc") / "DATA/ALP1.MAP";
    return std::filesystem::is_regular_file(map) && std::filesystem::file_size(map) > 0u;
}

}  // namespace

int main() {
    if (!have_owner_map()) {
        return 77;
    }
    const std::filesystem::path root = "disc";
    const auto spawn = am3d::exe::load_alp1_pad_spawn_from_disc_root(root, 1u);
    if (!spawn.ok) {
        return 1;
    }
    const auto patch =
        am3d::exe::load_alp1_terrain_patch_from_disc_root(root, spawn.x, spawn.z);
    if (!patch.ok || patch.patch.origin_x != spawn.x - 8 ||
        patch.patch.origin_z != spawn.z - 8) {
        return 2;
    }
    return 0;
}