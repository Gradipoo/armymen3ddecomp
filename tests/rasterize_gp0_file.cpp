// SPDX-License-Identifier: GPL-3.0-or-later
#include "gp0_raster.hpp"
#ifdef AM3D_RASTERIZE_SDL2
#include "sdl_platform.hpp"
#endif

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <string>
#include <vector>

namespace {

using am3d::platform::FillVram;
using am3d::platform::GpuControlWrite;

std::vector<std::uint32_t> load_words(const char *path) {
    std::FILE *file = std::fopen(path, "rb");
    if (!file) return {};
    std::fseek(file, 0, SEEK_END);
    const long bytes = std::ftell(file);
    std::fseek(file, 0, SEEK_SET);
    if (bytes < 0 || bytes % 4 != 0) {
        std::fclose(file);
        return {};
    }
    std::vector<std::uint32_t> words(static_cast<std::size_t>(bytes) / 4);
    const bool ok = words.empty() ||
        std::fread(words.data(), 4, words.size(), file) == words.size();
    std::fclose(file);
    if (!ok) return {};
    return words;
}

std::vector<GpuControlWrite> load_controls(const char *path) {
    std::vector<GpuControlWrite> controls;
    if (!path) return controls;
    std::FILE *file = std::fopen(path, "r");
    if (!file) return controls;
    char line[128];
    while (std::fgets(line, sizeof line, file)) {
        unsigned long offset = 0;
        unsigned long word = 0;
        if (std::sscanf(line, "%lu 0x%lx", &offset, &word) == 2 ||
            std::sscanf(line, "%lu %lu", &offset, &word) == 2) {
            controls.push_back({static_cast<std::size_t>(offset), static_cast<std::uint32_t>(word)});
        }
    }
    std::fclose(file);
    return controls;
}

bool write_vram(const FillVram& vram, const char *path) {
    std::FILE *file = std::fopen(path, "wb");
    if (!file) return false;
    unsigned char row[FillVram::width * 2];
    bool written = true;
    for (unsigned y = 0; y < FillVram::height && written; ++y) {
        for (unsigned x = 0; x < FillVram::width; ++x) {
            const std::uint16_t pixel = vram.pixel(x, y);
            row[x * 2] = static_cast<unsigned char>(pixel);
            row[x * 2 + 1] = static_cast<unsigned char>(pixel >> 8);
        }
        written = std::fwrite(row, 1, sizeof row, file) == sizeof row;
    }
    return std::fclose(file) == 0 && written;
}

bool save_frame(const FillVram& vram, const am3d::platform::GpuDisplay& view, const char *path) {
#ifdef AM3D_RASTERIZE_SDL2
    if (!view.enabled || view.rgb24 || view.interlaced || view.width == 0 || view.height == 0) {
        std::fputs("no enabled 15-bit progressive display in the captured stream\n", stderr);
        return false;
    }
    try {
        am3d::platform::SdlPlatform window("Army Men 3D GPU replay", 640, 480, true);
        window.present(vram, view.x, view.y, view.width, view.height);
        window.save_frame(path);
        return true;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "could not save SDL2 frame: %s\n", error.what());
        return false;
    }
#else
    (void)vram;
    (void)view;
    (void)path;
    std::fputs("frame presentation requires AM3D_WITH_SDL2\n", stderr);
    return false;
#endif
}

}

bool load_vram(FillVram& vram, const char *path) {
    std::FILE *file = std::fopen(path, "rb");
    if (!file) return false;
    unsigned char row[FillVram::width * 2];
    bool ok = true;
    for (unsigned y = 0; y < FillVram::height && ok; ++y) {
        ok = std::fread(row, 1, sizeof row, file) == sizeof row;
        for (unsigned x = 0; x < FillVram::width && ok; ++x) {
            const std::uint16_t pixel =
                static_cast<std::uint16_t>(row[x * 2] | (row[x * 2 + 1] << 8));
            vram.write_pixel(x, y, pixel);
        }
    }
    std::fclose(file);
    return ok;
}

int main(int argc, char **argv) {
    if (argc < 3 || argc > 6) {
        std::fputs("usage: am3d_rasterize_gp0 GP0.bin OUT.vram [GP1.txt [START.vram [FRAME.bmp]]]\n",
                   stderr);
        return 2;
    }
    const auto words = load_words(argv[1]);
    if (words.empty()) {
        std::fputs("could not read GP0 words\n", stderr);
        return 2;
    }
    const auto controls = load_controls(argc > 3 ? argv[3] : nullptr);
    FillVram vram;
    if (argc > 4 && !load_vram(vram, argv[4])) {
        std::fputs("could not read start VRAM\n", stderr);
        return 2;
    }
    const auto stats = am3d::platform::rasterize_gp0_stream(vram, words, controls);
    std::fprintf(stderr, "gp0 fills=%zu uploads=%zu copies=%zu env=%zu polygons=%zu lines=%zu "
                 "rectangles=%zu skipped=%zu leftover=%zu\n",
                 stats.fills, stats.uploads, stats.copies, stats.env, stats.polygons, stats.lines,
                 stats.rectangles, stats.skipped, stats.leftover);
    const auto& view = stats.display;
    std::fprintf(stderr, "gp1 display x=%u y=%u width=%u height=%u enabled=%d rgb24=%d interlaced=%d\n",
                 view.x, view.y, view.width, view.height, view.enabled, view.rgb24, view.interlaced);
    if (!write_vram(vram, argv[2])) {
        std::fputs("could not write VRAM\n", stderr);
        return 2;
    }
    if (stats.leftover != 0) return 1;
    return argc == 6 && !save_frame(vram, view, argv[5]) ? 2 : 0;
}
