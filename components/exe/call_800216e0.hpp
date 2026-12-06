// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

constexpr std::uint32_t kSubmitScene = 0x800a8468u;
constexpr std::uint32_t kSubmitMode = 0x8009f820u;

struct GuestMem800216e0 {
    std::uint32_t (*lw)(std::uint32_t address);
    void (*sw)(std::uint32_t address, std::uint32_t value);
};

// Mode-4 OFY path inside FUN_800216e0. First SetGeomOffset a1 is 0xd2, or
// 0x5a when the mode word is 4. Second a1 is the side-record Y, minus 0x78
// when mode is 4. See docs/research/re/call-800216e0-split-ofy.md.
std::uint32_t geom_ofy_primary_80021874(std::uint32_t mode);
std::uint32_t geom_ofy_secondary_80021cf0(std::uint32_t mode, std::uint32_t record_y);

// FUN_800216e0. Returns without submit when the scene word at +0xc0 is
// set or the model pointer at object+0+0x1c is 0. Identity submit calls
// set_geom_offset(0x80, primary OFY). Overlay submit uses secondary OFY.
void call_800216e0(std::uint32_t object, std::uint32_t side,
                   const GuestMem800216e0& mem,
                   void (*set_geom_offset)(std::uint32_t ofx, std::uint32_t ofy));

}
