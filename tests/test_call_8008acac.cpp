// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_8008acac.hpp"

#include <cstdint>

int main() {
    if (am3d::exe::call_8008acac(0) != 0) {
        return 1;
    }
    if (am3d::exe::call_8008acac(0x100) != 1567) {
        return 2;
    }
    if (am3d::exe::call_8008acac(0x200) != 2896) {
        return 3;
    }
    if (am3d::exe::call_8008acac(0x400) != 4096) {
        return 4;
    }
    if (am3d::exe::call_8008acac(0x600) != 2896) {
        return 5;
    }
    if (am3d::exe::call_8008acac(0x800) != 0) {
        return 6;
    }
    if (am3d::exe::call_8008acac(0x900) != -1567) {
        return 7;
    }
    if (am3d::exe::call_8008acac(0xc00) != -4096) {
        return 8;
    }
    if (am3d::exe::call_8008acac(0xe00) != -2896) {
        return 9;
    }
    if (am3d::exe::call_8008acac(0xfff) != -6) {
        return 10;
    }
    if (am3d::exe::call_8008acac(-0x100) != -1567) {
        return 11;
    }
    if (am3d::exe::call_8008acac(0x1100) != 1567) {
        return 12;
    }
    if (am3d::exe::call_8008acac(-0x1100) != -1567) {
        return 13;
    }
    if (am3d::exe::call_8008acac(static_cast<std::int32_t>(0x80000000u)) != 0) {
        return 14;
    }
    return 0;
}
