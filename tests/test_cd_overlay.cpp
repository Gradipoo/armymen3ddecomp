// SPDX-License-Identifier: GPL-3.0-or-later
#include "cd_track.hpp"

#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace {

constexpr uint32_t raw_size = 2352;
constexpr uint32_t user = 2048;
constexpr uint32_t data_off = 24;
constexpr uint32_t data_start = 1;

void put_both(uint8_t *bytes, uint32_t value) {
    bytes[0] = uint8_t(value);
    bytes[1] = uint8_t(value >> 8);
    bytes[2] = uint8_t(value >> 16);
    bytes[3] = uint8_t(value >> 24);
    bytes[4] = uint8_t(value >> 24);
    bytes[5] = uint8_t(value >> 16);
    bytes[6] = uint8_t(value >> 8);
    bytes[7] = uint8_t(value);
}

uint8_t dirent(uint8_t *rec, uint32_t lba, uint32_t size, uint8_t flags,
               const char *name, uint8_t name_len) {
    uint8_t length = uint8_t(33 + name_len);
    if ((length & 1u) != 0u) ++length;
    std::memset(rec, 0, length);
    rec[0] = length;
    put_both(rec + 2, lba);
    put_both(rec + 10, size);
    rec[25] = flags;
    rec[26] = 1;
    rec[32] = name_len;
    std::memcpy(rec + 33, name, name_len);
    return length;
}

bool write_iso(const std::filesystem::path &path) {
    constexpr uint32_t count = 22;
    std::vector<uint8_t> image((data_start + count) * raw_size, 0);
    const auto user_at = [&](uint32_t lba) {
        return image.data() + (data_start + lba) * raw_size + data_off;
    };
    uint8_t *pvd = user_at(16);
    pvd[0] = 1;
    std::memcpy(pvd + 1, "CD001", 5);
    pvd[6] = 1;
    dirent(pvd + 156, 18, user, 2, "\0", 1);

    uint8_t *root = user_at(18);
    uint8_t off = 0;
    off = uint8_t(off + dirent(root + off, 18, user, 2, "\0", 1));
    off = uint8_t(off + dirent(root + off, 18, user, 2, "\1", 1));
    dirent(root + off, 19, user, 2, "DATA", 4);

    uint8_t *data = user_at(19);
    off = 0;
    off = uint8_t(off + dirent(data + off, 19, user, 2, "\0", 1));
    off = uint8_t(off + dirent(data + off, 18, user, 2, "\1", 1));
    dirent(data + off, 20, 12, 0, "A.BIN;1", 7);

    std::memcpy(user_at(20), "disc-payload", 12);
    std::ofstream out(path, std::ios::binary);
    return bool(out.write(reinterpret_cast<char *>(image.data()),
                          static_cast<std::streamsize>(image.size())));
}

}  // namespace

int main() {
    using namespace am3d::recomp::detail;
    const auto iso = std::filesystem::path("cd-overlay-fixture.iso");
    const auto mods = std::filesystem::path("cd-overlay-mods");
    std::filesystem::create_directories(mods / "DATA");
    if (!write_iso(iso)) return 1;
    if (!mount_cd_track(iso, data_start, 22, {120250, 151, 34572})) return 2;
    set_cd_mods_dir(std::filesystem::path("missing-mods"));
    CdSector sector{};
    if (!read_cd_sector(20, sector) || std::memcmp(sector.data(), "disc-payload", 12) != 0) {
        return 3;
    }
    {
        std::ofstream file(mods / "DATA" / "A.BIN", std::ios::binary);
        file.write("mods-payload", 12);
        if (!file) return 4;
    }
    set_cd_mods_dir(mods);
    if (!read_cd_sector(20, sector) || std::memcmp(sector.data(), "mods-payload", 12) != 0) {
        return 5;
    }
    CdRawSector raw{};
    if (!read_cd_raw_sector(20, raw) ||
        std::memcmp(raw.data() + data_off, "mods-payload", 12) != 0) {
        return 6;
    }
    return 0;
}
