// SPDX-License-Identifier: GPL-3.0-or-later
#include "mission_pack.hpp"

#include "disc_data_file_read.hpp"

#include <cstdio>
#include <cstring>

namespace am3d::exe {
namespace {

constexpr std::size_t kTmsHeaderCap = 4u + 256u * 16u;

char upper_ascii(char ch) {
    if (ch >= 'a' && ch <= 'z')
        return static_cast<char>(ch - 'a' + 'A');
    return ch;
}

std::uint32_t read_le32(const std::uint8_t* data) {
    return static_cast<std::uint32_t>(data[0]) |
           (static_cast<std::uint32_t>(data[1]) << 8u) |
           (static_cast<std::uint32_t>(data[2]) << 16u) |
           (static_cast<std::uint32_t>(data[3]) << 24u);
}

}  // namespace

bool mission_pack_name(char* out, std::size_t cap, const char* stem, int index,
                       const char* suffix) {
    if (out == nullptr || stem == nullptr || suffix == nullptr || suffix[0] != '.' || cap < 8u)
        return false;
    const int wrote = std::snprintf(out, cap, "%s%d.xxx", stem, index);
    if (wrote < 0 || static_cast<std::size_t>(wrote) >= cap)
        return false;
    // 0x80063700 walks back to '.' (0x2e), '\\' (0x5c), or ':' (0x3a).
    std::size_t at = static_cast<std::size_t>(wrote);
    if (at > 0u) {
        std::size_t cursor = at - 1u;
        for (;;) {
            const char ch = out[cursor];
            if (ch == '.' || ch == '\\' || ch == ':') {
                at = cursor;
                break;
            }
            if (cursor == 0u)
                break;
            cursor -= 1u;
        }
    }
    const std::size_t suffix_len = std::strlen(suffix);
    if (at + suffix_len + 1u > cap)
        return false;
    std::memcpy(out + at, suffix, suffix_len + 1u);
    return true;
}

MissionPackResult load_mission_pack_from_disc_root(const std::filesystem::path& disc_root,
                                                   const char* stem, int index) {
    MissionPackResult result{};
    for (std::size_t i = 0; i < kMissionPackSuffixCount; ++i) {
        char retail[16];
        if (!mission_pack_name(retail, sizeof retail, stem, index, kMissionPackSuffixes[i]))
            continue;
        std::memcpy(result.files[i].name, retail, sizeof retail);
        char directory[16];
        for (std::size_t n = 0; n < sizeof directory; ++n) {
            directory[n] = upper_ascii(retail[n]);
            if (retail[n] == 0)
                break;
        }
        const auto path = disc_root / "DATA" / directory;
        std::error_code error;
        if (!std::filesystem::is_regular_file(path, error))
            continue;
        const auto bytes = std::filesystem::file_size(path, error);
        if (error || bytes > 0xffffffffu)
            continue;
        result.files[i].present = true;
        result.files[i].bytes = static_cast<std::uint32_t>(bytes);
        if (std::strcmp(kMissionPackSuffixes[i], ".map") == 0) {
            result.map_present = true;
            result.map_bytes = result.files[i].bytes;
        }
        if (std::strcmp(kMissionPackSuffixes[i], ".tms") == 0) {
            result.tms_present = true;
            result.tms_bytes = result.files[i].bytes;
            std::uint8_t header[kTmsHeaderCap];
            const auto read = am3d::platform::read_disc_data_file(path, sizeof header, header);
            if (read.ok && read.bytes_read >= 4u) {
                const std::uint32_t slots = read_le32(header);
                if (slots <= 256u && read.bytes_read >= 4u + static_cast<std::size_t>(slots) * 16u) {
                    result.tms_name_slots = slots;
                    result.tms_header_ok = true;
                }
            }
        }
    }
    return result;
}

}  // namespace am3d::exe
