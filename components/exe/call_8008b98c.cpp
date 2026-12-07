// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_8008b98c.hpp"

#include "call_8008c1ec.hpp"

namespace am3d::exe {
namespace {

std::int16_t low_half(std::uint32_t word) {
    return static_cast<std::int16_t>(word);
}

std::int16_t high_half(std::uint32_t word) {
    return static_cast<std::int16_t>(word >> 16);
}

std::int32_t high_part(std::uint32_t value) {
    if (static_cast<std::int32_t>(value) >= 0) {
        return static_cast<std::int32_t>(value >> 15);
    }
    const std::uint32_t magnitude = 0u - value;
    const std::uint32_t shifted =
        static_cast<std::uint32_t>(static_cast<std::int32_t>(magnitude) >> 15);
    return static_cast<std::int32_t>(0u - shifted);
}

std::int32_t low_part(std::uint32_t value) {
    if (static_cast<std::int32_t>(value) >= 0) {
        return static_cast<std::int32_t>(value & 0x7fffu);
    }
    const std::uint32_t magnitude = 0u - value;
    return static_cast<std::int32_t>(0u - (magnitude & 0x7fffu));
}

std::int16_t ir_half(std::int32_t part) {
    return static_cast<std::int16_t>(part);
}

std::uint32_t pack_xy(std::int16_t x, std::int16_t y) {
    return static_cast<std::uint16_t>(x) |
           (static_cast<std::uint32_t>(static_cast<std::uint16_t>(y)) << 16);
}

std::int32_t unshifted(std::int16_t a, std::int16_t b, std::int16_t c, std::int16_t d, std::int16_t e,
                       std::int16_t f) {
    const std::int64_t sum = static_cast<std::int64_t>(a) * b + static_cast<std::int64_t>(c) * d +
                             static_cast<std::int64_t>(e) * f;
    return static_cast<std::int32_t>(sum);
}

std::int32_t combine(std::int32_t low_shifted, std::int32_t high_mac) {
    const std::uint32_t high = static_cast<std::uint32_t>(high_mac) << 3;
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(low_shifted) + high);
}

}

Call8008b98cResult call_8008b98c(const std::uint32_t matrix[5], std::uint32_t vx, std::uint32_t vy,
                                 std::uint32_t vz) {
    const std::int16_t hx = ir_half(high_part(vx));
    const std::int16_t hy = ir_half(high_part(vy));
    const std::int16_t hz = ir_half(high_part(vz));
    const std::int16_t lx = ir_half(low_part(vx));
    const std::int16_t ly = ir_half(low_part(vy));
    const std::int16_t lz = ir_half(low_part(vz));
    const Call8008c1ecResult low =
        call_8008c1ec(matrix, pack_xy(lx, ly), static_cast<std::uint32_t>(static_cast<std::uint16_t>(lz)));
    const std::int16_t r11 = low_half(matrix[0]);
    const std::int16_t r12 = high_half(matrix[0]);
    const std::int16_t r13 = low_half(matrix[1]);
    const std::int16_t r21 = high_half(matrix[1]);
    const std::int16_t r22 = low_half(matrix[2]);
    const std::int16_t r23 = high_half(matrix[2]);
    const std::int16_t r31 = low_half(matrix[3]);
    const std::int16_t r32 = high_half(matrix[3]);
    const std::int16_t r33 = low_half(matrix[4]);
    Call8008b98cResult out;
    out.x = combine(low.x, unshifted(r11, hx, r12, hy, r13, hz));
    out.y = combine(low.y, unshifted(r21, hx, r22, hy, r23, hz));
    out.z = combine(low.z, unshifted(r31, hx, r32, hy, r33, hz));
    return out;
}

}
