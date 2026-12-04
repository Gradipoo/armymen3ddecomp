// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "fill_vram.hpp"
#include "gpu_control_write.hpp"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace am3d::platform {

struct GpuDisplay {
    unsigned x = 0, y = 0;
    unsigned width = 0, height = 0;
    bool enabled = false;
    bool rgb24 = false;
    bool interlaced = false;
};

struct Gp0RasterStats {
    std::size_t fills = 0;
    std::size_t uploads = 0;
    std::size_t copies = 0;
    std::size_t env = 0;
    std::size_t polygons = 0;
    std::size_t lines = 0;
    std::size_t rectangles = 0;
    std::size_t skipped = 0;
    std::size_t leftover = 0;
    GpuDisplay display;
};

Gp0RasterStats rasterize_gp0_stream(FillVram& vram, const std::uint32_t* words,
                                    std::size_t count,
                                    const std::vector<GpuControlWrite>& controls = {});

inline Gp0RasterStats rasterize_gp0_stream(FillVram& vram, const std::vector<std::uint32_t>& words,
                                           const std::vector<GpuControlWrite>& controls = {}) {
    return rasterize_gp0_stream(vram, words.data(), words.size(), controls);
}

}
