// SPDX-License-Identifier: GPL-3.0-or-later
// Development driver. The native game does not link this file.
#include "call_80019074.hpp"
#include "call_80030ba4.hpp"
#include "call_8008c29c.hpp"
#include "call_80030dac.hpp"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace {

std::uint32_t parse_word(const char* text) {
    return static_cast<std::uint32_t>(std::strtoul(text, nullptr, 0));
}

}

int main(int argc, char** argv) {
    if (argc != 8) {
        return 2;
    }
    std::uint32_t x = parse_word(argv[2]);
    std::uint32_t y = parse_word(argv[3]);
    std::uint32_t z = parse_word(argv[4]);
    const std::uint32_t a1 = parse_word(argv[5]);
    const std::uint32_t a2 = parse_word(argv[6]);
    const std::uint32_t a3 = parse_word(argv[7]);
    std::uint32_t v0 = 0;
    if (std::strcmp(argv[1], "80030dac") == 0) {
        am3d::exe::call_80030dac(x, y, z, a1, a2, a3);
    } else if (std::strcmp(argv[1], "80030ba4") == 0) {
        v0 = am3d::exe::call_80030ba4(x, y, z, a1, a2, a3);
    } else if (std::strcmp(argv[1], "80019074") == 0) {
        const auto applied = am3d::exe::call_80019074(
            x, y, z,
            static_cast<std::int16_t>(a1),
            static_cast<std::int16_t>(a2),
            static_cast<std::int16_t>(a3));
        x = applied.at_64;
        y = applied.at_68;
        z = applied.at_6c;
        v0 = applied.x_delta;
    } else if (std::strcmp(argv[1], "8008c29c") == 0) {
        std::uint32_t matrix[8] = {};
        const std::uint32_t vec[3] = {a1, a2, a3};
        std::uint32_t* returned = am3d::exe::call_8008c29c(matrix, vec);
        x = matrix[5];
        y = matrix[6];
        z = matrix[7];
        v0 = returned == matrix ? 0x1000u : 0u;
    } else {
        return 2;
    }
    std::printf("%08x %08x %08x %08x\n", x, y, z, v0);
    return 0;
}
