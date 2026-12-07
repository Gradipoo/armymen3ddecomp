// SPDX-License-Identifier: GPL-3.0-or-later
#include "two_player_ini.hpp"

#include <string>

int main() {
    const std::string ini =
        "; Two player configuration\n"
        "2Player_ID = tst\n"
        "2Player_Map1_Name = Test Map\n"
        "2Player_Map1_DATrack = 11\n"
        "2Player_Map1_SargeFacing1 = -162\n"
        "2Player_Map1_SargeFacing2 = 180\n"
        "2Player_Map1_FogZ = 24576\n"
        "2Player_Map1_FogShift = 3\n"
        "2Player_Map1_Rifleman = 1\n"
        "2Player_Map1_Grenadier = 0\n"
        "2Player_Map1_Bazookaman = 2\n"
        "2Player_Map1_Tank = 0\n"
        "2Player_Map1_Jeep = 0\n"
        "2Player_Map1_Rect1_x = 70\n"
        "2Player_Map1_Rect1_y = 54\n"
        "2Player_Map1_Rect1_w = 30\n"
        "2Player_Map1_Rect1_h = 20\n"
        "2Player_Map1_Rect2_x = 28\n"
        "2Player_Map1_Rect2_y = 130\n"
        "2Player_Map1_Rect2_w = 30\n"
        "2Player_Map1_Rect2_h = 30\n"
        "2Player_Map1_Flag1_x = 10\n"
        "2Player_Map1_Flag1_y = 20\n"
        "2Player_Map1_Flag2_x = 30\n"
        "2Player_Map1_Flag2_y = 40\n"
        ";2Player_Map1_Name = ignored comment\n";
    const am3d::exe::TwoPlayerMapRecord result = am3d::exe::parse_two_player_map_from_ini(
        {ini.data(), ini.size()}, 1u);
    if (!result.ok) {
        return 1;
    }
    if (result.id != "tst" || result.name != "Test Map") {
        return 2;
    }
    if (result.da_track != 11 || result.sarge_facing1 != -162 || result.sarge_facing2 != 180) {
        return 3;
    }
    if (result.flag1_x != 10 || result.flag1_y != 20 || result.flag2_x != 30 ||
        result.flag2_y != 40) {
        return 4;
    }
    if (result.bazookaman != 2 || result.rect1_w != 30) {
        return 5;
    }
    const am3d::exe::TwoPlayerMapRecord missing = am3d::exe::parse_two_player_map_from_ini(
        {ini.data(), ini.size()}, 2u);
    if (missing.ok) {
        return 6;
    }
    return 0;
}
