// SPDX-License-Identifier: GPL-3.0-or-later
#include "program.hpp"
#include "runtime_internal.hpp"
#include "cd_track.hpp"

#include <charconv>
#include <cinttypes>
#include <cstdio>
#include <cstring>
#include <limits>
#include <string_view>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

namespace {

uint32_t read_word(const uint8_t *bytes) {
    return uint32_t(bytes[0]) | uint32_t(bytes[1]) << 8u |
           uint32_t(bytes[2]) << 16u | uint32_t(bytes[3]) << 24u;
}

bool load_image(CPU &cpu) {
    using namespace am3d::recomp::detail;
    uint8_t header[0x800];
    if (std::fread(header, 1, sizeof header, stdin) != sizeof header ||
        std::memcmp(header, "PS-X EXE", 8) != 0) {
        return false;
    }

    const uint32_t entry = read_word(header + 0x10);
    const uint32_t load = read_word(header + 0x18);
    const uint32_t size = read_word(header + 0x1c);
    const uint32_t physical = load & 0x1fffffffu;
    if (((entry | load | size) & 3u) != 0 || physical >= AM3D_RAM ||
        size > AM3D_RAM - physical || entry < load || entry - load >= size ||
        std::fread(ram + physical, 1, size, stdin) != size) {
        return false;
    }

    const uint32_t stack_base = read_word(header + 0x30);
    cpu.pc = entry;
    cpu.r[28] = read_word(header + 0x14);
    if (stack_base != 0u) cpu.r[29] = cpu.r[30] = stack_base + read_word(header + 0x34);
    return true;
}

bool read_environment_number(const char *name, uint32_t &result) {
    const char *value = std::getenv(name);
    if (!value) return false;
    const char *end = value + std::strlen(value);
    const auto parsed = std::from_chars(value, end, result);
    return parsed.ec == std::errc{} && parsed.ptr == end;
}

bool mount_track() {
#ifdef _WIN32
    const wchar_t *path = _wgetenv(L"AM3D_RECOMP_TRACK_FILE");
#else
    const char *path = std::getenv("AM3D_RECOMP_TRACK_FILE");
#endif
    if (!path) return true;
    const char *raw_positions = std::getenv("AM3D_RECOMP_TRACK_TOC");
    if (!raw_positions) return false;
    std::vector<uint32_t> positions;
    std::string_view remaining(raw_positions);
    while (!remaining.empty() && positions.size() < 100) {
        const auto index = remaining.find(',');
        const auto field = remaining.substr(0, index);
        uint32_t position;
        const char *end = field.data() + field.size();
        const auto parsed = std::from_chars(field.data(), end, position);
        if (parsed.ec != std::errc{} || parsed.ptr != end) return false;
        positions.push_back(position);
        remaining.remove_prefix(field.size() + (index != std::string_view::npos));
    }
    uint32_t first, count;
    return read_environment_number("AM3D_RECOMP_TRACK_FIRST", first) &&
           read_environment_number("AM3D_RECOMP_TRACK_COUNT", count) &&
           remaining.empty() && am3d::recomp::detail::mount_cd_track(path, first, count, positions);
}

void report_cd_reads() {
    using namespace am3d::recomp::detail;
    if (cd_sectors_read == 0 && cd_getsector_calls == 0) return;
    if (cd_sectors_read != 0) {
        std::printf("boot CD sectors=%" PRIu32 " first_lba=%" PRIu32 " first_address=0x%08" PRIx32 "\n",
                    cd_sectors_read, cd_first_read_lba, cd_first_read_address);
    }
    if (cd_getsector_calls != 0) {
        std::printf("boot CD getsector calls=%" PRIu32 " words=%" PRIu32 " readn_lba=%" PRIu32 "\n",
                    cd_getsector_calls, cd_getsector_words, cd_readn_first_lba);
    }
}

} // namespace

int main() {
    using namespace am3d::recomp;
    using namespace am3d::recomp::detail;

#ifdef _WIN32
    if (_setmode(_fileno(stdin), _O_BINARY) == -1) {
        std::perror("binary stdin");
        return 2;
    }
#endif
    static CPU cpu{};
    if (!load_image(cpu)) {
        std::fputs("could not load PS-X EXE from stdin\n", stderr);
        return 2;
    }
    if (!mount_track()) {
        std::fputs("could not mount the original data track\n", stderr);
        return 2;
    }

    auto config = program_runtime_config();
    // Startup writes the scratchpad and a large part of guest RAM.
    uint32_t instruction_limit = 5000000;
    if (std::getenv("AM3D_RECOMP_BOOT_STEPS") &&
        (!read_environment_number("AM3D_RECOMP_BOOT_STEPS", instruction_limit) ||
         instruction_limit == 0 || instruction_limit >= std::numeric_limits<int>::max())) {
        std::fputs("invalid AM3D_RECOMP_BOOT_STEPS\n", stderr);
        return 2;
    }
    config.instruction_limit = static_cast<int>(instruction_limit);
    config.dispatch_limit = 256;
    configure_runtime(config);
    active_cpu = &cpu;
    strict_missing = 1;
    scratch_on = 1;
    have_jump = 1;
    std::printf("boot entry=0x%08" PRIx32 "\n", cpu.pc);
    std::fflush(stdout);
    if (setjmp(stop_jump) == 0) {
        am3d_dispatch(&cpu, cpu.pc);
        report_cd_reads();
        std::printf("boot entry returned steps=%d v0=0x%08" PRIx32 "\n", steps, cpu.r[2]);
        return 0;
    }
    report_cd_reads();
    std::fprintf(stderr, "boot stopped steps=%d pc=0x%08" PRIx32
                 " target=0x%08" PRIx32 " kind=%s why=%s\n",
                 steps, stop_caller, stop_target, stop_kind, stop_why);
    return 1;
}
