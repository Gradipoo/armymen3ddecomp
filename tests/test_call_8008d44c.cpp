// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_8008d44c.hpp"

namespace {

bool same(const am3d::exe::Call8008d44cResult& m, const int expect[9]) {
    const int got[9] = {m.m00, m.m01, m.m02, m.m10, m.m11, m.m12, m.m20, m.m21, m.m22};
    for (int i = 0; i < 9; ++i) {
        if (got[i] != expect[i]) {
            return false;
        }
    }
    return true;
}

}

int main() {
    const int identity[9] = {4096, 0, 0, 0, 4096, 0, 0, 0, 4096};
    if (!same(am3d::exe::call_8008d44c(0, 0, 0), identity)) {
        return 1;
    }
    const int rx[9] = {4096, 0, 0, 0, 0, -4096, 0, 4096, 0};
    if (!same(am3d::exe::call_8008d44c(0x400, 0, 0), rx)) {
        return 2;
    }
    const int ry[9] = {0, 0, 4096, 0, 4096, 0, -4096, 0, 0};
    if (!same(am3d::exe::call_8008d44c(0, 0x400, 0), ry)) {
        return 3;
    }
    const int rz[9] = {0, -4096, 0, 4096, 0, 0, 0, 0, 4096};
    if (!same(am3d::exe::call_8008d44c(0, 0, 0x400), rz)) {
        return 4;
    }
    const int mixed[9] = {3711, -738, 1567, 1649, 2625, -2675, -521, 3055, 2675};
    if (!same(am3d::exe::call_8008d44c(0x200, 0x100, 0x080), mixed)) {
        return 5;
    }
    const int yaw_neg[9] = {4096, 6, 0, -6, 4096, 0, 0, 0, 4096};
    if (!same(am3d::exe::call_8008d44c(0, 0, -1), yaw_neg)) {
        return 6;
    }
    const int pitch_neg[9] = {0, 0, -4096, 0, 4096, 0, 4096, 0, 0};
    if (!same(am3d::exe::call_8008d44c(0, -0x400, 0), pitch_neg)) {
        return 7;
    }
    // (50 << 16) / 66 and (16 << 16) / 66, from an Up step.
    if (am3d::exe::call_80011fe8(0x320000, 0x42) != 0xc1f0) {
        return 8;
    }
    if (am3d::exe::call_80011fe8(0x100000, 0x42) != 0x3e0f) {
        return 9;
    }
    return 0;
}
