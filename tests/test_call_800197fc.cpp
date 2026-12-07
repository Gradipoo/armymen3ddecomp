// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_800197fc.hpp"

int main() {
    // Watch hit 4 stored at 0x80019814. The previous copy left 0x3b640.
    // a0 was still the x delta, 0xffffffd5. Arithmetic shift by 2 is -11.
    const am3d::exe::Call800197fcResult hit = am3d::exe::call_800197fc(
        0x3b640u, 0x2029fu, 0x100u, 0x3b615u, 0x2029fu, 0x100u);
    if (hit.at_64 != 0x3b635u || hit.at_68 != 0x2029fu || hit.at_6c != 0x100u) {
        return 1;
    }
    const am3d::exe::Call800197fcResult other =
        am3d::exe::call_800197fc(100u, 100u, 100u, 107u, 96u, 95u);
    if (other.at_64 != 101u || other.at_68 != 99u || other.at_6c != 98u) {
        return 2;
    }
    return 0;
}
