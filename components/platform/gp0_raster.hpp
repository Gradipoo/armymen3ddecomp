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

// Mode-4 split is two 120-line halves. Slot 0 is the top half. Slot 1
// is the bottom half. Other slots leave the full display.
inline GpuDisplay local_slot_display(const GpuDisplay& view, unsigned slot) {
    GpuDisplay out = view;
    if (slot > 1u || view.height < 2u) {
        return out;
    }
    const unsigned half = view.height / 2u;
    if (slot == 1u) {
        out.y = (view.y + half) & 511u;
    }
    out.height = half;
    return out;
}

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
    std::size_t controls_consumed = 0;
    GpuDisplay display;
};

// Drawing and display registers that survive across stream slices.
struct Gp0RasterContext {
    int left = 0, top = 0, right = 0, bottom = 0;
    int offset_x = 0, offset_y = 0;
    std::uint32_t page = 0, texture_window = 0, mask = 0;
    unsigned display_x = 0, display_y = 0;
    std::uint32_t display_horizontal = 0xc00200u;
    std::uint32_t display_vertical = 0x40010u;
    std::uint32_t display_mode = 0;
    bool display_enabled = false;
};

Gp0RasterStats rasterize_gp0_stream(FillVram& vram, const std::uint32_t* words,
                                    std::size_t count,
                                    const std::vector<GpuControlWrite>& controls = {},
                                    Gp0RasterContext* context = nullptr);

inline Gp0RasterStats rasterize_gp0_stream(FillVram& vram, const std::vector<std::uint32_t>& words,
                                           const std::vector<GpuControlWrite>& controls = {},
                                           Gp0RasterContext* context = nullptr) {
    return rasterize_gp0_stream(vram, words.data(), words.size(), controls, context);
}

}
