// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_800216e0.hpp"

namespace am3d::exe {

std::uint32_t geom_ofy_primary_80021874(std::uint32_t mode) {
    return mode == 4u ? 0x5au : 0xd2u;
}

std::uint32_t geom_ofy_secondary_80021cf0(std::uint32_t mode, std::uint32_t record_y) {
    return mode == 4u ? record_y - 0x78u : record_y;
}

void call_800216e0(std::uint32_t object, std::uint32_t side,
                   const GuestMem800216e0& mem,
                   void (*set_geom_offset)(std::uint32_t ofx, std::uint32_t ofy)) {
    (void)side;
    const std::uint32_t scene = mem.lw(kSubmitScene);
    if (mem.lw(scene + 0xc0u) != 0u) {
        return;
    }
    const std::uint32_t model = mem.lw(mem.lw(object) + 0x1cu);
    if (model == 0u) {
        return;
    }
    const std::uint32_t overlay = mem.lw(model + 0x1b8u);
    const std::uint32_t mode = mem.lw(kSubmitMode);
    if (set_geom_offset == nullptr) {
        return;
    }
    if (overlay == 0u) {
        set_geom_offset(0x80u, geom_ofy_primary_80021874(mode));
        return;
    }
    const std::uint32_t record_y = mem.lw(overlay);
    set_geom_offset(0x80u, geom_ofy_secondary_80021cf0(mode, record_y));
}

}
