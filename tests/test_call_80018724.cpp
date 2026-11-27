// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_80018724.hpp"
int main() {
    std::uint16_t half = 0x10;
    am3d::exe::call_80018724(half, 0x3);
    if (half != 0xdu) return 1;
    half = 1;
    am3d::exe::call_80018724(half, 2);
    if (half != 0xffffu) return 2;
    return 0;
}
