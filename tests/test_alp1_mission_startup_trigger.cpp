// SPDX-License-Identifier: GPL-3.0-or-later
#include "alp1_mission_startup_trigger.hpp"
#include "alp1_mission_startup_trigger_fixture.hpp"

#include <filesystem>

int main() {
    const auto fixture = am3d::exe::alp1_mission_startup_trigger_fixture_txt();
    if (!am3d::exe::alp1_txt_has_startup_trigger(
            reinterpret_cast<const std::uint8_t*>(fixture.data()), fixture.size())) {
        return 1;
    }
    constexpr std::array<char, 8u> no_trigger{'/', '/', 'A', 'l', 'p', '\n', 0, 0};
    if (am3d::exe::alp1_txt_has_startup_trigger(
            reinterpret_cast<const std::uint8_t*>(no_trigger.data()), no_trigger.size())) {
        return 2;
    }
    if (std::filesystem::is_regular_file("disc/DATA/ALP1.TXT") &&
        !am3d::exe::load_alp1_startup_trigger_from_disc_root("disc")) {
        return 3;
    }
    return 0;
}