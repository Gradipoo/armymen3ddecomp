// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_80033954.hpp"

namespace am3d::exe {

std::int32_t call_80033954(std::uint32_t record,
                           std::uint32_t (*load_word)(std::uint32_t address)) {
    const std::uint32_t inner = load_word(record + 28u);
    const std::uint32_t word = load_word(inner + 24u);
    return static_cast<std::int32_t>(word) >> 10;
}

}
