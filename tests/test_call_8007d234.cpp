// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_8007d234.hpp"

int main() {
    if (am3d::exe::call_8007d234() != 0) {
        return 1;
    }
    if (am3d::exe::call_80023d54(0, 0x21u) != 0x21u) {
        return 2;
    }
    if (am3d::exe::call_80023d54(0, 0x65u) != 0x64u) {
        return 3;
    }
    return 0;
}
