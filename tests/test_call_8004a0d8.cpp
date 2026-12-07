// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_8004a0d8.hpp"

int main() {
    const am3d::exe::Call8004a0d8Result step =
        am3d::exe::call_8004a0d8(0x3b640u, 0x1f29fu, 0x871u, 4, -2, 1, 0);
    if (step.x != 0x3b644u || step.z != 0x1f29du || step.third != 0x872u) {
        return 1;
    }
    return 0;
}
