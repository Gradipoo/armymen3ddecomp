// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_80011da0.hpp"

namespace {

const am3d::exe::AnimFrame80011da0 kWalk[] = {
    {-56, 54, 0, 66},
    {14, 294, 0, 66},
    {0, 297, 0, 99},
    {3, 408, 0, 99},
};

int fail(const am3d::exe::Play80011da0& play, int index, int time, unsigned x, unsigned y) {
    if (play.index != index || play.time != time || play.x != x || play.y != y || play.z != 0) {
        return 1;
    }
    return 0;
}

}

int main() {
    // Up, budget 0x32. First call stays on frame 0 at time 50.
    // The stored vector was -43, 40, 0.
    am3d::exe::Play80011da0 play =
        am3d::exe::call_80011da0(kWalk, 10, 0, 0, 0x32);
    if (fail(play, 0, 50, 0xffd5u, 40u)) {
        return 1;
    }
    // Same budget. Frame 0 finishes and frame 1 reaches time 34.
    // The stored vector was -7, 164, 0.
    play = am3d::exe::call_80011da0(kWalk, 10, play.index, play.time, 0x32);
    if (fail(play, 1, 34, 0xfff9u, 164u)) {
        return 2;
    }
    // Next call. The stored vector was 6, 195, 0.
    play = am3d::exe::call_80011da0(kWalk, 10, play.index, play.time, 0x32);
    if (fail(play, 2, 18, 6u, 195u)) {
        return 3;
    }
    return 0;
}
