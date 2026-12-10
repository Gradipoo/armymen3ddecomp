// SPDX-License-Identifier: GPL-3.0-or-later
#include "cd_track.hpp"

#include <cstdint>
#include <cstdio>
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

uint32_t le32(const uint8_t *bytes) {
    return uint32_t(bytes[0]) | uint32_t(bytes[1]) << 8 | uint32_t(bytes[2]) << 16 | uint32_t(bytes[3]) << 24;
}

// The record named name in one directory sector, or null.
const uint8_t *find(const uint8_t *sector, const std::string &name) {
    for (uint32_t offset = 0; offset < user && sector[offset] >= 34;) {
        const uint8_t *record = sector + offset;
        const std::string id(reinterpret_cast<const char *>(record + 33), record[32]);
        if (id == name + ";1" || id == name) return record;
        offset += record[0];
    }
    return nullptr;
}

void write_file(const std::filesystem::path &path, const std::string &bytes) {
    std::filesystem::create_directories(path.parent_path());
    std::ofstream(path, std::ios::binary) << bytes;
}

}  // namespace

int main() {
    using namespace am3d::recomp::detail;
    const auto iso = std::filesystem::path("cd-overlay-fixture.iso");
    const auto mods = std::filesystem::path("cd-overlay-mods");
    std::error_code stale;
    std::filesystem::remove_all(mods, stale);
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
    // A larger file moves past the disc: lead-out 120250 here. The DATA
    // directory gives its new place and size, and both sectors read.
    using am3d::recomp::detail::CdSector;
    const std::string big = std::string(2048, 'a') + std::string(952, 'b');
    write_file(mods / "DATA" / "A.BIN", big);
    set_cd_mods_dir(mods);
    if (!read_cd_sector(19, sector)) return 7;
    const uint8_t *a_bin = find(sector.data(), "A.BIN");
    if (!a_bin || le32(a_bin + 2) < 120250u || le32(a_bin + 10) != 3000u) return 8;
    const uint32_t moved = le32(a_bin + 2);
    if (!read_cd_sector(moved, sector) || sector[0] != 'a') return 9;
    if (!read_cd_sector(moved + 1, sector) || sector[0] != 'b' || sector[952] != 0) return 10;
    // Its raw sector has a mode 2 header at its position.
    if (!read_cd_raw_sector(moved, raw) || raw[15] != 2 || raw[data_off] != 'a') return 11;
    const uint32_t position = moved + 150;
    const auto bcd = [](uint32_t value) { return uint8_t((value / 10) * 16 + value % 10); };
    if (raw[12] != bcd(position / 75 / 60) || raw[13] != bcd(position / 75 % 60) || raw[14] != bcd(position % 75))
        return 12;
    // A read that runs on past the moved file reads zeros, as on the disc
    // it reads the next file. Far past it there is no sector.
    if (!read_cd_raw_sector(moved + 2, raw) || raw[15] != 2 || raw[data_off] != 0) return 40;
    if (!read_cd_sector(moved + 3, sector) || sector[0] != 0) return 41;
    if (read_cd_raw_sector(moved + 2 + 75, raw) || read_cd_sector(moved + 2 + 75, sector)) return 42;

    // A new file gets a record in DATA and a place past the disc. A name
    // that is not upper case 8.3 and a folder the disc lacks are skipped.
    write_file(mods / "DATA" / "NEW.BIN", "new-payload");
    write_file(mods / "DATA" / "lower.bin", "skipped");
    write_file(mods / "MISSING" / "B.BIN", "skipped");
    set_cd_mods_dir(mods);
    if (!read_cd_sector(19, sector)) return 13;
    const uint8_t *new_bin = find(sector.data(), "NEW.BIN");
    if (!new_bin || le32(new_bin + 10) != 11u || find(sector.data(), "lower.bin")) return 14;
    if (!read_cd_sector(le32(new_bin + 2), sector) || std::memcmp(sector.data(), "new-payload", 11) != 0) return 15;

    // Enough new files outgrow DATA's one sector. DATA moves past the
    // disc; the root's record of it, its own record and its size follow.
    for (int i = 0; i < 60; ++i) {
        char name[16];
        std::snprintf(name, sizeof name, "F%02d.BIN", i);
        write_file(mods / "DATA" / name, name);
    }
    set_cd_mods_dir(mods);
    if (!read_cd_sector(18, sector)) return 16;
    const uint8_t *data_dir = find(sector.data(), "DATA");
    if (!data_dir || le32(data_dir + 10) != 2u * user || le32(data_dir + 2) < 120250u) return 17;
    const uint32_t data_lba = le32(data_dir + 2);
    CdSector first{}, second{};
    if (!read_cd_sector(data_lba, first) || !read_cd_sector(data_lba + 1, second)) return 18;
    if (le32(first.data() + 2) != data_lba || le32(first.data() + 10) != 2u * user) return 19;
    if (!find(first.data(), "A.BIN") || !(find(first.data(), "F59.BIN") || find(second.data(), "F59.BIN")))
        return 20;
    // The disc's own DATA sector is left as it was.
    if (!read_cd_sector(19, sector) || find(sector.data(), "NEW.BIN")) return 21;

    // A root that outgrows its sector moves too, and the volume
    // descriptor points at it.
    for (int i = 0; i < 70; ++i) {
        char name[16];
        std::snprintf(name, sizeof name, "R%02d.TXT", i);
        write_file(mods / name, name);
    }
    set_cd_mods_dir(mods);
    if (!read_cd_sector(16, sector)) return 22;
    const uint32_t root_lba = le32(sector.data() + 158);
    if (root_lba < 120250u || le32(sector.data() + 166) != 2u * user) return 23;
    // DATA's parent record follows the root.
    if (!read_cd_sector(root_lba, first) || !find(first.data(), "DATA")) return 24;
    if (!read_cd_sector(le32(find(first.data(), "DATA") + 2), first)) return 24;
    const uint8_t *parent = first.data() + first[0];
    if (le32(parent + 2) != root_lba) return 25;

    // The mounted track keeps the image open, and Windows will not
    // delete an open file. Cleanup is best effort.
    std::error_code ignored;
    std::filesystem::remove_all(mods, ignored);
    std::filesystem::remove(iso, ignored);
    return 0;
}
