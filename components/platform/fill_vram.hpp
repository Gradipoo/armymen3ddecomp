// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "display_fill.hpp"
#include <cstdint>
#include <vector>

namespace am3d::platform {

// 16-bit guest VRAM, including each pixel's mask or texture transparency bit.
class FillVram final : public exe::DisplayFillGpu {
public:
    static constexpr unsigned width = 1024;
    static constexpr unsigned height = 512;
    // jalr at 0x80086fcc. gpu_store writes this word to 0x1f801814.
    static constexpr std::uint32_t next_gpu_word = 0x08000002u;
    FillVram();
    void draw_sync(int mode) override;
    void draw_prim(const exe::FillPacket& packet) override;
    std::uint16_t pixel(unsigned x, unsigned y) const;
    std::uint32_t argb(unsigned x, unsigned y) const;
    void write_pixel(unsigned x, unsigned y, std::uint16_t rgb555);
    // Little-endian 16-bit 1024 by 512 BGR555, the compare_vram.py layout.
    bool write_bgr555(const char* path) const;

private:
    std::vector<std::uint16_t> pixels_;
};

}
