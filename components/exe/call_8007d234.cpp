// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_8007d234.hpp"

namespace am3d::exe {

int call_8007d234() {
    return 0;
}

std::uint32_t call_80023d54(std::uint32_t earlier, std::uint32_t later) {
    const std::uint32_t difference = later - earlier;
    if (difference < 0x65u) {
        return difference;
    }
    return 0x64u;
}

}
