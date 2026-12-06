// SPDX-License-Identifier: GPL-3.0-or-later
#include "two_player_ini.hpp"

#include <cctype>
#include <fstream>
#include <iterator>
#include <map>
#include <sstream>
#include <string>
#include <utility>

namespace am3d::exe {
namespace {

std::string trim(std::string s) {
    while (!s.empty() && std::isspace(static_cast<unsigned char>(s.front())) != 0) {
        s.erase(s.begin());
    }
    while (!s.empty() && std::isspace(static_cast<unsigned char>(s.back())) != 0) {
        s.pop_back();
    }
    return s;
}

std::int32_t parse_i32(const std::string& s, bool* ok) {
    if (s.empty()) {
        *ok = false;
        return 0;
    }
    std::size_t idx = 0u;
    try {
        const int value = std::stoi(s, &idx, 10);
        if (idx != s.size()) {
            *ok = false;
            return 0;
        }
        return value;
    } catch (...) {
        *ok = false;
        return 0;
    }
}

std::string map_key(std::uint32_t map_index, const char* field) {
    return "2Player_Map" + std::to_string(map_index) + "_" + field;
}

}  // namespace

TwoPlayerMapRecord parse_two_player_map_from_ini(TwoPlayerIniBytes bytes,
                                                 std::uint32_t map_index) {
    TwoPlayerMapRecord result{};
    if (bytes.data == nullptr || map_index == 0u) {
        return result;
    }
    std::map<std::string, std::string> keys;
    std::istringstream in(std::string(bytes.data, bytes.size));
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        line = trim(std::move(line));
        if (line.empty() || line.front() == ';') {
            continue;
        }
        const std::size_t eq = line.find('=');
        if (eq == std::string::npos) {
            continue;
        }
        const std::string key = trim(line.substr(0u, eq));
        const std::string value = trim(line.substr(eq + 1u));
        if (!key.empty()) {
            keys[key] = value;
        }
    }
    const auto id_it = keys.find("2Player_ID");
    if (id_it == keys.end() || id_it->second.empty()) {
        return result;
    }
    const auto name_it = keys.find(map_key(map_index, "Name"));
    if (name_it == keys.end() || name_it->second.empty()) {
        return result;
    }
    bool ok = true;
    auto need_i32 = [&](const char* field) {
        const auto it = keys.find(map_key(map_index, field));
        if (it == keys.end()) {
            ok = false;
            return 0;
        }
        return parse_i32(it->second, &ok);
    };
    result.id = id_it->second;
    result.name = name_it->second;
    result.da_track = need_i32("DATrack");
    result.sarge_facing1 = need_i32("SargeFacing1");
    result.sarge_facing2 = need_i32("SargeFacing2");
    result.fog_z = need_i32("FogZ");
    result.fog_shift = need_i32("FogShift");
    result.rifleman = need_i32("Rifleman");
    result.grenadier = need_i32("Grenadier");
    result.bazookaman = need_i32("Bazookaman");
    result.tank = need_i32("Tank");
    result.jeep = need_i32("Jeep");
    result.rect1_x = need_i32("Rect1_x");
    result.rect1_y = need_i32("Rect1_y");
    result.rect1_w = need_i32("Rect1_w");
    result.rect1_h = need_i32("Rect1_h");
    result.rect2_x = need_i32("Rect2_x");
    result.rect2_y = need_i32("Rect2_y");
    result.rect2_w = need_i32("Rect2_w");
    result.rect2_h = need_i32("Rect2_h");
    result.flag1_x = need_i32("Flag1_x");
    result.flag1_y = need_i32("Flag1_y");
    result.flag2_x = need_i32("Flag2_x");
    result.flag2_y = need_i32("Flag2_y");
    result.ok = ok;
    return result;
}

TwoPlayerMapRecord load_two_player_map_from_disc_root(
    const std::filesystem::path& disc_root, std::uint32_t map_index) {
    const std::filesystem::path path = disc_root / "MISSION.INI";
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        return {};
    }
    std::string body((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    return parse_two_player_map_from_ini({body.data(), body.size()}, map_index);
}

}  // namespace am3d::exe
