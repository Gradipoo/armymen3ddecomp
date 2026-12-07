// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>

namespace am3d::exe {

// One 2Player_MapN record from MISSION.INI. FUN_80022f1c formats these
// key names with sprintf. This decoder is not that function.
// See docs/research/re/mul1-two-player-map.md.
struct TwoPlayerMapRecord {
    bool ok = false;
    std::string id;
    std::string name;
    std::int32_t da_track = 0;
    std::int32_t sarge_facing1 = 0;
    std::int32_t sarge_facing2 = 0;
    std::int32_t fog_z = 0;
    std::int32_t fog_shift = 0;
    std::int32_t rifleman = 0;
    std::int32_t grenadier = 0;
    std::int32_t bazookaman = 0;
    std::int32_t tank = 0;
    std::int32_t jeep = 0;
    std::int32_t rect1_x = 0;
    std::int32_t rect1_y = 0;
    std::int32_t rect1_w = 0;
    std::int32_t rect1_h = 0;
    std::int32_t rect2_x = 0;
    std::int32_t rect2_y = 0;
    std::int32_t rect2_w = 0;
    std::int32_t rect2_h = 0;
    std::int32_t flag1_x = 0;
    std::int32_t flag1_y = 0;
    std::int32_t flag2_x = 0;
    std::int32_t flag2_y = 0;
};

struct TwoPlayerIniBytes {
    const char* data = nullptr;
    std::size_t size = 0u;
};

TwoPlayerMapRecord parse_two_player_map_from_ini(TwoPlayerIniBytes bytes,
                                                 std::uint32_t map_index);

TwoPlayerMapRecord load_two_player_map_from_disc_root(
    const std::filesystem::path& disc_root, std::uint32_t map_index);

}  // namespace am3d::exe
