// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_80076164.hpp"

namespace am3d::exe {
namespace {

constexpr std::uint32_t kBase = 0x800e15b0u;

}

void call_80076164(std::uint32_t (*load_word)(std::uint32_t address),
                   void (*store_word)(std::uint32_t address, std::uint32_t value),
                   void (*store_byte)(std::uint32_t address, std::uint8_t value),
                   void (*set_def_disp_env)(std::uint32_t env, std::uint32_t x, std::uint32_t y,
                                            std::uint32_t w, std::uint32_t h),
                   void (*put_disp_env)(std::uint32_t env),
                   void (*set_def_draw_env)(std::uint32_t env, std::uint32_t x, std::uint32_t y,
                                            std::uint32_t w, std::uint32_t h),
                   void (*put_draw_env)(std::uint32_t env)) {
    const std::uint32_t current = load_word(kBase + 0x0cu);
    store_word(kBase + 0x08u, current);
    std::uint32_t next = load_word(current);
    store_word(kBase + 0x0cu, next);
    if (next == 0u) {
        next = load_word(kBase + 0x04u);
        store_word(kBase + 0x0cu, next);
    }

    const std::uint32_t width = load_word(kBase + 0x10u);
    const std::uint32_t height = load_word(kBase + 0x14u);
    set_def_disp_env(kBase + 0x2cu, load_word(current + 4u), load_word(current + 8u), width, height);
    store_byte(kBase + 0x3du, load_word(kBase + 0x18u) == 3u ? 1u : 0u);
    put_disp_env(kBase + 0x2cu);

    const std::uint32_t clip_x = load_word(kBase + 0x1cu);
    const std::uint32_t clip_right = load_word(kBase + 0x20u);
    const std::uint32_t buffer = load_word(kBase + 0x0cu);
    const std::uint32_t clip_y = load_word(kBase + 0x24u);
    const std::uint32_t clip_bottom = load_word(kBase + 0x28u);
    set_def_draw_env(kBase + 0x40u, load_word(buffer + 4u) + clip_x, load_word(buffer + 8u) + clip_y,
                     clip_right - clip_x, clip_bottom - clip_y);
    put_draw_env(kBase + 0x40u);
}

}
