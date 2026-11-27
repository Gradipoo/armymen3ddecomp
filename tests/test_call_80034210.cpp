// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_80034210.hpp"

int main() {
    const am3d::exe::Call80034210Prefix match =
        am3d::exe::call_80034210(0x11u, 0x3b640u, 0x1f29fu, 0x20u, "greensarge1", 0x14u);
    if (match.actor != 0x11u || match.world_x != 0x3b640u || match.world_z != 0x1f29fu ||
        match.third != 0x20u || match.sixth != 0x14u || match.name_compare != 0) {
        return 1;
    }
    const am3d::exe::Call80034210Prefix other =
        am3d::exe::call_80034210(0x11u, 0x3b640u, 0x1f29fu, 0x20u, "jeep", 0x14u);
    if (other.world_x != 0x3b640u || other.world_z != 0x1f29fu || other.name_compare == 0) {
        return 1;
    }
    return 0;
}
