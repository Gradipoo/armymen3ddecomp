// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_8008d44c.hpp"

namespace am3d::exe {
namespace {

#include "sin_4096.inc"

std::int16_t sine(std::int16_t angle) {
    return kSin4096[static_cast<std::uint16_t>(angle) & 0xfff];
}

std::int16_t cosine(std::int16_t angle) {
    return kSin4096[(static_cast<std::uint16_t>(angle) + 1024) & 0xfff];
}

std::int32_t product(std::int32_t left, std::int32_t right) {
    return (left * right) >> 12;
}

std::int16_t low(std::int32_t value) {
    return static_cast<std::int16_t>(value);
}

}

Call8008d44cResult call_8008d44c(std::int16_t vx, std::int16_t vy, std::int16_t vz) {
    const std::int32_t sx = sine(vx);
    const std::int32_t cx = cosine(vx);
    const std::int32_t sy = sine(vy);
    const std::int32_t cy = cosine(vy);
    const std::int32_t sz = sine(vz);
    const std::int32_t cz = cosine(vz);
    const std::int32_t sy_cx = product(sy, cx);
    const std::int32_t sz_cx = product(sz, cx);
    const std::int32_t cz_cx = product(cz, cx);
    const std::int32_t sy_sx = product(sy, sx);
    const std::int32_t sz_sx = product(sz, sx);
    const std::int32_t cz_sx = product(cz, sx);
    Call8008d44cResult out;
    out.m00 = low(product(cy, cz));
    out.m01 = low(-product(cy, sz));
    out.m02 = low(sy);
    out.m10 = low(product(sy_sx, cz) + sz_cx);
    out.m11 = low(cz_cx - product(sy_sx, sz));
    out.m12 = low(-product(cy, sx));
    out.m20 = low(sz_sx - product(sy_cx, cz));
    out.m21 = low(cz_sx + product(sy_cx, sz));
    out.m22 = low(product(cy, cx));
    return out;
}

std::int32_t call_80011fe8(std::int32_t shifted_step, std::int32_t duration) {
    return shifted_step / duration;
}

}
