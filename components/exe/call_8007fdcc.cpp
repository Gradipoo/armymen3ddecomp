// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_8007fdcc.hpp"

namespace am3d::exe {

std::int32_t call_8007fdcc(std::int32_t value) {
    if (value >= 0) {
        return value;
    }
    return static_cast<std::int32_t>(0u - static_cast<std::uint32_t>(value));
}

}
