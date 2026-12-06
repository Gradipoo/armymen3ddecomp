// SPDX-License-Identifier: GPL-3.0-or-later
#include "host_session.hpp"
#include "program.hpp"
#include "runtime_internal.hpp"
#include "cd_track.hpp"
#include "gp0_raster.hpp"
#include "sdl_platform.hpp"
#include "lockstep.hpp"

#include <charconv>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string_view>
#include <thread>
#include <vector>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

namespace {

uint32_t read_word(const uint8_t *bytes) {
    return uint32_t(bytes[0]) | uint32_t(bytes[1]) << 8u |
           uint32_t(bytes[2]) << 16u | uint32_t(bytes[3]) << 24u;
}

bool load_image(CPU &cpu, const std::filesystem::path &exe_path) {
    using namespace am3d::recomp::detail;
    std::FILE *file = std::fopen(exe_path.string().c_str(), "rb");
    if (!file) return false;
    uint8_t header[0x800];
    if (std::fread(header, 1, sizeof header, file) != sizeof header ||
        std::memcmp(header, "PS-X EXE", 8) != 0) {
        std::fclose(file);
        return false;
    }
    const uint32_t entry = read_word(header + 0x10);
    const uint32_t load = read_word(header + 0x18);
    const uint32_t size = read_word(header + 0x1c);
    const uint32_t physical = load & 0x1fffffffu;
    if (((entry | load | size) & 3u) != 0 || physical >= AM3D_RAM ||
        size > AM3D_RAM - physical || entry < load || entry - load >= size ||
        std::fread(ram + physical, 1, size, file) != size) {
        std::fclose(file);
        return false;
    }
    std::fclose(file);
    const uint32_t stack_base = read_word(header + 0x30);
    cpu.pc = entry;
    cpu.r[28] = read_word(header + 0x14);
    if (stack_base != 0u) cpu.r[29] = cpu.r[30] = stack_base + read_word(header + 0x34);
    return true;
}

bool parse_hash_hex(const char *hex, std::uint8_t out[32]) {
    if (!hex || std::strlen(hex) != 64) return false;
    for (int i = 0; i < 32; i++) {
        unsigned value = 0;
        const auto parsed = std::from_chars(hex + i * 2, hex + i * 2 + 2, value, 16);
        if (parsed.ec != std::errc{} || parsed.ptr != hex + i * 2 + 2 || value > 0xffu) {
            return false;
        }
        out[i] = static_cast<std::uint8_t>(value);
    }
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

std::vector<uint32_t> read_hex_words(const char *variable, uint32_t maximum) {
    const char *path = std::getenv(variable);
    if (!path) return {};
    std::ifstream input(std::filesystem::u8path(path), std::ios::binary);
    std::vector<uint32_t> words;
    std::string word;
    while (input >> word) {
        uint32_t value = 0;
        const auto parsed = std::from_chars(word.data(), word.data() + word.size(), value, 16);
        if (parsed.ec != std::errc{} || parsed.ptr != word.data() + word.size() || value > maximum) {
            throw std::invalid_argument(std::string("invalid hexadecimal word in ") + variable);
        }
        words.push_back(value);
    }
    if (!input.eof() || words.empty()) {
        throw std::invalid_argument(std::string("could not read hexadecimal words from ") + variable);
    }
    return words;
}

}  // namespace

int am3d::recomp::run_translated_session(const std::string& title, bool hidden,
                                         std::uint64_t frame_limit, bool capture,
                                         const std::filesystem::path& exe_path) {
    using namespace am3d::recomp::detail;
    using am3d::platform::FillVram;
    using am3d::platform::SdlPlatform;

    const auto input_tape = read_hex_words("AM3D_RECOMP_INPUT_TAPE", 0xffffu);
    const auto input_tape2 = read_hex_words("AM3D_RECOMP_INPUT_TAPE2", 0xffffu);
    if (!input_tape.empty()) {
        if (frame_limit == 0) frame_limit = input_tape.size();
        if (frame_limit > input_tape.size()) {
            throw std::invalid_argument("input tape ends before the requested frame count");
        }
    }
    if (!input_tape2.empty() && frame_limit > input_tape2.size()) {
        throw std::invalid_argument("second input tape ends before the requested frame count");
    }
    const auto watch = read_hex_words("AM3D_RECOMP_WATCH_WORDS", UINT32_MAX);
    for (const auto address : watch) {
        const auto physical = address & 0x1fffffffu;
        if ((physical & 3u) != 0 || physical > AM3D_RAM - 4) {
            throw std::invalid_argument("checkpoint word must be aligned and in guest RAM");
        }
    }
    std::ofstream trace;
    if (const char *path = std::getenv("AM3D_RECOMP_CHECKPOINT_LOG")) {
        trace.exceptions(std::ios::failbit | std::ios::badbit);
        trace.open(std::filesystem::u8path(path), std::ios::binary | std::ios::trunc);
        trace << "frame\tconnected\tbuttons\tpc";
        for (const auto address : watch) trace << '\t' << std::hex << std::setw(8) << std::setfill('0') << address;
        trace << '\n';
    }

    static CPU cpu{};
    if (!load_image(cpu, exe_path)) {
        std::cerr << "could not load PS-X EXE: " << exe_path.string() << '\n';
        return 2;
    }
    if (!mount_track()) {
        std::cerr << "could not mount the original data track\n";
        return 2;
    }

    int lockstep_fd = -1;
    bool lockstep_host = false;
    std::uint32_t lockstep_map = 0;
    if (const char *map_env = std::getenv("AM3D_LOCKSTEP_MAP")) {
        const auto parsed = std::from_chars(map_env, map_env + std::strlen(map_env), lockstep_map);
        if (parsed.ec != std::errc{} || parsed.ptr != map_env + std::strlen(map_env)) {
            std::cerr << "invalid AM3D_LOCKSTEP_MAP\n";
            return 2;
        }
    }
    const auto handshake_fail = [](int result, const char *side) {
        if (result == 1) std::cerr << "lockstep gameplay hash mismatch\n";
        else if (result == 2) std::cerr << "lockstep version mismatch\n";
        else if (result == 3) std::cerr << "lockstep map mismatch\n";
        else std::cerr << "lockstep " << side << " handshake failed\n";
    };
    if (const char *listen = std::getenv("AM3D_LOCKSTEP_LISTEN")) {
        const char *hash_hex = std::getenv("AM3D_LOCKSTEP_HASH");
        std::uint8_t local_hash[32];
        std::uint8_t remote_hash[32];
        std::uint16_t port = 0;
        const char *bind_host = nullptr;
        std::string host_storage;
        const char *colon = std::strrchr(listen, ':');
        const char *port_text = listen;
        if (colon && colon != listen) {
            host_storage.assign(listen, colon);
            bind_host = host_storage.c_str();
            port_text = colon + 1;
        }
        const auto parsed = std::from_chars(port_text, port_text + std::strlen(port_text), port);
        if (!hash_hex || parsed.ec != std::errc{} || parsed.ptr != port_text + std::strlen(port_text) ||
            port == 0 || !parse_hash_hex(hash_hex, local_hash)) {
            std::cerr << "invalid AM3D_LOCKSTEP_LISTEN or AM3D_LOCKSTEP_HASH\n";
            return 2;
        }
        const int listen_fd = am3d::net::lockstep_listen(&port, bind_host);
        lockstep_fd = listen_fd < 0 ? -1 : am3d::net::lockstep_accept(listen_fd);
        am3d::net::lockstep_close(listen_fd);
        const int compared =
            lockstep_fd < 0
                ? -1
                : am3d::net::lockstep_handshake(lockstep_fd, am3d::net::kLockstepVersion, lockstep_map,
                                                local_hash, remote_hash);
        if (compared != 0) {
            am3d::net::lockstep_close(lockstep_fd);
            handshake_fail(compared, "listen");
            return 2;
        }
        lockstep_host = true;
    } else if (const char *peer = std::getenv("AM3D_LOCKSTEP_CONNECT")) {
        const char *hash_hex = std::getenv("AM3D_LOCKSTEP_HASH");
        std::uint8_t local_hash[32];
        std::uint8_t remote_hash[32];
        const char *colon = std::strrchr(peer, ':');
        std::uint16_t port = 0;
        if (!hash_hex || !colon || colon == peer ||
            !parse_hash_hex(hash_hex, local_hash) ||
            std::from_chars(colon + 1, peer + std::strlen(peer), port).ec != std::errc{} ||
            port == 0) {
            std::cerr << "invalid AM3D_LOCKSTEP_CONNECT or AM3D_LOCKSTEP_HASH\n";
            return 2;
        }
        const std::string host(peer, colon);
        lockstep_fd = am3d::net::lockstep_connect(host.c_str(), port);
        const int compared =
            lockstep_fd < 0
                ? -1
                : am3d::net::lockstep_handshake(lockstep_fd, am3d::net::kLockstepVersion, lockstep_map,
                                                local_hash, remote_hash);
        if (compared != 0) {
            am3d::net::lockstep_close(lockstep_fd);
            handshake_fail(compared, "connect");
            return 2;
        }
    }

    auto config = program_runtime_config();
    if (const char *two_player = std::getenv("AM3D_TWO_PLAYER")) {
        config.two_player = two_player[0] == '1' && two_player[1] == '\0';
    }
    config.host_paced_vsync = true;
    config.host_pacing_entry = 0x80023c18u;
    config.trace_gpu_display = true;
    config.instruction_limit = 0;
    config.dispatch_limit = 256;
    if (const char *span_log = std::getenv("AM3D_RECOMP_SPAN_LOG")) {
        config.span_log_path = span_log;
    }
    configure_runtime(config);
    active_cpu = &cpu;
    strict_missing = 1;
    scratch_on = 1;
    have_jump = 1;

    std::thread guest([&] {
        if (setjmp(stop_jump) == 0) am3d_dispatch(&cpu, cpu.pc);
        mark_host_guest_stopped();
    });

    int status = 0;
    std::uint64_t frames = 0;
    std::uint64_t gp0_words_drawn = 0;
    try {
        SdlPlatform window(title.c_str(), 640, 480, hidden);
        FillVram vram;
        am3d::platform::Gp0RasterContext gp0;
        am3d::platform::GpuDisplay view;
        const auto await_guest = [&] {
            while (!wait_host_frame_boundary(10)) {
                if (window.poll().quit) return false;
            }
            return !host_guest_stopped();
        };
        while ((frame_limit == 0 || frames < frame_limit) && !host_guest_stopped()) {
            if (!await_guest()) break;
            const auto pad = window.poll();
            if (pad.quit) break;
            const bool connected = !input_tape.empty() || pad.connected;
            const auto buttons = input_tape.empty() ? pad.buttons : uint16_t(input_tape[frames]);
            if (lockstep_fd >= 0) {
                std::uint16_t remote_pad1 = 0xffff;
                std::uint16_t remote_pad2 = 0xffff;
                if (am3d::net::lockstep_exchange(lockstep_fd, buttons, 0xffff, &remote_pad1,
                                                 &remote_pad2) != 0) {
                    throw std::runtime_error("lockstep pad exchange failed");
                }
                if (lockstep_host) {
                    apply_host_pad(connected, buttons);
                    apply_host_pad2(true, remote_pad1);
                } else {
                    apply_host_pad(true, remote_pad1);
                    apply_host_pad2(true, buttons);
                }
            } else {
                apply_host_pad(connected, buttons);
                if (config.two_player) {
                    const auto buttons2 =
                        input_tape2.empty() ? uint16_t(0xffff) : uint16_t(input_tape2[frames]);
                    apply_host_pad2(true, buttons2);
                }
            }
            credit_host_vsync(1);
            if (!await_guest()) break;
            if (trace.is_open()) {
                trace << std::dec << frames + 1 << '\t' << connected << '\t' << std::hex
                      << std::setw(4) << std::setfill('0') << digital_pad_buttons << '\t'
                      << std::setw(8) << cpu.pc;
                for (const auto address : watch) {
                    trace << '\t' << std::setw(8) << guest_word(address);
                }
                trace << '\n';
            }
            if (!gpu_data_words.empty() || !gpu_control_words.empty()) {
                const auto stats = am3d::platform::rasterize_gp0_stream(
                    vram, gpu_data_words, gpu_control_words, &gp0);
                const std::size_t drawn = gpu_data_words.size() - stats.leftover;
                gpu_data_words.erase(gpu_data_words.begin(), gpu_data_words.begin() + drawn);
                gpu_control_words.erase(gpu_control_words.begin(),
                                         gpu_control_words.begin() + stats.controls_consumed);
                for (auto& control : gpu_control_words) control.gp0_offset -= drawn;
                gp0_words_drawn += drawn;
                view = stats.display;
            }
            if (view.enabled && !view.rgb24 && !view.interlaced && view.width != 0 &&
                view.height != 0) {
                window.present(vram, view.x, view.y, view.width, view.height);
            }
            ++frames;
            if (!hidden) window.wait_next_frame(std::chrono::nanoseconds(16666667));
        }
        if (capture && view.enabled && view.width != 0 && view.height != 0 &&
            !view.rgb24 && !view.interlaced) {
            std::filesystem::create_directories("build/platform");
            window.save_frame("build/platform/native_session.bmp");
        }
        if (trace.is_open()) trace.close();
    } catch (const std::exception& e) {
        std::cerr << "error: " << e.what() << '\n';
        status = 1;
    }
    request_host_stop();
    guest.join();
    am3d::net::lockstep_close(lockstep_fd);

    const auto entered = [](uint32_t addr) {
        for (int index = 0; index < entered_count; ++index) {
            if (entered_addrs[index] == addr) return 1;
        }
        return 0;
    };
    std::cout << "Native translated: frames=" << frames
              << " gp0=" << gp0_words_drawn + gpu_data_words.size()
              << " pc=0x" << std::hex << cpu.pc << std::dec
              << " failures=" << failures
              << " loader=" << entered(0x8004c124u)
              << " frame=" << entered(0x80023c18u) << '\n';
    if (failures != 0 || unresolved_count != 0) {
        std::cerr << "translated stop " << stop_kind << " target=0x" << std::hex
                  << stop_target << std::dec << " (" << stop_why << ")\n";
        status = 1;
    }
    return status;
}
