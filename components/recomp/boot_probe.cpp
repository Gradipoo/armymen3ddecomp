// SPDX-License-Identifier: GPL-3.0-or-later
#include "program.hpp"
#include "runtime_internal.hpp"
#include "cd_track.hpp"
#include "gp0_raster.hpp"
#ifdef AM3D_RECOMP_SDL2
#include "sdl_platform.hpp"
#endif

#include <charconv>
#include <chrono>
#include <cinttypes>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <exception>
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

bool write_vram(const am3d::platform::FillVram& vram, const char *path) {
    using am3d::platform::FillVram;
    std::FILE *file = std::fopen(path, "wb");
    if (!file) return false;
    bool written = true;
    unsigned char row[FillVram::width * 2];
    for (unsigned y = 0; y < FillVram::height && written; ++y) {
        for (unsigned x = 0; x < FillVram::width; ++x) {
            const std::uint16_t pixel = vram.pixel(x, y);
            row[x * 2] = static_cast<unsigned char>(pixel);
            row[x * 2 + 1] = static_cast<unsigned char>(pixel >> 8);
        }
        written = std::fwrite(row, 1, sizeof row, file) == sizeof row;
    }
    return std::fclose(file) == 0 && written;
}

bool write_gp0(const char *path) {
    using namespace am3d::recomp::detail;
    if (!path) return true;
    std::FILE *file = std::fopen(path, "wb");
    if (!file) return false;
    const std::size_t bytes = gpu_data_words.size() * sizeof(std::uint32_t);
    const bool written =
        bytes == 0 || std::fwrite(gpu_data_words.data(), 1, bytes, file) == bytes;
    return std::fclose(file) == 0 && written;
}

bool write_gp1(const char *path) {
    using namespace am3d::recomp::detail;
    if (!path) return true;
    std::FILE *file = std::fopen(path, "w");
    if (!file) return false;
    bool written = true;
    for (const auto& control : gpu_control_words) {
        if (std::fprintf(file, "%zu 0x%08" PRIx32 "\n", control.gp0_offset, control.word) < 0) {
            written = false;
            break;
        }
    }
    return std::fclose(file) == 0 && written;
}

bool report_frame(const char *vram_path, const char *frame_path, bool show) {
    using namespace am3d::recomp::detail;
    using namespace am3d::platform;
    if (gpu_data_words.empty()) return !(vram_path || frame_path || show);
    FillVram vram;
    const auto gp0 = rasterize_gp0_stream(vram, gpu_data_words, gpu_control_words);
    const auto& view = gp0.display;
    std::fprintf(stderr, "boot gp0 fills=%zu uploads=%zu copies=%zu env=%zu polygons=%zu lines=%zu"
                " rectangles=%zu skipped=%zu leftover=%zu\n", gp0.fills, gp0.uploads, gp0.copies,
                gp0.env, gp0.polygons, gp0.lines, gp0.rectangles, gp0.skipped, gp0.leftover);
    std::fprintf(stderr, "boot display x=%u y=%u width=%u height=%u enabled=%d rgb24=%d interlaced=%d\n",
                 view.x, view.y, view.width, view.height, view.enabled, view.rgb24, view.interlaced);
    if (vram_path && !write_vram(vram, vram_path)) {
        std::fputs("could not write VRAM capture\n", stderr);
        return false;
    }
    if (!write_gp0(std::getenv("AM3D_RECOMP_GP0_OUT"))) {
        std::fputs("could not write GP0 capture\n", stderr);
        return false;
    }
    if (!write_gp1(std::getenv("AM3D_RECOMP_GP1_OUT"))) {
        std::fputs("could not write GP1 capture\n", stderr);
        return false;
    }
    if (!frame_path && !show) return true;
#ifdef AM3D_RECOMP_SDL2
    if (!view.enabled || view.rgb24 || view.interlaced || view.width == 0 || view.height == 0) {
        std::fputs("no enabled 15-bit progressive display in the captured stream\n", stderr);
        return false;
    }
    try {
        SdlPlatform window("Army Men 3D translated frame", 640, 480, !show);
        window.present(vram, view.x, view.y, view.width, view.height);
        if (frame_path) window.save_frame(frame_path);
        while (show && !window.poll().quit) {
            window.wait_next_frame(std::chrono::milliseconds(16));
            window.present(vram, view.x, view.y, view.width, view.height);
        }
        std::fputs("boot SDL2 frame presented\n", stderr);
    } catch (const std::exception& e) {
        std::fprintf(stderr, "could not present captured frame: %s\n", e.what());
        return false;
    }
    return true;
#else
    std::fputs("frame presentation requires AM3D_WITH_SDL2\n", stderr);
    return false;
#endif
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
    if (const char *two_player = std::getenv("AM3D_TWO_PLAYER")) {
        config.two_player = two_player[0] == '1' && two_player[1] == '\0';
    }
    const char *vram_path = std::getenv("AM3D_RECOMP_VRAM_OUT");
    const char *frame_path = std::getenv("AM3D_RECOMP_FRAME_OUT");
    const char *show_setting = std::getenv("AM3D_RECOMP_SHOW_FRAME");
    const bool show = show_setting && std::strcmp(show_setting, "1") == 0;
    config.trace_gpu_display = vram_path || frame_path || show;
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
        if (config.trace_gpu_display && !report_frame(vram_path, frame_path, show)) return 2;
        std::printf("boot entry returned steps=%" PRId64 " v0=0x%08" PRIx32 "\n", steps, cpu.r[2]);
        return 0;
    }
    report_cd_reads();
    std::fprintf(stderr, "boot stopped steps=%" PRId64 " pc=0x%08" PRIx32
                 " target=0x%08" PRIx32 " kind=%s why=%s\n",
                 steps, stop_caller, stop_target, stop_kind, stop_why);
    std::fprintf(stderr, "boot regs a0=0x%08" PRIx32 " t7=0x%08" PRIx32
                 " t9=0x%08" PRIx32 " ra=0x%08" PRIx32 " sp=0x%08" PRIx32 "\n",
                 cpu.r[4], cpu.r[15], cpu.r[25], cpu.r[31], cpu.r[29]);
    auto peek = [](uint32_t addr) -> uint32_t {
        const uint32_t physical = addr & 0x1fffffffu;
        if (physical + 4u > AM3D_RAM) return 0;
        return read_word(ram + physical);
    };
    const uint32_t sp = cpu.r[29];
    std::fprintf(stderr, "boot dma2 chcr=0x%08" PRIx32 " madr=0x%08" PRIx32
                 " header=0x%08" PRIx32 "\n",
                 dma2_chcr, dma2_madr, peek(dma2_madr));
    std::fprintf(stderr, "boot stack 32(sp)=0x%08" PRIx32 " 88(sp)=0x%08" PRIx32
                 " cmd=0x%08" PRIx32 "\n",
                 peek(sp + 32u), peek(sp + 88u), peek(cpu.r[4]));
    char path[32];
    std::memset(path, 0, sizeof path);
    const uint32_t path_phys = 0x8009f82cu & 0x1fffffffu;
    if (path_phys + sizeof path <= AM3D_RAM) {
        std::memcpy(path, ram + path_phys, sizeof path - 1u);
        for (char &ch : path) {
            if (ch < 32 || ch > 126) ch = 0;
        }
    }
    const uint32_t two_player_id = peek(0x8009fc64u);
    char two_player[8];
    std::memset(two_player, 0, sizeof two_player);
    const uint32_t two_player_phys = two_player_id & 0x1fffffffu;
    if (two_player_phys + 4u <= AM3D_RAM) {
        std::memcpy(two_player, ram + two_player_phys, 3);
        for (char &ch : two_player) {
            if (ch < 32 || ch > 126) ch = 0;
        }
    }
    std::fprintf(stderr, "boot mission terrain=0x%08" PRIx32 " index=0x%08" PRIx32
                 " path=%s s1=0x%08" PRIx32 " mode=0x%08" PRIx32
                 " 2pid=0x%08" PRIx32 " %s\n",
                 peek(0x8009f824u), peek(0x8009f828u), path, cpu.r[17],
                 peek(0x8009f820u), two_player_id, two_player);
    std::fprintf(stderr, "boot walk enters=%" PRIu32 " fetches=%" PRIu32
                 " waits=%" PRIu32 " a0=0x%08" PRIx32 "..0x%08" PRIx32
                 " gpu=%d depth=%d entered=%d\n",
                 walk_enters, walk_fetches, wait_enters, walk_a0_min, walk_a0_max,
                 gpu_data_count(), call_depth, entered_count);
    const uint32_t marks[] = {
        0x80063668u, 0x80063780u, 0x80025a44u, 0x80025e64u, 0x8004c124u,
        0x80023c18u, 0x8001d508u, 0x80086bbcu, 0x80023848u,
    };
    std::fputs("boot entered", stderr);
    for (uint32_t addr : marks) {
        bool seen = false;
        for (int index = 0; index < entered_count; ++index) {
            if (entered_addrs[index] == addr) {
                seen = true;
                break;
            }
        }
        std::fprintf(stderr, " 0x%08" PRIx32 "=%d", addr, seen ? 1 : 0);
    }
    std::fputc('\n', stderr);
    std::fprintf(stderr, "boot xxx=%" PRIu32 " loader_jal=%" PRIu32 "\n",
                 hit_xxx_sprintf, hit_loader_jal);
    std::fputs("boot stack", stderr);
    for (int index = 0; index < call_depth && index < 128; ++index) {
        std::fprintf(stderr, " 0x%08" PRIx32, call_stack[index]);
    }
    std::fputc('\n', stderr);
    for (unsigned index = 0; index < 8; ++index) {
        const uint32_t prefix = peek(0x8009f820u + 196u + index * 4u);
        char name[8];
        std::memset(name, 0, sizeof name);
        const uint32_t phys = prefix & 0x1fffffffu;
        if (phys + 4u <= AM3D_RAM) std::memcpy(name, ram + phys, 3);
        std::fprintf(stderr, "boot prefix[%u]=0x%08" PRIx32 " %s\n", index, prefix, name);
    }
    if (config.trace_gpu_display && !report_frame(vram_path, frame_path, show)) return 2;
    return 1;
}
