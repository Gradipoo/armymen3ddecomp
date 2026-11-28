// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_80033968.hpp"

namespace am3d::exe {

std::uint32_t call_80033968(std::uint32_t record,
                            std::uint32_t (*load_word)(std::uint32_t address)) {
    const std::uint32_t inner = load_word(record + 28u);
    const std::uint32_t word = load_word(inner + 28u);
    const auto shifted = static_cast<std::uint32_t>(static_cast<std::int32_t>(word) >> 10);
    return 255u - shifted;
}

}
