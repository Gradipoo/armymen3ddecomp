// SPDX-License-Identifier: GPL-3.0-or-later
#include "alp1_mission_startup_trigger.hpp"

#include "disc_data_file_read.hpp"

#include <cstring>
#include <vector>

namespace am3d::exe {

namespace {

constexpr char kStartupNeedle[] = "IF startup THEN";

}  // namespace

bool alp1_txt_has_startup_trigger(const std::uint8_t* data, std::size_t size) {
    if (data == nullptr || size < sizeof(kStartupNeedle)) {
        return false;
    }
    for (std::size_t i = 0u; i + sizeof(kStartupNeedle) <= size; ++i) {
        if (std::memcmp(data + i, kStartupNeedle, sizeof(kStartupNeedle) - 1u) == 0) {
            return true;
        }
    }
    return false;
}

bool load_alp1_startup_trigger_from_disc_root(const std::filesystem::path& disc_root) {
    const std::filesystem::path path = disc_root / MissionSliceDeclaration::kTxtPath;
    std::vector<std::uint8_t> buffer(kAlp1TxtStartupScanBytes);
    const am3d::platform::DiscDataFileReadResult read = am3d::platform::read_disc_data_file(
        path, buffer.size(), buffer.data());
    if (!read.ok || read.bytes_read < sizeof(kStartupNeedle)) {
        return false;
    }
    return alp1_txt_has_startup_trigger(buffer.data(), read.bytes_read);
}

}  // namespace am3d::exe