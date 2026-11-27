// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_8008c1ec.hpp"

namespace am3d::exe {
namespace {

std::int16_t low_half(std::uint32_t word) {
    return static_cast<std::int16_t>(word);
}

std::int16_t high_half(std::uint32_t word) {
    return static_cast<std::int16_t>(word >> 16);
}

std::int32_t dot_shift(std::int16_t a, std::int16_t b, std::int16_t c, std::int16_t d, std::int16_t e,
                       std::int16_t f) {
    const std::int32_t sum = static_cast<std::int32_t>(a) * b + static_cast<std::int32_t>(c) * d +
                             static_cast<std::int32_t>(e) * f;
    return sum >> 12;
}

}

Call8008c1ecResult call_8008c1ec(const std::uint32_t matrix[5], std::uint32_t vxvy,
                                 std::uint32_t vzpad) {
    const std::int16_t vx = low_half(vxvy);
    const std::int16_t vy = high_half(vxvy);
    const std::int16_t vz = low_half(vzpad);
    Call8008c1ecResult out;
    out.x = dot_shift(low_half(matrix[0]), vx, high_half(matrix[0]), vy, low_half(matrix[1]), vz);
    out.y = dot_shift(high_half(matrix[1]), vx, low_half(matrix[2]), vy, high_half(matrix[2]), vz);
    out.z = dot_shift(low_half(matrix[3]), vx, high_half(matrix[3]), vy, low_half(matrix[4]), vz);
    return out;
}

}
