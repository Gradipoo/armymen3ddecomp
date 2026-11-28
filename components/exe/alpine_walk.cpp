// SPDX-License-Identifier: GPL-3.0-or-later
#include "alpine_walk_state.hpp"

#include "call_8008c23c.hpp"
#include "call_8008d44c.hpp"

namespace am3d::exe {
namespace {

std::uint32_t pack(std::int16_t low, std::int16_t high) {
    return std::uint32_t(std::uint16_t(low)) | (std::uint32_t(std::uint16_t(high)) << 16);
}

}

void step_alpine_forward(AlpineWalkState& state) {
    if (state.frames == nullptr || state.count < 2 || state.index < 0 || state.index >= state.count) {
        return;
    }
    if (state.word_at_4 == 0 && state.index >= state.count - 1) {
        return;
    }
    const Play80011da0 play = call_80011da0(state.frames, state.count, state.index, state.time,
                                            state.budget, state.word_at_4, state.byte_at_e,
                                            state.byte_at_f);
    state.index = play.index;
    state.time = play.time;
    const Call8008d44cResult rot = call_8008d44c(0, 0, state.heading);
    const std::uint32_t matrix[5] = {
        pack(rot.m00, rot.m01), pack(rot.m02, rot.m10), pack(rot.m11, rot.m12),
        pack(rot.m20, rot.m21), pack(rot.m22, 0),
    };
    const Call8008c23cResult applied = call_8008c23c(
        matrix, pack(static_cast<std::int16_t>(play.x), static_cast<std::int16_t>(play.y)),
        pack(static_cast<std::int16_t>(play.z), 0));
    state.position = call_8004a0d8(state.position.x, state.position.z, state.position.third,
                                   applied.x, applied.y, applied.z, 0);
}

}
