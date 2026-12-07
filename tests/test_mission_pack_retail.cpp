// SPDX-License-Identifier: GPL-3.0-or-later
#include "mission_pack.hpp"

#include <cstdint>
#include <filesystem>

namespace {

constexpr int kSkipNoDisc = 77;

std::filesystem::path resolve_disc_root() {
    if (std::filesystem::is_directory("build/disc"))
        return "build/disc";
    if (std::filesystem::is_directory("disc"))
        return "disc";
    return {};
}

}  // namespace

int main() {
    const auto root = resolve_disc_root();
    if (root.empty() || !std::filesystem::is_regular_file(root / "DATA" / "ALP1.MAP"))
        return kSkipNoDisc;
    const auto pack = am3d::exe::load_mission_pack_from_disc_root(root, "ALP", 1);
    if (!pack.map_present || pack.map_bytes != 262164u)
        return 1;
    if (!pack.tms_present || pack.tms_bytes != 296992u || !pack.tms_header_ok ||
        pack.tms_name_slots != 64u)
        return 2;
    return 0;
}
