// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_80018724.hpp"
int main() {
    am3d::exe::Call80018724Words words{0x18u, 0x1cu, 0x20u, 0, 0, 0, 0x15u};
    std::uint16_t half = 0x10;
    am3d::exe::call_80018724(half, 0x3, words);
    if (half != 0xdu) return 1;
    if (words.at_6c != 0x18u || words.at_70 != 0x1cu || words.at_74 != 0x20u) return 2;
    if (words.at_80 != 0x1u) return 3;
    half = 1;
    words.at_6c = 9;
    words.at_70 = 8;
    words.at_74 = 7;
    words.at_80 = 6;
    am3d::exe::call_80018724(half, 2, words);
    if (half != 0xffffu) return 4;
    if (words.at_6c != 9 || words.at_70 != 8 || words.at_74 != 7 || words.at_80 != 6) return 5;
    half = 0x20;
    words.at_80 = 0;
    am3d::exe::call_80018724(half, 0x14, words);
    if (half != 0xcu) return 6;
    if (words.at_80 != 0xffffffecu) return 7;
    return 0;
}
