// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_80093aa4.hpp"

namespace am3d::exe {

std::uint32_t call_80093aa4(
    std::uint32_t first, std::uint32_t second,
    std::uint32_t (*spu_set_any_voice)(std::uint32_t first, std::uint32_t second,
                                       std::uint32_t mode, std::uint32_t flag)) {
    return spu_set_any_voice(first, second, 0xccu, 0xcdu);
}

}
