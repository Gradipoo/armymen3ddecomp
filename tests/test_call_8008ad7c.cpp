// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_8008ad7c.hpp"

#include <cstdint>

int main() {
    if (am3d::exe::call_8008ad7c(0) != 4096) {
        return 1;
    }
    if (am3d::exe::call_8008ad7c(0x100) != 3784) {
        return 2;
    }
    if (am3d::exe::call_8008ad7c(0x200) != 2896) {
        return 3;
    }
    if (am3d::exe::call_8008ad7c(0x400) != 0) {
        return 4;
    }
    if (am3d::exe::call_8008ad7c(0x600) != -2896) {
        return 5;
    }
    if (am3d::exe::call_8008ad7c(0x800) != -4096) {
        return 6;
    }
    if (am3d::exe::call_8008ad7c(0x900) != -3784) {
        return 7;
    }
    if (am3d::exe::call_8008ad7c(0xc00) != 0) {
        return 8;
    }
    if (am3d::exe::call_8008ad7c(0xe00) != 2896) {
        return 9;
    }
    if (am3d::exe::call_8008ad7c(0xfff) != 4096) {
        return 10;
    }
    if (am3d::exe::call_8008ad7c(1) != 4096) {
        return 11;
    }
    if (am3d::exe::call_8008ad7c(0x3ff) != 6) {
        return 12;
    }
    if (am3d::exe::call_8008ad7c(0x401) != -6) {
        return 13;
    }
    if (am3d::exe::call_8008ad7c(0x801) != -4096) {
        return 14;
    }
    if (am3d::exe::call_8008ad7c(0xc01) != 6) {
        return 15;
    }
    if (am3d::exe::call_8008ad7c(-0x100) != 3784) {
        return 16;
    }
    if (am3d::exe::call_8008ad7c(0x1100) != 3784) {
        return 17;
    }
    if (am3d::exe::call_8008ad7c(-0x1100) != 3784) {
        return 18;
    }
    if (am3d::exe::call_8008ad7c(static_cast<std::int32_t>(0x80000000u)) != 4096) {
        return 19;
    }
    if (am3d::exe::call_8008ad7c(0x7fffffff) != 4096) {
        return 20;
    }
    return 0;
}
