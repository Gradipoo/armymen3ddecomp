// SPDX-License-Identifier: GPL-3.0-or-later
#include "alp1_scn.hpp"

#include <cstring>
#include <fstream>
#include <vector>

namespace am3d::exe {
namespace {

bool same_name(const char* got, std::size_t length, const char* want) {
    const std::size_t want_len = std::strlen(want);
    if (length != want_len)
        return false;
    for (std::size_t i = 0; i < length; ++i) {
        char a = got[i];
        char b = want[i];
        if (a >= 'A' && a <= 'Z')
            a = static_cast<char>(a - 'A' + 'a');
        if (b >= 'A' && b <= 'Z')
            b = static_cast<char>(b - 'A' + 'a');
        if (a != b)
            return false;
    }
    return true;
}

bool player_name(const char* got, std::size_t length) {
    return same_name(got, length, "greensarge") || same_name(got, length, "greensarge1") ||
           same_name(got, length, "tansarge") || same_name(got, length, "tansarge1");
}

std::uint32_t read_le32(const std::uint8_t* data) {
    return static_cast<std::uint32_t>(data[0]) | (static_cast<std::uint32_t>(data[1]) << 8) |
           (static_cast<std::uint32_t>(data[2]) << 16) | (static_cast<std::uint32_t>(data[3]) << 24);
}

}  // namespace

ScnPlayer read_scn_player(const std::uint8_t* bytes, std::size_t size) {
    ScnPlayer player{};
    constexpr std::size_t kCountAt = 0x60;
    if (bytes == nullptr || size < kCountAt + 4u)
        return player;
    const unsigned count = read_le32(bytes + kCountAt);
    if (count == 0u || count > 32u)
        return player;
    std::size_t at = kCountAt + 4u;
    for (unsigned i = 0; i < count; ++i) {
        if (at + 16u > size)
            return player;
        const std::uint32_t selector = read_le32(bytes + at);
        const std::int32_t raw_x = static_cast<std::int32_t>(read_le32(bytes + at + 4u));
        const std::int32_t raw_z = static_cast<std::int32_t>(read_le32(bytes + at + 8u));
        const unsigned stored_len = bytes[at + 15u];
        at += 16u;
        if (at + stored_len > size)
            return player;
        unsigned name_len = stored_len;
        if (name_len > 0u && bytes[at + name_len - 1u] == 0)
            --name_len;
        const bool player_record =
            (selector & 0x8000u) != 0u && (selector & 0x7fffu) == 5u &&
            player_name(reinterpret_cast<const char*>(bytes + at), name_len);
        if (player_record && !player.ok) {
            const std::size_t copy = name_len < sizeof player.name ? name_len : sizeof player.name - 1u;
            std::memcpy(player.name, bytes + at, copy);
            player.world_x = scn_world_x(raw_x);
            player.world_z = scn_world_z(raw_z);
            if (player.world_x >= 0)
                player.cell_x = static_cast<unsigned>(player.world_x) >> 10;
            if (player.world_z >= 0)
                player.cell_y = static_cast<unsigned>(player.world_z) >> 10;
            player.ok = true;
        }
        at += (stored_len + 3u) & ~3u;
    }
    return player;
}

ScnPlayer load_alp1_scn_player(const std::filesystem::path& disc_root) {
    std::ifstream in(disc_root / "DATA" / "ALP1.SCN", std::ios::binary);
    if (!in)
        return {};
    std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(in)),
                                    std::istreambuf_iterator<char>());
    return read_scn_player(bytes.data(), bytes.size());
}

}  // namespace am3d::exe
