// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_8008031c.hpp"

namespace am3d::exe {

std::int32_t call_8008031c(std::uint32_t format, std::uint32_t first, std::uint32_t second,
                           std::uint32_t third,
                           std::int32_t (*prnt)(std::int32_t channel, std::uint32_t format,
                                                std::uint32_t* args)) {
    std::uint32_t args[3] = {first, second, third};
    return prnt(1, format, args);
}

}
