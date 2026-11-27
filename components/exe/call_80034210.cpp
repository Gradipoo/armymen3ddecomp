// SPDX-License-Identifier: GPL-3.0-or-later
#include "call_80034210.hpp"

#include <cstring>

namespace am3d::exe {

Call80034210Prefix call_80034210(std::uint32_t actor, std::uint32_t world_x, std::uint32_t world_z,
                                 std::uint32_t third, const char* name, std::uint32_t sixth) {
    Call80034210Prefix kept;
    kept.actor = actor;
    kept.world_x = world_x;
    kept.world_z = world_z;
    kept.third = third;
    kept.sixth = sixth;
    kept.name_compare = 1;
    if (name != nullptr) {
        kept.name_compare = std::strcmp(name, "greensarge1");
    }
    // gap: the branch on the compare is unknown. The greensarge choice is not traced.
    return kept;
}

}
