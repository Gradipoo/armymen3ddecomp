// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_80048398.hpp"

#include <cstdint>
#include <fstream>
#include <vector>

namespace {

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

std::int16_t half_at(const std::uint8_t* p) {
    return static_cast<std::int16_t>(p[0] | (p[1] << 8));
}

}

int main() {
    if (am3d::exe::call_80048398_duration(1, 0x20) != 66) {
        return 1;
    }
    if (am3d::exe::call_80048398_duration(-2, 1) != -1) {
        return 1;
    }
    if (am3d::exe::call_80048398_duration(2, 0x20) != 99) {
        return 2;
    }
    if (am3d::exe::call_80048398_displacement(-28, 1) != -56 ||
        am3d::exe::call_80048398_displacement(27, 1) != 54) {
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
    const std::uint8_t seq[] = {
        1, 0, 1, 0, 2, 0, 2, 0, 2, 0, 2, 0, 2, 0, 2, 0, 2, 0, 0xe4, 0xff, 0x1b, 0,
    };
    auto at = file.end();
    for (auto i = file.begin(); i + sizeof seq <= file.end(); ++i) {
        if (std::equal(seq, seq + sizeof seq, i)) {
            at = i;
            break;
        }
    }
    if (at == file.end()) {
        return 4;
    }
    if (am3d::exe::call_80048398_duration(half_at(&*at), 0x20) != 66 ||
        am3d::exe::call_80048398_duration(half_at(&*at + 4), 0x20) != 99) {
        return 5;
    }
    if (am3d::exe::call_80048398_displacement(half_at(&*at + 18), 1) != -56 ||
        am3d::exe::call_80048398_displacement(half_at(&*at + 20), 1) != 54) {
        return 6;
    }
    return 0;
}
