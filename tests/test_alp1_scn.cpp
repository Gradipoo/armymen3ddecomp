// SPDX-License-Identifier: GPL-3.0-or-later
#include "alp1_scn.hpp"
#include "alp1_map_span.hpp"

#include <algorithm>
#include <cstdint>
#include <cstring>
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
    am3d::exe::ActorPlace placed{};
    am3d::exe::actor_place(placed, 0x3b640, 0x1f29f, 0);
    if (placed.x != 0x3b640 || placed.z != 0x1f29f || placed.third != 0)
        return 6;
    if (std::strcmp(am3d::exe::actor_model_name("greensarge1"), "greensarge") != 0)
        return 11;
    if (std::strcmp(am3d::exe::actor_model_name("tansarge"), "tansarge") != 0)
        return 7;
    std::vector<std::uint32_t> cells(256u * 256u, 0);
    cells[1] = 0x1fe0u;
    if (am3d::exe::map_ground_height(cells.data(), 1023, 0) != 0x1fe0)
        return 8;
    if (am3d::exe::map_ground_height(cells.data(), -1, 0) != 0)
        return 9;
    std::fill(cells.begin(), cells.end(), 0);
    cells[0] = 0x1000u;
    cells[1] = 0x800u;
    cells[256] = 0x1fe0u | 8u;
    cells[257] = 0x400u;
    if (am3d::exe::map_ground_height(cells.data(), 512, 512) != 0xa00)
        return 10;
    return 0;
}
