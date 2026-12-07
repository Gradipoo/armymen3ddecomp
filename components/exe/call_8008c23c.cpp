// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_8008c23c.hpp"

namespace am3d::exe {
namespace {

std::int16_t low_half(std::uint32_t word) {
    return static_cast<std::int16_t>(word);
}

std::int16_t high_half(std::uint32_t word) {
    return static_cast<std::int16_t>(word >> 16);
}

std::int16_t dot_shift(std::int16_t a, std::int16_t b, std::int16_t c, std::int16_t d, std::int16_t e,
                       std::int16_t f) {
    const std::int32_t sum = static_cast<std::int32_t>(a) * b + static_cast<std::int32_t>(c) * d +
                             static_cast<std::int32_t>(e) * f;
    return static_cast<std::int16_t>(sum >> 12);
}

}

Call8008c23cResult call_8008c23c(const std::uint32_t matrix[5], std::uint32_t vxvy,
                                 std::uint32_t vzpad) {
    const std::int16_t vx = low_half(vxvy);
    const std::int16_t vy = high_half(vxvy);
    const std::int16_t vz = low_half(vzpad);
    const std::int16_t r11 = low_half(matrix[0]);
    const std::int16_t r12 = high_half(matrix[0]);
    const std::int16_t r13 = low_half(matrix[1]);
    const std::int16_t r21 = high_half(matrix[1]);
    const std::int16_t r22 = low_half(matrix[2]);
    const std::int16_t r23 = high_half(matrix[2]);
    const std::int16_t r31 = low_half(matrix[3]);
    const std::int16_t r32 = high_half(matrix[3]);
    const std::int16_t r33 = low_half(matrix[4]);
    Call8008c23cResult out;
    out.x = dot_shift(r11, vx, r12, vy, r13, vz);
    out.y = dot_shift(r21, vx, r22, vy, r23, vz);
    out.z = dot_shift(r31, vx, r32, vy, r33, vz);
    return out;
}

}
