// SPDX-License-Identifier: GPL-3.0-or-later
#include "alp1_scn.hpp"
#include "alp1_map_span.hpp"

#include <cstdint>
#include <vector>

int main() {
    if (am3d::exe::scn_world_x(0x1da2) != 0x3b640)
        return 1;
    if (am3d::exe::scn_world_z(0x105b) != 0x1f29f)
        return 2;
    std::vector<std::uint8_t> file(0x90, 0);
    file[0x60] = 1;
    file[0x64] = 0x05;
    file[0x65] = 0x80;
    file[0x68] = 0xa2;
    file[0x69] = 0x1d;
    file[0x6c] = 0x5b;
    file[0x6d] = 0x10;
    file[0x73] = 12;
    const char* name = "GreenSarge1";
    for (int i = 0; name[i] != 0; ++i)
        file[0x74 + i] = static_cast<std::uint8_t>(name[i]);
    const auto player = am3d::exe::read_scn_player(file.data(), file.size());
    if (!player.ok || player.world_x != 0x3b640 || player.world_z != 0x1f29f)
        return 3;
    if (player.cell_x != 237u || player.cell_y != 124u)
        return 4;
    if (am3d::exe::map_body_offset(0x3b640, 0x1f29f) != 0x1f7b4)
        return 5;
    return 0;
}
