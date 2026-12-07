// SPDX-License-Identifier: GPL-3.0-or-later
#include "two_player_ini.hpp"

#include <filesystem>

namespace {

constexpr int kSkipNoDisc = 77;

}  // namespace

int main() {
    std::filesystem::path root;
    if (std::filesystem::is_regular_file("build/disc/MISSION.INI")) {
        root = "build/disc";
    } else if (std::filesystem::is_regular_file("disc/MISSION.INI")) {
        root = "disc";
    } else {
        return kSkipNoDisc;
    }
    const am3d::exe::TwoPlayerMapRecord result =
        am3d::exe::load_two_player_map_from_disc_root(root, 1u);
    if (!result.ok) {
        return 1;
    }
    if (result.id != "mul" || result.name != "Tanks a lot!") {
        return 2;
    }
    if (result.da_track != 11 || result.flag1_x != 93 || result.flag1_y != 199 ||
        result.flag2_x != 35 || result.flag2_y != 117) {
        return 3;
    }
    if (result.sarge_facing1 != -162 || result.sarge_facing2 != 180) {
        return 4;
    }
    return 0;
}
