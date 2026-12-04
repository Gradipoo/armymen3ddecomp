// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

namespace am3d::platform {

struct GpuControlWrite {
    std::size_t gp0_offset;
    std::uint32_t word;
};

}
