// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>
#include <filesystem>

namespace am3d::exe {

// 0x8004c2fc through 0x8004c308. The first coordinate is shifted left 5
// and then increased by 0x200. The second is shifted left 5 and subtracted
// from 0x3fdff.
inline std::int32_t scn_world_x(std::int32_t raw) {
    return (raw << 5) + 0x200;
}

inline std::int32_t scn_world_z(std::int32_t raw) {
    return 0x3fdff - (raw << 5);
}

struct ScnPlayer {
    bool ok = false;
    char name[16]{};
    std::int32_t world_x = 0;
    std::int32_t world_z = 0;
    unsigned cell_x = 0;
    unsigned cell_y = 0;
};

// The owner file's first group count is the word at 0x60. GreenSarge1 is
// the record at 0x64. Bit 15 set and the low 15 bits equal to 5 select the
// player names greensarge, greensarge1, tansarge, and tansarge1.
ScnPlayer read_scn_player(const std::uint8_t* bytes, std::size_t size);
ScnPlayer load_alp1_scn_player(const std::filesystem::path& disc_root);

}  // namespace am3d::exe
