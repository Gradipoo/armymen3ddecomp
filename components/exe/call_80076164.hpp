// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

// Swaps the buffer pointer at 0x800e15b0+0xc. A zero next pointer is replaced
// from +4. Then SetDefDispEnv, PutDispEnv, SetDefDrawEnv, and PutDrawEnv.
// See docs/research/re/function-batch-tier2.md.
void call_80076164(std::uint32_t (*load_word)(std::uint32_t address),
                   void (*store_word)(std::uint32_t address, std::uint32_t value),
                   void (*store_byte)(std::uint32_t address, std::uint8_t value),
                   void (*set_def_disp_env)(std::uint32_t env, std::uint32_t x, std::uint32_t y,
                                            std::uint32_t w, std::uint32_t h),
                   void (*put_disp_env)(std::uint32_t env),
                   void (*set_def_draw_env)(std::uint32_t env, std::uint32_t x, std::uint32_t y,
                                            std::uint32_t w, std::uint32_t h),
                   void (*put_draw_env)(std::uint32_t env));

}
