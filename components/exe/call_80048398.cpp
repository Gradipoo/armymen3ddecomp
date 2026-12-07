// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_80048398.hpp"

namespace am3d::exe {

std::int32_t call_80048398_duration(std::int32_t old_duration, std::int32_t scale) {
    // sll 5, addu, mult by the scale, then sra 5. A negative product adds 31 first.
    std::int32_t value = old_duration + 1;
    value = (value << 5) + value;
    value *= scale;
    if (value < 0) {
        value += 31;
    }
    return value >> 5;
}

std::int16_t call_80048398_displacement(std::int16_t raw, std::int32_t old_duration) {
    return static_cast<std::int16_t>(static_cast<std::int32_t>(raw) * (old_duration + 1));
}

}
