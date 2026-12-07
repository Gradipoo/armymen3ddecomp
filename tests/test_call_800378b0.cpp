// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_800378b0.hpp"
int main() {
    if (am3d::exe::call_800378b0(0x1000u) != 0x10a0u) return 1;
    if (am3d::exe::call_800378b0(0xfffffff0u) != 0x90u) return 2;
    return 0;
}
