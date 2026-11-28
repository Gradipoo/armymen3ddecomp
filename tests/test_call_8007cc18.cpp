// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_8007cc18.hpp"

int main() {
    std::uint32_t counter = 9;
    if (am3d::exe::call_8007cc18(0, 0x32u, counter) != 0x14u || counter != 9) {
        return 1;
    }
    counter = 0;
    if (am3d::exe::call_8007cc18(0, 0, counter) != 0x11u || counter != 1) {
        return 2;
    }
    counter = 1;
    if (am3d::exe::call_8007cc18(0, 0x3cu, counter) != 0x11u || counter != 2) {
        return 3;
    }
    counter = 2;
    if (am3d::exe::call_8007cc18(0, 0, counter) != 0x10u || counter != 0) {
        return 4;
    }
    counter = 4;
    if (am3d::exe::call_8007cc18(1, 0x32u, counter) != 0 || counter != 4) {
        return 5;
    }
    am3d::exe::VsyncClock clock;
    if (am3d::exe::vsync_sample(clock, 3) != 0x32u) {
        return 6;
    }
    if (am3d::exe::vsync_sample(clock, 2) != 0x22u) {
        return 7;
    }
    if (am3d::exe::vsync_sample(clock, 2) != 0x21u || am3d::exe::vsync_sample(clock, 2) != 0x21u) {
        return 8;
    }
    return 0;
}
