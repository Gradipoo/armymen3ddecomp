// SPDX-License-Identifier: GPL-3.0-or-later
#include "mission_pack.hpp"

#include <cstdint>
#include <cstring>
#include <fstream>
#include <filesystem>

int main() {
    char name[16];
    if (!am3d::exe::mission_pack_name(name, sizeof name, "ALP", 1, ".tms") ||
        std::strcmp(name, "ALP1.tms") != 0)
        return 1;
    if (!am3d::exe::mission_pack_name(name, sizeof name, "ALP", 1, ".map") ||
        std::strcmp(name, "ALP1.map") != 0)
        return 2;
    if (!am3d::exe::mission_pack_name(name, sizeof name, "ALP", 1, ".scn") ||
        std::strcmp(name, "ALP1.scn") != 0)
        return 3;

    const auto scratch = std::filesystem::temp_directory_path() / "am3d-mission-pack";
    std::filesystem::remove_all(scratch);
    std::filesystem::create_directories(scratch / "DATA");
    {
        std::ofstream map(scratch / "DATA" / "ALP1.MAP", std::ios::binary);
        const char bytes[4] = {1, 0, 0, 0};
        map.write(bytes, 4);
    }
    {
        std::ofstream tms(scratch / "DATA" / "ALP1.TMS", std::ios::binary);
        const std::uint8_t header[] = {
            2, 0, 0, 0,
            'A', 'B', '.', 'T', 'I', 'M', 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
            'C', 'D', '.', 'T', 'I', 'M', 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        };
        tms.write(reinterpret_cast<const char*>(header), sizeof header);
    }
    const auto pack = am3d::exe::load_mission_pack_from_disc_root(scratch, "ALP", 1);
    std::filesystem::remove_all(scratch);
    if (!pack.map_present || pack.map_bytes != 4u)
        return 4;
    if (!pack.tms_present || !pack.tms_header_ok || pack.tms_name_slots != 2u)
        return 5;
    if (!pack.files[5].present || std::strcmp(pack.files[5].name, "ALP1.map") != 0)
        return 6;
    return 0;
}
