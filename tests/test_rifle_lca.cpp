// SPDX-License-Identifier: GPL-3.0-or-later
#include "alpine_walk_state.hpp"
#include "call_80011da0.hpp"
#include "rifle_lca.hpp"

#include <cstdint>
#include <fstream>
#include <vector>

namespace {

void put_u32(std::vector<std::uint8_t>& b, std::size_t at, std::uint32_t v) {
    b[at] = static_cast<std::uint8_t>(v);
    b[at + 1] = static_cast<std::uint8_t>(v >> 8);
    b[at + 2] = static_cast<std::uint8_t>(v >> 16);
    b[at + 3] = static_cast<std::uint8_t>(v >> 24);
}

bool load(const char* path, std::vector<std::uint8_t>& out) {
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        return false;
    }
    in.seekg(0, std::ios::end);
    const auto n = in.tellg();
    if (n <= 0) {
        return false;
    }
    in.seekg(0);
    out.resize(static_cast<std::size_t>(n));
    in.read(reinterpret_cast<char*>(out.data()), n);
    return bool(in);
}

std::int16_t as_s16(std::uint16_t v) {
    return static_cast<std::int16_t>(v);
}

}

int main() {
    std::vector<std::uint8_t> payload(348, 0);
    payload[0] = '3';
    payload[1] = 'M';
    payload[2] = 'D';
    payload[3] = 'L';
    put_u32(payload, 20, 24);
    payload[36] = 2;
    payload[37] = 3;
    payload[228] = 1;
    payload[328] = 1;
    payload[330] = 2;
    payload[332] = 0xe4;
    payload[333] = 0xff;
    payload[334] = 0x1b;

    std::vector<am3d::exe::AnimFrame80011da0> frames;
    std::int32_t count = 0;
    if (!am3d::exe::read_lca_clip(payload.data(), payload.size(), 1, 0x20, frames, count)) {
        return 1;
    }
    if (count != 3 || frames.size() != 2 || frames[0].duration != 66 || frames[1].duration != 99) {
        return 2;
    }
    if (frames[0].x != -56 || frames[0].y != 54 || frames[0].z != 0) {
        return 3;
    }

    std::vector<std::uint8_t> file;
    const char* paths[] = {"disc/DATA/ALP1.MDL", "build/disc/DATA/ALP1.MDL"};
    bool opened = false;
    for (const char* path : paths) {
        if (load(path, file)) {
            opened = true;
            break;
        }
    }
    if (!opened) {
        return 0;
    }
    if (!am3d::exe::read_rifle_walk_clip(file.data(), file.size(), frames, count)) {
        return 4;
    }
    if (count != 10 || frames.size() != 9) {
        return 5;
    }
    if (frames[0].duration != 66 || frames[1].duration != 66 || frames[2].duration != 99) {
        return 6;
    }
    if (frames[0].x != -56 || frames[0].y != 54 || frames[4].y != 213 || frames[8].x != 36 ||
        frames[8].y != 156) {
        return 7;
    }
    std::int32_t index = 0;
    std::int32_t time = 0;
    const std::int16_t expect[][3] = {
        {-43, 40, 0}, {-7, 164, 0}, {6, 195, 0}, {0, 149, 0}, {0, 170, 0}, {1, 206, 0},
    };
    for (int step = 0; step < 6; ++step) {
        const auto play = am3d::exe::call_80011da0(frames.data(), count, index, time, 0x32);
        index = play.index;
        time = play.time;
        if (as_s16(play.x) != expect[step][0] || as_s16(play.y) != expect[step][1] ||
            as_s16(play.z) != expect[step][2]) {
            return 8;
        }
    }
    am3d::exe::AlpineWalkState walk;
    walk.frames = frames.data();
    walk.count = count;
    walk.position.x = 0x3b640;
    walk.position.z = 0x1f29f;
    am3d::exe::step_alpine_forward(walk);
    if (walk.position.x != 0x3b640 - 43u || walk.position.z != 0x1f29f + 40u) {
        return 9;
    }
    am3d::exe::step_alpine_forward(walk);
    am3d::exe::step_alpine_forward(walk);
    if (walk.position.x != 0x3b640 - 43u - 7u + 6u || walk.position.z != 0x1f29f + 40u + 164u + 195u) {
        return 10;
    }
    am3d::exe::LcaCursor cursor;
    if (!am3d::exe::read_rifle_walk_clip(file.data(), file.size(), frames, count, &cursor) ||
        cursor.mode != 1 || cursor.at_e != 7 || cursor.at_f != 2) {
        return 11;
    }
    walk.frames = frames.data();
    walk.count = count;
    walk.index = 7;
    walk.time = 89;
    walk.word_at_4 = 1;
    walk.byte_at_e = 7;
    walk.byte_at_f = 2;
    am3d::exe::step_alpine_forward(walk);
    if (walk.index != 2 || walk.time != 40) {
        return 12;
    }
    return 0;
}
