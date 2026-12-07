// SPDX-License-Identifier: GPL-3.0-or-later
#include "cd_track.hpp"

#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>
#include <vector>

using namespace am3d::recomp::detail;

namespace {

constexpr std::uint32_t raw_size = 2352;

int fail(int code, const char* what) {
    std::fprintf(stderr, "test_cd_audio: %s\n", what);
    return code;
}

// Sectors whose every byte is the sector number plus a base.
void write_track(const std::filesystem::path& path, std::uint32_t sectors, std::uint8_t base) {
    std::ofstream out(path, std::ios::binary);
    for (std::uint32_t sector = 0; sector < sectors; ++sector) {
        const std::vector<char> bytes(raw_size, char(base + sector));
        out.write(bytes.data(), std::streamsize(bytes.size()));
    }
}

}  // namespace

int main() {
    const auto dir = std::filesystem::temp_directory_path() / "am3d_test_cd_audio";
    std::filesystem::create_directories(dir);
    write_track(dir / "data (Track 01).bin", 2, 0x10);
    write_track(dir / "song (Track 02).bin", 3, 0x40);
    {
        std::ofstream cue(dir / "disc.cue");
        cue << "FILE \"data (Track 01).bin\" BINARY\r\n  TRACK 01 MODE2/2352\r\n    INDEX 01 00:00:00\r\n"
            << "FILE \"song (Track 02).bin\" BINARY\n  TRACK 02 AUDIO\n    INDEX 00 00:00:00\n"
               "    INDEX 01 00:00:01\n";
    }
    if (!mount_cd_audio(dir / "disc.cue")) return fail(1, "cue mounts");
    CdRawSector sector;
    if (!read_cd_audio_sector(1, sector) || sector[0] != 0 || sector[raw_size - 1] != 0)
        return fail(2, "a data track reads as silence");
    if (!read_cd_audio_sector(2, sector) || sector[0] != 0x40) return fail(3, "audio follows the data file");
    if (!read_cd_audio_sector(4, sector) || sector[100] != 0x42) return fail(4, "last audio sector");
    if (read_cd_audio_sector(5, sector)) return fail(5, "past the last file");
    if (mount_cd_audio(dir / "missing.cue")) return fail(6, "a missing cue does not mount");
    // The reader keeps the last audio file open, and Windows will not
    // delete an open file, so cleanup may fail there.
    std::error_code ignored;
    std::filesystem::remove_all(dir, ignored);
    return 0;
}
