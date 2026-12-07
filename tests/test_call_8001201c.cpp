// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_8001201c.hpp"

int main() {
    // Up, VSync 13. half -56, quotient 0xc1f0, cleared destination.
    // The store at 0x80012030 wrote 0xffffffd5.
    if (am3d::exe::call_8001201c(-56, 0xc1f0, 0) != 0xffd5u) {
        return 1;
    }
    // The next step. half -56, quotient 0x3e0f, store wrote 0xfffffff2.
    if (am3d::exe::call_8001201c(-56, 0x3e0f, 0) != 0xfff2u) {
        return 2;
    }
    return 0;
}
