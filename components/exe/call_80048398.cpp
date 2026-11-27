// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_80048398.hpp"

namespace am3d::exe {

std::int32_t call_80048398_duration(std::int32_t old_duration, std::int32_t scale) {
    return ((old_duration + 1) * 33 * scale) / 32;
}

std::int16_t call_80048398_displacement(std::int16_t raw, std::int32_t old_duration) {
    return static_cast<std::int16_t>(static_cast<std::int32_t>(raw) * (old_duration + 1));
}

}
