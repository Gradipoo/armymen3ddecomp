// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_80044220.hpp"

namespace am3d::exe {
namespace {

std::int32_t arith_shr(std::int32_t value, unsigned bits) {
    const std::uint32_t bits_u = static_cast<std::uint32_t>(value);
    std::uint32_t shifted = bits_u >> bits;
    if ((bits_u & 0x80000000u) != 0u) {
        shifted |= 0xffffffffu << (32u - bits);
    }
    return static_cast<std::int32_t>(shifted);
}

std::int32_t mullo(std::int32_t left, std::int32_t right) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(
        static_cast<std::int64_t>(left) * static_cast<std::int64_t>(right)));
}

}

void call_80044220(Heading80044220& state) {
    if (state.skipped) {
        return;
    }
    std::int32_t clamped = static_cast<std::int32_t>((static_cast<std::int64_t>(state.input) * 0x180) / 256);
    if (clamped < -128) {
        clamped = -128;
    } else if (clamped > 127) {
        clamped = 127;
    }

    std::int32_t rate = state.rate_cleared ? 0 : -4 * clamped;
    std::int32_t limit = 3 * (clamped < 0 ? -clamped : clamped);
    if ((state.word_28c & 0x100) != 0) {
        limit *= 2;
        rate <<= 3;
    } else if ((state.word_28c & 0x10) != 0) {
        rate /= 4;
        limit /= 4;
    } else if (state.word_21c != 0) {
        rate /= 4;
        limit /= 2;
    } else if (state.limit_halved) {
        limit /= 2;
    }

    if (rate == 0) {
        state.turn = 0;
    } else {
        state.turn += arith_shr(mullo(rate, state.scale), 9);
    }
    if (state.turn > limit) {
        state.turn = limit;
    } else if (state.turn < -limit) {
        state.turn = -limit;
    }

    const std::uint32_t added = static_cast<std::uint32_t>(mullo(state.turn, state.scale)) >> 8;
    const std::uint32_t sum =
        static_cast<std::uint32_t>(static_cast<std::uint16_t>(state.heading)) + added;
    state.heading = static_cast<std::int16_t>(sum & 0xfff);
}

}
