// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <array>
#include <cstddef>

namespace am3d::exe {

inline std::array<char, 64u> alp1_mission_startup_trigger_fixture_txt() {
    std::array<char, 64u> bytes{};
    constexpr char prefix[] = "//Alpine1\n//Win\n\tIF startup THEN\n\tORDER x\n";
    for (std::size_t i = 0u; prefix[i] != '\0'; ++i) {
        bytes[i] = prefix[i];
    }
    return bytes;
}

}  // namespace am3d::exe