// SPDX-License-Identifier: GPL-3.0-or-later
#include "gp0_raster.hpp"

namespace {

using namespace am3d::platform;

bool draws_vram_transfers() {
    FillVram vram;
    const std::uint32_t commands[] = {
        0x020000ff, 0, 0x00100010,
        0xa0000000, 0x00020018, 0x00020003, 0x12345678, 0x001f4321, 0x33332222,
        0x80000000, 0x00020018, 0x00030019, 0x00010003,
    };
    const auto stats = rasterize_gp0_stream(vram, commands, std::size(commands));
    return stats.fills == 1 && stats.uploads == 1 && stats.copies == 1 && stats.leftover == 0 &&
        vram.pixel(0, 0) == 31 && vram.pixel(16, 0) == 0 &&
        vram.pixel(24, 2) == 0x5678 && vram.pixel(25, 2) == 0x1234 &&
        vram.pixel(26, 2) == 0x4321 && vram.pixel(24, 3) == 0x001f &&
        vram.pixel(25, 3) == 0x5678 && vram.pixel(26, 3) == 0x1234 &&
        vram.pixel(27, 3) == 0x4321;
}

bool draws_flat_gouraud_and_polyline() {
    FillVram vram;
    const std::uint32_t commands[] = {
        0xe3000000, 0xe4008000 | 32, 0xe5001002,
        0x280000ff, 0x00000000, 0x00000004, 0x00040000, 0x00040004,
        0x300000ff, 0x00080008, 0x0000ff00, 0x00080010, 0x00ff0000, 0x00100008,
        0x4cff0000, 0x00140004, 0x00140008, 0x00180008, 0x50005000,
        0x6800ff00, 0x00140010,
    };
    const auto stats = rasterize_gp0_stream(vram, commands, std::size(commands));
    return stats.polygons == 2 && stats.lines == 1 && stats.rectangles == 1 && stats.env == 3 &&
        stats.leftover == 0 && stats.skipped == 0 && vram.pixel(2, 2) == 31 &&
        vram.pixel(5, 5) == 31 && vram.pixel(6, 6) == 0 && vram.pixel(10, 10) == 31 &&
        vram.pixel(12, 12) == (16 | (8 << 5) | (8 << 10)) &&
        vram.pixel(10, 24) == 0x7c00 && vram.pixel(18, 22) == 0x03e0;
}

bool shades_paletted_and_transparent_texels() {
    FillVram vram;
    vram.write_pixel(64, 0, 0x0021);
    vram.write_pixel(17, 40, 0x801f);
    vram.write_pixel(18, 40, 0x03e0);
    vram.write_pixel(9, 9, 0x0001);
    vram.write_pixel(11, 9, 0x7c00);
    const std::uint32_t commands[] = {
        0xe3000000, 0xe400fc3f, 0xe1000021,
        0x67000000, 0x00090009, (40u * 64 + 1) << 16, 0x00010003,
        0xe6000002, 0x6800ff00, 0x00090009,
    };
    const auto stats = rasterize_gp0_stream(vram, commands, std::size(commands));
    return stats.rectangles == 2 && stats.leftover == 0 && vram.pixel(9, 9) == 0x801f &&
        vram.pixel(10, 9) == 0x03e0 && vram.pixel(11, 9) == 0x7c00;
}

bool tracks_the_original_display() {
    FillVram vram;
    const std::vector<GpuControlWrite> controls {
        {0, 0x00000000}, {0, 0x0503c000}, {0, 0x06c67267},
        {0, 0x07040010}, {0, 0x08000002}, {0, 0x03000000},
    };
    const auto view = rasterize_gp0_stream(vram, nullptr, 0, controls).display;
    return view.x == 0 && view.y == 240 && view.width == 512 && view.height == 240 &&
        view.enabled && !view.rgb24 && !view.interlaced;
}

bool quantizes_texture_gradients_before_sampling() {
    FillVram vram;
    vram.write_pixel(64 + 61, 0, 0x1234);
    vram.write_pixel(64 + 62, 0, 0x5678);
    const std::uint32_t commands[] = {
        0xe3000000, 0xe400fc3f,
        0x25000000, 0x00000000, 63,
                    0x00310000, 0x01010000 | 95,
                    0x00300010, 48,
    };
    const auto stats = rasterize_gp0_stream(vram, commands, std::size(commands));
    // At (3, 11), the tied left vertices give different results after
    // quantizing the gradients. The second vertex anchors texel 62.
    return stats.polygons == 1 && stats.leftover == 0 && vram.pixel(3, 11) == 0x5678;
}

bool keeps_drawing_environment_across_calls() {
    FillVram full, split;
    const std::uint32_t commands[] = {
        0xe3000000, 0xe4008000 | 32, 0xe5001002,
        0x280000ff, 0x00000000, 0x00000004, 0x00040000, 0x00040004,
        0x6800ff00, 0x00140010,
    };
    rasterize_gp0_stream(full, commands, std::size(commands));
    Gp0RasterContext context;
    rasterize_gp0_stream(split, commands, 3, {}, &context);
    rasterize_gp0_stream(split, commands + 3, std::size(commands) - 3, {}, &context);
    return split.pixel(2, 2) == full.pixel(2, 2) && split.pixel(5, 5) == full.pixel(5, 5) &&
           split.pixel(18, 22) == full.pixel(18, 22);
}

bool consumes_only_controls_at_complete_packet_boundaries() {
    FillVram vram;
    Gp0RasterContext context;
    const std::vector<GpuControlWrite> controls{{0, 0x03000000}, {1, 0x0503c000}};
    const std::uint32_t fill[]{0x020000ff, 0, 0x00100010};
    const auto partial = rasterize_gp0_stream(vram, fill, 1, controls, &context);
    const auto complete = rasterize_gp0_stream(vram, fill, 3, {controls.back()}, &context);
    const auto control_only = rasterize_gp0_stream(vram, nullptr, 0, {{0, 0x05000000}}, &context);
    return partial.leftover == 1 && partial.controls_consumed == 1 && partial.display.enabled &&
           complete.leftover == 0 && complete.controls_consumed == 1 && complete.display.y == 240 &&
           control_only.controls_consumed == 1 && control_only.display.y == 0;
}

bool dithers_foreground_before_subtracting() {
    FillVram vram;
    vram.write_pixel(0, 0, 0x4210);
    const std::uint32_t commands[] = {
        0xe3000000, 0xe400fc3f, 0xe1000240,
        0x32000000, 0x00000000, 0, 0x00000004, 0, 0x00040000,
    };
    const auto stats = rasterize_gp0_stream(vram, commands, std::size(commands));
    // Dither at (0, 0) is negative. The foreground clamps to black first.
    return stats.polygons == 1 && stats.leftover == 0 && vram.pixel(0, 0) == 0x4210;
}

}

int main() {
    using namespace am3d::platform;
    if (!draws_vram_transfers()) return 1;
    if (!draws_flat_gouraud_and_polyline()) return 2;
    if (!shades_paletted_and_transparent_texels()) return 3;
    if (!tracks_the_original_display()) return 4;

    FillVram vram;
    const std::uint32_t truncated[] = {0x4c000000, 0, 0};
    if (rasterize_gp0_stream(vram, truncated, std::size(truncated)).leftover != 3) return 5;
    if (!quantizes_texture_gradients_before_sampling()) return 6;
    if (!dithers_foreground_before_subtracting()) return 7;
    if (!keeps_drawing_environment_across_calls()) return 8;
    if (!consumes_only_controls_at_complete_packet_boundaries()) return 9;
    return 0;
}
