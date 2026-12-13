// SPDX-License-Identifier: GPL-3.0-or-later
#include "host_session.hpp"
#include "program.hpp"
#include "runtime_internal.hpp"
#include "audio_ring.hpp"
#include "cd_track.hpp"
#include "fill_vram.hpp"
#include "frame_blend.hpp"
#include "full_view.hpp"
#include "gp0_raster.hpp"
#include "pad_tape.hpp"
#include "sdl_platform.hpp"
#include "lockstep.hpp"
#include "menu_font.hpp"
#include "relay.hpp"
#include "relay_process.hpp"

#include <SDL.h>

#include <algorithm>
#include <bitset>
#include <charconv>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iomanip>
#include <iostream>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string_view>
#include <thread>
#include <vector>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

namespace {

// Rows of the original Choose Map screen 0x800b4510. See
// docs/research/re/two-player-menu-objects.md.
constexpr std::uint32_t kTwoPlayerMaps = 10u;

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

// A tape recorded at another game speed keeps it in TAPE.speed, one
// number. Returns 0 when there is none or it is not 100 to 200.
std::uint32_t tape_speed(const char *tape) {
    if (!tape) return 0;
    std::ifstream in(std::filesystem::u8path(std::string(tape) + ".speed"));
    unsigned speed = 0;
    if (!(in >> speed) || speed < 100u || speed > 200u) return 0;
    return speed;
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

bool write_ppm_rect(const am3d::platform::FillVram& vram, const std::filesystem::path& path,
                    unsigned x, unsigned y, unsigned width, unsigned height) {
    if (!width || !height) return false;
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    if (!out) return false;
    out << "P6\n" << width << ' ' << height << "\n255\n";
    for (unsigned row = 0; row < height; ++row) {
        for (unsigned col = 0; col < width; ++col) {
            const auto argb = vram.argb((x + col) & 1023u, (y + row) & 511u);
            const unsigned char rgb[3] = {static_cast<unsigned char>((argb >> 16) & 255u),
                                          static_cast<unsigned char>((argb >> 8) & 255u),
                                          static_cast<unsigned char>(argb & 255u)};
            out.write(reinterpret_cast<const char*>(rgb), 3);
        }
    }
    return out.good();
}

void print_cell_scan() {
    const char *raw = std::getenv("AM3D_RECOMP_CELL_SCAN");
    if (!raw || !*raw) return;
    std::vector<std::pair<int, int>> want;
    std::string_view remaining(raw);
    while (!remaining.empty()) {
        const auto comma = remaining.find(',');
        const auto field = remaining.substr(0, comma);
        int cell = 0;
        const char *end = field.data() + field.size();
        const auto parsed = std::from_chars(field.data(), end, cell);
        if (parsed.ec != std::errc{} || parsed.ptr != end) {
            std::cerr << "cell-scan: bad list\n";
            return;
        }
        remaining.remove_prefix(field.size() + (comma != std::string_view::npos));
        if (want.empty() || want.back().second != -1) {
            want.push_back({cell, -1});
        } else {
            want.back().second = cell;
        }
    }
    if (want.empty() || want.back().second == -1) {
        std::cerr << "cell-scan: need x,y pairs\n";
        return;
    }
    using am3d::recomp::detail::guest_word;
    const auto scene = guest_word(0x800a8468u);
    std::cerr << std::hex << "cell-scan players 800a8408=" << guest_word(0x800a8408u)
              << " 800a840c=" << guest_word(0x800a840cu)
              << " extra=" << guest_word(0x800a848cu) << "," << guest_word(0x800a8490u)
              << "," << guest_word(0x800a8494u) << "," << guest_word(0x800a8498u)
              << " cam=" << guest_word(0x8009eaf0u)
              << " cam4=" << guest_word(0x8009eaf4u)
              << " scene=" << scene
              << " scene_c0=" << (scene ? guest_word(scene + 0xc0u) : 0u)
              << " tp=" << guest_word(0x800ddb28u)
              << " link=" << guest_word(0x800dea08u)
              << " id=" << guest_word(0x8009fc64u)
              << " id2=" << guest_word(0x8009fc68u)
              << " intern=" << guest_word(0x800abeacu)
              << " id2c=" << guest_word(0x800abeb0u)
              << " occ=" << guest_word(0x800a849cu)
              << " event=" << guest_word(0x8009f860u)
              << " screen=" << guest_word(0x800a0200u) << std::dec << '\n';
    const auto intern_n = guest_word(0x800abeacu);
    std::cerr << std::hex << "cell-scan intern";
    for (std::uint32_t i = 0; i < intern_n && i < 16u; ++i) {
        const auto slot = 0x800ac6c8u + i * 8u;
        std::cerr << " " << i << "=" << guest_word(slot) << ":" << guest_word(slot + 4u);
    }
    std::cerr << std::dec << '\n';
    const auto id2c = guest_word(0x800abeb0u);
    std::cerr << std::hex << "cell-scan id2c=" << id2c;
    for (std::uint32_t i = 0; i < id2c && i < 24u; ++i) {
        std::cerr << " " << guest_word(0x800abec8u + i * 4u);
    }
    std::cerr << std::dec << '\n';
    const auto unit_n = guest_word(0x800d6c0cu);
    std::cerr << std::hex << "cell-scan units n=" << unit_n;
    for (std::uint32_t i = 0; i < unit_n && i < 24u; ++i) {
        const auto obj = guest_word(0x800aea0cu + i * 4u);
        if (obj == 0u) {
            std::cerr << " " << i << "=0";
            continue;
        }
        const auto x = static_cast<std::int32_t>(guest_word(obj + 0x18u));
        const auto y = static_cast<std::int32_t>(guest_word(obj + 0x1cu));
        std::cerr << " " << obj << " id=" << guest_word(obj + 108u)
                  << " uc=" << (guest_word(obj + 268u) & 0xffffu)
                  << " list=" << guest_word(obj + 440u)
                  << " cell=" << (x >> 10) << "," << (0xff - (y >> 10));
    }
    std::cerr << std::dec << '\n';
    for (std::uint32_t i = 0; i < id2c && i < 24u; ++i) {
        const auto obj = guest_word(0x800abec8u + i * 4u);
        if (obj == 0u) continue;
        const auto x = static_cast<std::int32_t>(guest_word(obj + 0x18u));
        const auto y = static_cast<std::int32_t>(guest_word(obj + 0x1cu));
        std::cerr << std::hex << "cell-scan id2 " << i << "=" << obj
                  << " id=" << guest_word(obj + 108u)
                  << " uc=" << (guest_word(obj + 268u) & 0xffffu)
                  << " list=" << guest_word(obj + 440u)
                  << std::dec << " cell=" << (x >> 10) << "," << (0xff - (y >> 10))
                  << std::hex << '\n';
    }
    const auto height_base = guest_word(0x800a023cu);
    std::cerr << std::hex << "cell-scan height_base=" << height_base;
    const int height_cells[][2] = {{93, 196}, {88, 193}, {87, 193}, {86, 193},
                                   {85, 193}, {81, 193}, {87, 187}, {88, 190},
                                   {88, 187}, {35, 117}, {93, 199}, {94, 191},
                                   {87, 197}, {86, 197}, {87, 194}, {88, 197}};
    if (height_base != 0u) {
        using am3d::recomp::detail::ram;
        auto dump_hgrid = [&](const char *label, int y0, int y1, int x0, int x1) {
            std::cerr << "cell-scan " << label;
            for (int cy = y0; cy >= y1; --cy) {
                std::cerr << " y" << std::dec << cy << "=";
                for (int cx = x0; cx <= x1; ++cx) {
                    const uint32_t row = static_cast<uint32_t>((0xff - cy) + 1);
                    const uint32_t index = (row << 8) + static_cast<uint32_t>(cx);
                    const uint32_t phys = (height_base + index * 2u) & 0x1fffffffu;
                    if (phys + 1u >= am3d::recomp::detail::AM3D_RAM) {
                        std::cerr << "?";
                        continue;
                    }
                    const uint16_t half =
                        uint16_t(ram[phys] | (uint16_t(ram[phys + 1u]) << 8));
                    const unsigned h = half >> 8;
                    if (h == 0u) std::cerr << ".";
                    else if (h == 64u) std::cerr << "F";
                    else if (h >= 200u) std::cerr << "#";
                    else std::cerr << (h > 9u ? 'x' : static_cast<char>('0' + h));
                }
            }
            std::cerr << std::hex << '\n';
        };
        dump_hgrid("hgrid", 201, 185, 80, 95);
        dump_hgrid("hflag", 175, 110, 30, 80);
    }
    if (height_base != 0u) {
        using am3d::recomp::detail::ram;
        for (const auto &cell : height_cells) {
            const int cx = cell[0];
            const int cy = cell[1];
            const uint32_t row = static_cast<uint32_t>((0xff - cy) + 1);
            const uint32_t index = (row << 8) + static_cast<uint32_t>(cx);
            const uint32_t phys = (height_base + index * 2u) & 0x1fffffffu;
            if (phys + 1u >= am3d::recomp::detail::AM3D_RAM) continue;
            const uint16_t half = uint16_t(ram[phys] | (uint16_t(ram[phys + 1u]) << 8));
            std::cerr << " " << std::dec << cx << "," << cy << "=" << (half >> 8) << std::hex;
        }
    }
    std::cerr << std::dec << '\n';
    const auto occ_n = guest_word(0x800a849cu);
    std::cerr << std::hex << "cell-scan occn=" << occ_n;
    for (std::uint32_t i = 0; i < occ_n && i < 4u; ++i) {
        const auto rec = 0x800a84a0u + i * 28u;
        std::cerr << " r" << i << "=" << guest_word(rec) << ","
                  << (guest_word(rec + 4u) & 0xffffu) << "," << guest_word(rec + 8u);
    }
    std::cerr << std::dec << '\n';
    const uint32_t pads[] = {0x800ad780u, 0x800ad7c0u, 0x800ad838u, 0x800ad8f0u,
                             0x800ad958u};
    std::cerr << std::hex << "cell-scan pads";
    for (const auto pad : pads) {
        std::cerr << " " << pad << "=" << guest_word(pad) << "," << guest_word(pad + 0x20u);
    }
    std::cerr << std::dec << '\n';
    const uint32_t wrappers[] = {guest_word(0x800a8408u), guest_word(0x800a840cu),
                                 guest_word(0x800a848cu), guest_word(0x800a8490u),
                                 guest_word(0x800a8494u), guest_word(0x800a8498u)};
    for (const auto wrap : wrappers) {
        if (wrap == 0u) continue;
        const auto table = guest_word(wrap + 24u);
        const auto x = static_cast<std::int32_t>(guest_word(wrap + 0x18u));
        const auto y = static_cast<std::int32_t>(guest_word(wrap + 0x1cu));
        const auto inner = guest_word(wrap + 28u);
        std::cerr << std::hex << "cell-scan wrap=" << wrap << " tab=" << table;
        if (table) {
            std::cerr << " off=" << static_cast<std::int16_t>(guest_word(table + 16u) & 0xffffu)
                      << " fn=" << guest_word(table + 20u);
        }
        std::cerr << " inner=" << inner << " slotw=" << guest_word(wrap + 260u);
        if (inner) {
            const auto ix = static_cast<std::int32_t>(guest_word(inner + 0x18u));
            const auto iy = static_cast<std::int32_t>(guest_word(inner + 0x1cu));
            std::cerr << " list=" << guest_word(inner + 440u)
                      << " ctrl=" << guest_word(inner + 0x1bcu)
                      << " id=" << guest_word(inner + 108u)
                      << " uc=" << (guest_word(inner + 268u) & 0xffffu)
                      << " carry=" << guest_word(inner + 0x1c0u)
                      << " head=" << (guest_word(inner + 0x144u) & 0xffffu)
                      << std::dec << " cell=" << (ix >> 10) << ","
                      << (0xff - (iy >> 10)) << std::hex
                      << " cellxy=" << guest_word(inner + 0x18u) << ","
                      << guest_word(inner + 0x1cu);
        }
        std::cerr << std::dec << '\n';
        (void)x;
        (void)y;
    }
    for (uint32_t addr = 0x80010000u; addr + 0x1d0u < 0x80200000u; addr += 4u) {
        const auto x = static_cast<std::int32_t>(guest_word(addr + 0x18u));
        const auto y = static_cast<std::int32_t>(guest_word(addr + 0x1cu));
        const int cell_x = x >> 10;
        const int cell_y = 0xff - (y >> 10);
        bool hit = false;
        for (const auto &pair : want) {
            if (pair.first == cell_x && pair.second == cell_y) {
                hit = true;
                break;
            }
        }
        if (!hit) continue;
        const auto ctrl = guest_word(addr + 0x1bcu);
        std::cerr << std::hex << "cell-scan obj=" << addr
                  << std::dec << " cell=" << cell_x << "," << cell_y
                  << std::hex << " x=" << static_cast<std::uint32_t>(x)
                  << " y=" << static_cast<std::uint32_t>(y)
                  << " carry=" << guest_word(addr + 0x1c0u)
                  << " slot=" << guest_word(addr + 0x1ccu)
                  << " ctrl=" << ctrl
                  << " pend=" << guest_word(addr + 0x1e0u)
                  << " busy=" << guest_word(addr + 0x1e4u)
                  << " turn=" << guest_word(addr + 0x298u)
                  << " head=" << guest_word(addr + 0x144u)
                  << " id=" << guest_word(addr + 108u)
                  << " uc=" << (guest_word(addr + 268u) & 0xffffu)
                  << " list=" << guest_word(addr + 440u);
        if (ctrl) {
            std::cerr << " c0=" << guest_word(ctrl) << " c14=" << guest_word(ctrl + 0x14u)
                      << " c20=" << guest_word(ctrl + 0x20u);
        }
        std::cerr << std::dec << '\n';
    }
}

}  // namespace

namespace {

// Host sound output. The guest thread queues one VBlank at a time into an
// AudioRing (audio_ring.hpp), and the device takes from it. When the game
// falls behind, as when an online peer is late, the sound fades out instead
// of stopping dead, and waits for about 50 ms before it plays again.
class HostAudio {
public:
    HostAudio() {
        static_assert(am3d::recomp::host_audio_rate == am3d::recomp::AudioRing::kRate);
        if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) {
            std::cerr << "sound: " << SDL_GetError() << '\n';
            return;
        }
        SDL_AudioSpec want{};
        want.freq = int(am3d::recomp::host_audio_rate);
        want.format = AUDIO_S16SYS;
        want.channels = 2;
        want.samples = 1024;
        want.callback = &HostAudio::fill;
        want.userdata = this;
        device_ = SDL_OpenAudioDevice(nullptr, 0, &want, nullptr, 0);
        if (device_ == 0) {
            std::cerr << "sound: " << SDL_GetError() << '\n';
            SDL_QuitSubSystem(SDL_INIT_AUDIO);
            return;
        }
        am3d::recomp::set_host_audio_sink(&HostAudio::queue, this);
        SDL_PauseAudioDevice(device_, 0);
    }
    ~HostAudio() {
        if (device_ == 0) return;
        am3d::recomp::set_host_audio_sink(nullptr, nullptr);
        SDL_CloseAudioDevice(device_);
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
    }
    HostAudio(const HostAudio&) = delete;
    HostAudio& operator=(const HostAudio&) = delete;

private:
    static void queue(const std::int16_t* frames, std::size_t count, void* user) {
        auto* self = static_cast<HostAudio*>(user);
        SDL_LockAudioDevice(self->device_);
        self->ring_.push(frames, count);
        SDL_UnlockAudioDevice(self->device_);
    }

    // On SDL's audio thread, with the device locked.
    static void fill(void* user, Uint8* stream, int bytes) {
        auto* self = static_cast<HostAudio*>(user);
        self->ring_.pull(reinterpret_cast<std::int16_t*>(stream), std::size_t(bytes) / 4);
    }

    SDL_AudioDeviceID device_ = 0;
    am3d::recomp::AudioRing ring_;
};

// The screen while Host game or Join game waits for the other player. The
// match starts in a new window once the peer is there. A hidden run shows
// nothing and cannot cancel.
class PeerWait {
public:
    PeerWait(const am3d::platform::HostSettings& settings, bool hidden, std::string headline,
             std::string detail)
        : settings_(settings), hidden_(hidden), headline_(std::move(headline)), detail_(std::move(detail)) {}

    // Changes what the screen says. Notes are smaller lines under the detail.
    void show(std::string headline, std::string detail, std::vector<std::string> notes = {}) {
        headline_ = std::move(headline);
        detail_ = std::move(detail);
        notes_ = std::move(notes);
        if (window_) draw();
    }

    // Draws the screen and reads input. True once the player cancels with
    // Escape, Triangle or by closing the window.
    bool cancelled() {
        if (hidden_) return false;
        open();
        const auto pad = window_->poll();
        pressed_ = pad.pressed;
        const Uint8* keys = SDL_GetKeyboardState(nullptr);
        copy_key_ = keys && keys[SDL_SCANCODE_C];
        home_key_ = keys && keys[SDL_SCANCODE_H];
        constexpr std::uint16_t triangle = 0x1000u;
        if (pad.quit || (pad.pressed & triangle) != 0 || (keys && keys[SDL_SCANCODE_ESCAPE])) return true;
        window_->present(vram_, 0, 0, kWidth, kHeight);
        return false;
    }

    // Select or C asks to copy the link again.
    bool copy_asked() const {
        constexpr std::uint16_t select = 0x0001u;
        return (pressed_ & select) != 0 || copy_key_;
    }
    // Square or H asks for the link for the host's own network.
    bool home_copy_asked() const {
        constexpr std::uint16_t square = 0x8000u;
        return (pressed_ & square) != 0 || home_key_;
    }

    // The system clipboard, which needs the window's video system.
    bool copy(const std::string& text) {
        if (hidden_) return false;
        open();
        return SDL_SetClipboardText(text.c_str()) == 0;
    }
    std::string paste() {
        if (hidden_) return {};
        open();
        if (!SDL_HasClipboardText()) return {};
        char* text = SDL_GetClipboardText();
        std::string out = text ? text : "";
        SDL_free(text);
        return out;
    }

    // Shows a problem until the player goes back. A hidden run only logs it.
    void fail(const std::string& headline, const std::string& detail, std::vector<std::string> notes = {}) {
        std::cerr << "online: " << headline << ": " << detail << '\n';
        if (hidden_) return;
        show(headline, detail, std::move(notes));
        while (!cancelled()) std::this_thread::sleep_for(std::chrono::milliseconds(30));
    }

private:
    static constexpr unsigned kWidth = 512, kHeight = 240;

    void open() {
        if (window_) return;
        window_.emplace("Army Men 3D - online", settings_, false);
        draw();
    }

    void text(const std::string& line, unsigned y, int scale, std::uint16_t color) {
        using namespace am3d::platform;
        const unsigned width = unsigned(line.size()) * kGlyphAdvance * unsigned(scale);
        unsigned x = width < kWidth ? (kWidth - width) / 2 : 0;
        for (const char c : line) {
            if (const std::uint8_t* rows = glyph_rows(c)) {
                for (int row = 0; row < kGlyphHeight; ++row)
                    for (int col = 0; col < kGlyphWidth; ++col)
                        if (rows[row] >> (kGlyphWidth - 1 - col) & 1)
                            for (int dy = 0; dy < scale; ++dy)
                                for (int dx = 0; dx < scale; ++dx) {
                                    const unsigned px = x + unsigned(col * scale + dx);
                                    const unsigned py = y + unsigned(row * scale + dy);
                                    if (px < kWidth && py < kHeight) vram_.write_pixel(px, py, color);
                                }
            }
            x += kGlyphAdvance * unsigned(scale);
        }
    }

    void draw() {
        // 15-bit colors, red in the low bits: the launcher's green panel.
        constexpr std::uint16_t panel = (6u << 10) | (6u << 5) | 4u, white = 0x7fffu, gray = 0x5294u;
        for (unsigned y = 0; y < kHeight; ++y)
            for (unsigned x = 0; x < kWidth; ++x) vram_.write_pixel(x, y, panel);
        text(headline_, 50, 3, white);
        // A long detail, such as a join link, drops to the small letters.
        const bool fits = detail_.size() * am3d::platform::kGlyphAdvance * 2 <= kWidth;
        text(detail_, 95, fits ? 2 : 1, white);
        unsigned y = 125;
        for (const auto& note : notes_) {
            text(note, y, 1, white);
            y += 12;
        }
        text("ESC OR TRIANGLE TO GO BACK", 205, 2, gray);
    }

    const am3d::platform::HostSettings& settings_;
    bool hidden_;
    std::string headline_, detail_;
    std::vector<std::string> notes_;
    std::uint16_t pressed_ = 0;
    bool copy_key_ = false;
    bool home_key_ = false;
    std::optional<am3d::platform::SdlPlatform> window_;
    am3d::platform::FillVram vram_;
};

std::string env_text(const char* name, const char* fallback = "") {
    const char* value = std::getenv(name);
    return value ? value : fallback;
}

std::vector<std::string> split_words(const std::string& text) {
    std::vector<std::string> words;
    std::string word;
    for (const char c : text + " ") {
        if (c != ' ') {
            word += c;
        } else if (!word.empty()) {
            words.push_back(word);
            word.clear();
        }
    }
    return words;
}

// What a waiting player is told when the relay turned the link away.
std::string relay_refusal(char reply, const std::string& other_build) {
    switch (reply) {
    case am3d::net::kRelayBadToken: return "THAT LINK IS FROM AN OLDER GAME. ASK FOR A NEW ONE.";
    case am3d::net::kRelayBusy: return "THAT GAME ALREADY HAS A PLAYER 2.";
    case am3d::net::kRelayOtherBuild:
        return "PLAYER 1 RUNS " + other_build + ", YOU RUN " + env_text("AM3D_BUILD", "DEV") + ".";
    case 0: return "NO ANSWER FROM THAT LINK. TRYING AGAIN.";
    default: return "THAT LINK DID NOT WORK.";
    }
}

// Internet play through the relay (components/net/relay.hpp). Host game
// starts the relay, shows the join link and copies it. Join game reads the
// link from the clipboard. Returns the connection once both players are
// there, -1 after a failure shown on the screen, or -2 when the player went
// back.
int connect_by_relay(bool host, PeerWait& wait, bool hidden, std::unique_ptr<am3d::net::RelayProcess>& relay) {
    using namespace am3d::net;
    using clock = std::chrono::steady_clock;
    const std::string build = env_text("AM3D_BUILD", "dev");
    RelayLink link;
    int fd = -1;
    if (host) {
        const std::filesystem::path exe = env_text("AM3D_RELAY");
        std::error_code error;
        if (exe.empty() || !std::filesystem::exists(exe, error)) {
            wait.fail("CANNOT HOST", "THE RELAY PROGRAM IS MISSING");
            return -1;
        }
        const auto status_path = std::filesystem::temp_directory_path(error) / ("am3d-relay-" + make_token() + ".txt");
        std::vector<std::string> args = {"--status", status_path.string()};
        for (auto& word : split_words(env_text("AM3D_RELAY_ARGS"))) args.push_back(std::move(word));
        relay = std::make_unique<RelayProcess>();
        wait.show("SETTING UP ONLINE", "ASKING YOUR ROUTER TO OPEN A PORT");
        if (!relay->start(exe, args)) {
            wait.fail("CANNOT HOST", "THE RELAY PROGRAM DID NOT START");
            return -1;
        }
        RelayStatus status;
        // Long enough to answer the Windows firewall question first.
        const auto give_up = clock::now() + std::chrono::seconds(120);
        while (!status.written) {
            if (wait.cancelled()) return -2;
            std::this_thread::sleep_for(std::chrono::milliseconds(30));
            status = read_relay_status(status_path);
            if (!status.written && (!relay->running() || clock::now() > give_up)) break;
        }
        std::filesystem::remove(status_path, error);
        const auto parsed = parse_link(status.link);
        if (!status.error.empty() || !parsed || status.local_port == 0 || status.local_port > 65535) {
            wait.fail("CANNOT HOST", status.error.empty() ? "THE RELAY DID NOT START" : status.error);
            return -1;
        }
        link = *parsed;
        std::cout << "online: link " << status.link << std::endl;
        const bool copied = wait.copy(status.link);
        std::vector<std::string> notes;
        if (status.lan_only) notes.push_back(status.note);
        const std::size_t copied_line = notes.size();
        notes.push_back(copied ? "THE LINK IS COPIED. SEND IT TO PLAYER 2." : "SEND THIS LINK TO PLAYER 2.");
        notes.push_back("THEY COPY IT, THEN CHOOSE JOIN GAME.");
        notes.push_back("SELECT OR C COPIES IT AGAIN.");
        // Routers often do not loop the public address back inside, so a
        // player on this network needs the home link.
        const bool home = !status.lan_only && !status.home_link.empty() && status.home_link != status.link;
        if (home) {
            notes.push_back("SAME NETWORK AS YOU? SQUARE OR H COPIES THIS ONE:");
            notes.push_back(status.home_link);
        }
        wait.show("WAITING FOR PLAYER 2", status.link, notes);
        // The host's own game reaches the relay on this computer.
        const RelayLink local{"127.0.0.1", std::uint16_t(status.local_port), link.token};
        char reply = 0;
        fd = relay_connect(local, RelayRole::host, build, 5000, &reply);
        if (fd < 0) {
            wait.fail("CANNOT HOST", "THE RELAY DID NOT ACCEPT THIS GAME");
            return -1;
        }
        for (;;) {
            const int paired = relay_wait_paired(fd, 30);
            if (paired == 1) break;
            if (paired < 0) {
                lockstep_close(fd);
                wait.fail("CANNOT HOST", "THE RELAY STOPPED");
                return -1;
            }
            if (wait.cancelled()) {
                lockstep_close(fd);
                return -2;
            }
            if (wait.copy_asked() && wait.copy(status.link)) {
                notes[copied_line] = "THE LINK IS COPIED. SEND IT TO PLAYER 2.";
                wait.show("WAITING FOR PLAYER 2", status.link, notes);
            }
            if (home && wait.home_copy_asked() && wait.copy(status.home_link)) {
                notes[copied_line] = "THE SAME NETWORK LINK IS COPIED.";
                wait.show("WAITING FOR PLAYER 2", status.link, notes);
            }
        }
        return fd;
    }

    // Join: the link comes from the clipboard. Tests hand it over in a file.
    const std::filesystem::path link_file = env_text("AM3D_LOCKSTEP_LINK_FILE");
    std::string last_tried;
    auto next_try = clock::now();
    const auto give_up = clock::now() + std::chrono::seconds(60);
    std::vector<std::string> notes = {"COPY THE LINK PLAYER 1 SENT YOU.", "IT IS READ FROM THE CLIPBOARD."};
    wait.show("JOIN A GAME", "WAITING FOR A LINK", notes);
    for (;;) {
        if (wait.cancelled()) return -2;
        if (hidden && clock::now() > give_up) {
            std::cerr << "online: no link arrived\n";
            return -1;
        }
        std::string text;
        if (!link_file.empty()) {
            std::ifstream in(link_file);
            std::getline(in, text);
        } else {
            text = wait.paste();
        }
        const auto parsed = parse_link(text);
        const std::string candidate = parsed ? format_link(*parsed) : std::string();
        // A new link is tried at once; the same one again every 3 seconds.
        if (!parsed || (candidate == last_tried && clock::now() < next_try)) {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            continue;
        }
        last_tried = candidate;
        next_try = clock::now() + std::chrono::seconds(3);
        wait.show("JOINING PLAYER 1", parsed->host + ":" + std::to_string(parsed->port));
        wait.cancelled();
        char reply = 0;
        std::string other_build;
        fd = relay_connect(*parsed, RelayRole::join, build, 3000, &reply, &other_build);
        if (fd >= 0) {
            link = *parsed;
            break;
        }
        std::cerr << "online: " << candidate << " refused (" << (reply ? reply : '-') << ")\n";
        wait.show("JOIN A GAME", "WAITING FOR A LINK", {relay_refusal(reply, other_build), notes[0], notes[1]});
    }
    wait.show("JOINING PLAYER 1", link.host + ":" + std::to_string(link.port), {"CONNECTED. STARTING THE MATCH."});
    for (;;) {
        const int paired = relay_wait_paired(fd, 30);
        if (paired == 1) return fd;
        if (paired < 0 || wait.cancelled()) {
            lockstep_close(fd);
            if (paired < 0) wait.fail("CANNOT JOIN", "PLAYER 1 LEFT");
            return paired < 0 ? -1 : -2;
        }
    }
}

// Tells the players why their games cannot play each other.
std::string handshake_problem(int result, std::uint32_t local_version, std::uint32_t remote_version) {
    using namespace am3d::net;
    if (result == 1) return "YOUR GAME FILES OR MODS DIFFER FROM THE OTHER PLAYER'S.";
    if (result == 3) return "THE TWO GAMES CHOSE DIFFERENT MAPS.";
    if (result != 2) return "THE CONNECTION WAS LOST.";
    if (lockstep_version_speed(local_version) != lockstep_version_speed(remote_version))
        return "SET THE SAME SPEED IN SETTINGS ON BOTH COMPUTERS.";
    if (lockstep_version_delay(local_version) != lockstep_version_delay(remote_version))
        return "THE TWO GAMES USE A DIFFERENT INPUT DELAY.";
    if (lockstep_version_protocol(local_version) != lockstep_version_protocol(remote_version))
        return "SET THE SAME FULL_VIEW ON BOTH COMPUTERS, OR UPDATE BOTH.";
    return "THE TWO GAMES DO NOT MATCH.";
}

}  // namespace

int am3d::recomp::run_translated_session(const std::string& title, bool hidden,
                                         std::uint64_t frame_limit, bool capture,
                                         const std::filesystem::path& exe_path,
                                         const am3d::platform::HostSettings& settings,
                                         OnlineChoice* online) {
    using namespace am3d::recomp::detail;
    using am3d::platform::FillVram;
    using am3d::platform::SdlPlatform;

    std::vector<uint16_t> input_tape;
    std::vector<uint16_t> input_tape2;
    if (const char *pads_path = std::getenv("AM3D_RECOMP_INPUT_PADS")) {
        if (std::getenv("AM3D_RECOMP_INPUT_TAPE") || std::getenv("AM3D_RECOMP_INPUT_TAPE2")) {
            throw std::invalid_argument(
                "AM3D_RECOMP_INPUT_PADS cannot combine with AM3D_RECOMP_INPUT_TAPE");
        }
        const auto frames_in = load_two_pad_tape(std::filesystem::u8path(pads_path));
        input_tape.reserve(frames_in.size());
        input_tape2.reserve(frames_in.size());
        for (const auto& frame : frames_in) {
            input_tape.push_back(frame.pad1);
            input_tape2.push_back(frame.pad2);
        }
    } else {
        if (std::getenv("AM3D_RECOMP_INPUT_TAPE")) {
            input_tape = load_pad_tape(std::filesystem::u8path(std::getenv("AM3D_RECOMP_INPUT_TAPE")));
        }
        if (std::getenv("AM3D_RECOMP_INPUT_TAPE2")) {
            input_tape2 = load_pad_tape(std::filesystem::u8path(std::getenv("AM3D_RECOMP_INPUT_TAPE2")));
        }
    }
    if (!input_tape.empty()) {
        if (frame_limit == 0) frame_limit = input_tape.size();
        if (frame_limit > input_tape.size()) {
            throw std::invalid_argument("input tape ends before the requested frame count");
        }
    }
    if (!input_tape2.empty() && frame_limit > input_tape2.size()) {
        throw std::invalid_argument("second input tape ends before the requested frame count");
    }
    // Game speed, see docs/research/re/cpu-speed.md. Play in a window uses
    // [game] speed. A replay runs at the speed it was recorded at, from
    // TAPE.speed, else at 100 like every other hidden run. AM3D_SPEED wins.
    const char *replay = std::getenv("AM3D_RECOMP_INPUT_PADS");
    if (!replay) replay = std::getenv("AM3D_RECOMP_INPUT_TAPE");
    const bool live = !replay && !std::getenv("AM3D_RECOMP_CONTROL_STATE") && !hidden;
    std::uint32_t speed = live ? std::uint32_t(settings.game.speed) : 100u;
    if (const std::uint32_t recorded = tape_speed(replay)) speed = recorded;
    if (const char *speed_env = std::getenv("AM3D_SPEED")) {
        unsigned wanted = 0;
        const auto parsed = std::from_chars(speed_env, speed_env + std::strlen(speed_env), wanted);
        if (parsed.ec != std::errc{} || wanted < 100u || wanted > 200u)
            throw std::invalid_argument("AM3D_SPEED must be 100 to 200");
        speed = wanted;
    }
    if (speed != 100u) std::cerr << "speed: " << speed << " percent\n";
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
        trace << "frame\tconnected\tbuttons\tbuttons2\tpc";
        for (const auto address : watch) trace << '\t' << std::hex << std::setw(8) << std::setfill('0') << address;
        trace << '\n';
    }
    std::ofstream record_pads;
    if (const char *path = std::getenv("AM3D_RECOMP_RECORD_PADS")) {
        record_pads.exceptions(std::ios::failbit | std::ios::badbit);
        record_pads.open(std::filesystem::u8path(path), std::ios::binary | std::ios::trunc);
        // The speed goes beside the tape, so the replay runs at it.
        const auto speed_path = std::filesystem::u8path(std::string(path) + ".speed");
        std::error_code ignored;
        if (speed == 100u) std::filesystem::remove(speed_path, ignored);
        else std::ofstream(speed_path, std::ios::binary | std::ios::trunc) << speed << '\n';
    }
    // An external controller chooses both pads from the watched words.
    // Each frame the session writes "frame word..." to CONTROL_STATE,
    // then reads "pad1 pad2" from CONTROL_PADS. End of input stops the
    // session. The original update still owns all game state.
    const char *control_state_path = std::getenv("AM3D_RECOMP_CONTROL_STATE");
    const char *control_pads_path = std::getenv("AM3D_RECOMP_CONTROL_PADS");
    if ((control_state_path == nullptr) != (control_pads_path == nullptr)) {
        throw std::invalid_argument(
            "AM3D_RECOMP_CONTROL_STATE and AM3D_RECOMP_CONTROL_PADS go together");
    }
    const bool controlled = control_state_path != nullptr;
    if (controlled && !input_tape.empty()) {
        throw std::invalid_argument("an external controller cannot combine with an input tape");
    }
    // fgets returns at each line. A buffered ifstream waits for a full
    // block when the pads come through a pipe.
    std::ofstream control_state;
    std::unique_ptr<std::FILE, int (*)(std::FILE *)> control_pads(nullptr, std::fclose);
    if (controlled) {
        control_state.open(std::filesystem::u8path(control_state_path), std::ios::binary);
        control_pads.reset(std::fopen(control_pads_path, "rb"));
        if (!control_state || !control_pads) {
            throw std::runtime_error("could not open the external controller files");
        }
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
    // CD audio tracks come from the cue. Without it the game is silent.
    if (const char* cue = std::getenv("AM3D_RECOMP_CUE")) {
        if (!am3d::recomp::detail::mount_cd_audio(std::filesystem::u8path(cue)))
            std::cerr << "sound: could not read the CD audio tracks from " << cue << '\n';
    }

    // Online full view, see full_view.hpp. It needs a slot to show.
    const char *full_view_env = std::getenv("AM3D_FULL_VIEW");
    const bool full_view_wanted = full_view_env && std::strcmp(full_view_env, "1") == 0;
    // Internet play goes through the relay; LISTEN and CONNECT are the
    // direct link the tools use on one computer.
    const std::string relay_side = env_text("AM3D_LOCKSTEP_RELAY");
    const bool by_relay = relay_side == "host" || relay_side == "join";
    const bool lockstep_wanted =
        by_relay || std::getenv("AM3D_LOCKSTEP_LISTEN") || std::getenv("AM3D_LOCKSTEP_CONNECT");
    const bool slot_given = std::getenv("AM3D_LOCAL_SLOT") != nullptr;
    const bool full_view = full_view_wanted && (lockstep_wanted || slot_given);
    // Over the internet a pad is applied a few frames after it is read, so
    // a round trip does not stall every frame. AM3D_LOCKSTEP_DELAY sets
    // another delay for tests.
    unsigned lockstep_delay = by_relay ? am3d::net::kLockstepInternetDelay : 0u;
    if (const char* delay_env = std::getenv("AM3D_LOCKSTEP_DELAY")) {
        unsigned value = 0;
        const auto parsed = std::from_chars(delay_env, delay_env + std::strlen(delay_env), value);
        if (parsed.ec != std::errc{} || parsed.ptr != delay_env + std::strlen(delay_env) ||
            value > am3d::net::kLockstepMaxDelay) {
            std::cerr << "invalid AM3D_LOCKSTEP_DELAY\n";
            return 2;
        }
        lockstep_delay = value;
    }
    // Another speed or delay changes the game's timing, so both are part of
    // the version.
    const std::uint32_t lockstep_version = am3d::net::lockstep_version(
        full_view ? am3d::net::kLockstepFullViewVersion : am3d::net::kLockstepVersion, lockstep_delay, speed);
    std::unique_ptr<am3d::net::RelayProcess> relay_process;

    int lockstep_fd = -1;
    bool lockstep_host = false;
    // The two-player map index, from 0. "any" takes the host's map.
    std::uint32_t lockstep_map = 0;
    if (const char *map_env = std::getenv("AM3D_LOCKSTEP_MAP")) {
        if (std::strcmp(map_env, "any") == 0) {
            lockstep_map = am3d::net::kLockstepAnyMap;
        } else {
            const auto parsed = std::from_chars(map_env, map_env + std::strlen(map_env), lockstep_map);
            if (parsed.ec != std::errc{} || parsed.ptr != map_env + std::strlen(map_env) ||
                lockstep_map >= kTwoPlayerMaps) {
                std::cerr << "invalid AM3D_LOCKSTEP_MAP\n";
                return 2;
            }
        }
    }
    const auto handshake_fail = [](int result, const char *side) {
        if (result == 1) std::cerr << "lockstep gameplay hash mismatch\n";
        else if (result == 2)
            std::cerr << "lockstep version mismatch (both players need the same build, full_view and speed)\n";
        else if (result == 3) std::cerr << "lockstep map mismatch\n";
        else std::cerr << "lockstep " << side << " handshake failed\n";
    };
    if (by_relay) {
        const char *hash_hex = std::getenv("AM3D_LOCKSTEP_HASH");
        std::uint8_t local_hash[32];
        std::uint8_t remote_hash[32];
        if (!hash_hex || !parse_hash_hex(hash_hex, local_hash)) {
            std::cerr << "invalid AM3D_LOCKSTEP_HASH\n";
            return 2;
        }
        lockstep_host = relay_side == "host";
        PeerWait wait(settings, hidden, lockstep_host ? "SETTING UP ONLINE" : "JOIN A GAME", "");
        lockstep_fd = connect_by_relay(lockstep_host, wait, hidden, relay_process);
        if (lockstep_fd == -2 || (lockstep_fd < 0 && !hidden)) {
            if (online) *online = OnlineChoice::cancelled;
            return 0;
        }
        std::uint32_t remote_version = 0;
        const int compared =
            lockstep_fd < 0 ? -1
                            : am3d::net::lockstep_handshake_map(lockstep_fd, lockstep_version, &lockstep_map,
                                                               local_hash, remote_hash, &remote_version);
        if (compared != 0 || lockstep_map >= kTwoPlayerMaps) {
            am3d::net::lockstep_close(lockstep_fd);
            handshake_fail(compared, relay_side.c_str());
            wait.fail("CANNOT START THE MATCH", handshake_problem(compared, lockstep_version, remote_version));
            if (hidden) return 2;
            if (online) *online = OnlineChoice::cancelled;
            return 0;
        }
        std::cout << "online: connected, input delay " << lockstep_delay << " frames" << std::endl;
    } else if (const char *listen = std::getenv("AM3D_LOCKSTEP_LISTEN")) {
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
        PeerWait wait(settings, hidden, "WAITING FOR PLAYER 2", std::string("HOSTING ON ") + listen);
        while (listen_fd >= 0) {
            lockstep_fd = am3d::net::lockstep_accept_wait(listen_fd, 50);
            if (lockstep_fd != -2) break;
            if (wait.cancelled()) {
                am3d::net::lockstep_close(listen_fd);
                if (online) *online = OnlineChoice::cancelled;
                return 0;
            }
        }
        am3d::net::lockstep_close(listen_fd);
        const int compared =
            lockstep_fd < 0
                ? -1
                : am3d::net::lockstep_handshake_map(lockstep_fd, lockstep_version, &lockstep_map,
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
        // The host may still be in its menus. A window keeps trying until the
        // player goes back. A hidden run tries for 30 seconds.
        PeerWait wait(settings, hidden, "JOINING PLAYER 1", std::string("AT ") + peer);
        const auto give_up = std::chrono::steady_clock::now() + std::chrono::seconds(30);
        while (true) {
            lockstep_fd = am3d::net::lockstep_connect_wait(host.c_str(), port, 250);
            if (lockstep_fd >= 0) break;
            if (hidden && std::chrono::steady_clock::now() >= give_up) break;
            bool back = false;
            for (int step = 0; step < 5 && !back; ++step) {
                back = wait.cancelled();
                if (!back) std::this_thread::sleep_for(std::chrono::milliseconds(50));
            }
            if (back) {
                if (online) *online = OnlineChoice::cancelled;
                return 0;
            }
        }
        const int compared =
            lockstep_fd < 0
                ? -1
                : am3d::net::lockstep_handshake_map(lockstep_fd, lockstep_version, &lockstep_map,
                                                local_hash, remote_hash);
        if (compared != 0) {
            am3d::net::lockstep_close(lockstep_fd);
            handshake_fail(compared, "connect");
            return 2;
        }
        if (lockstep_map >= kTwoPlayerMaps) {
            am3d::net::lockstep_close(lockstep_fd);
            std::cerr << "lockstep host sent map " << lockstep_map << '\n';
            return 2;
        }
    }

    // The pads each frame, delayed as the handshake agreed.
    std::optional<am3d::net::LockstepPads> lockstep_pads;
    if (lockstep_fd >= 0) lockstep_pads.emplace(lockstep_fd, lockstep_delay);

    unsigned local_slot = 0xffffffffu;
    if (const char *slot_env = std::getenv("AM3D_LOCAL_SLOT")) {
        unsigned slot = 0;
        const auto parsed = std::from_chars(slot_env, slot_env + std::strlen(slot_env), slot);
        if (parsed.ec != std::errc{} || parsed.ptr != slot_env + std::strlen(slot_env) ||
            slot > 1u) {
            std::cerr << "invalid AM3D_LOCAL_SLOT\n";
            return 2;
        }
        local_slot = slot;
    } else if (lockstep_fd >= 0) {
        local_slot = lockstep_host ? 0u : 1u;
    }

    auto config = program_runtime_config();
    if (const char *two_player = std::getenv("AM3D_TWO_PLAYER")) {
        config.two_player = two_player[0] == '1' && two_player[1] == '\0';
    }
    if (const char *frontend = std::getenv("AM3D_FRONTEND")) {
        config.frontend = frontend[0] == '1' && frontend[1] == '\0';
    }
    if (full_view && local_slot <= 1u) {
        config.full_view = true;
        config.shown_view = static_cast<int>(local_slot);
    }
    // The direct two-player entry plays this map. Without a peer, "any" is map 1.
    if (lockstep_map < kTwoPlayerMaps) config.two_player_map = lockstep_map;
    // A full view fills the display. The split screen shows its half.
    const unsigned split_slot = config.full_view ? 0xffffffffu : local_slot;
    // The Online entry. AM3D_ONLINE_MENU=0 keeps the original 2 Players menu.
    static std::vector<Override> overrides;
    overrides.assign(config.overrides, config.overrides + config.override_count);
    const char *online_menu_env = std::getenv("AM3D_ONLINE_MENU");
    if (online && config.frontend && !(online_menu_env && std::strcmp(online_menu_env, "0") == 0)) {
        if (install_online_menu(ram)) {
            std::size_t count = 0;
            const Override *added = online_menu_overrides(&count);
            overrides.insert(overrides.end(), added, added + count);
        } else {
            std::cerr << "online entry skipped: the 2 Players menu is not the USA layout\n";
        }
    }
    config.overrides = overrides.data();
    config.override_count = overrides.size();
    config.host_paced_vsync = true;
    config.cpu_speed_percent = speed;

    // The frontend reads the pad, so host pacing starts at its entry.
    config.host_pacing_entry = config.frontend ? 0x8005d374u : 0x80023c18u;
    config.trace_gpu_display = true;
    config.instruction_limit = 0;
    config.dispatch_limit = 256;
    if (const char *span_log = std::getenv("AM3D_RECOMP_SPAN_LOG")) {
        config.span_log_path = span_log;
    }
    if (const char *gte_trace = std::getenv("AM3D_RECOMP_GTE_TRACE")) {
        config.gte_trace_path = gte_trace;
        const char *first = std::getenv("AM3D_RECOMP_GTE_TRACE_FIRST");
        const char *lists = std::getenv("AM3D_RECOMP_GTE_TRACE_LISTS");
        config.gte_trace_first = first ? unsigned(std::strtoul(first, nullptr, 10)) : 0u;
        config.gte_trace_lists = lists ? unsigned(std::strtoul(lists, nullptr, 10)) : 4u;
    }
    // Frame blending needs each frame's projections. Hidden runs (tests,
    // replays, captures) present nothing, so they skip it.
    const bool blending = !hidden && settings.video.interpolate;
    config.record_projections = blending;
    configure_runtime(config);
    active_cpu = &cpu;
    strict_missing = 1;
    scratch_on = 1;
    have_jump = 1;

    // Hidden runs make no sound. The sink is set before the guest starts
    // and cleared after it stops.
    std::optional<HostAudio> audio;
    if (!hidden) audio.emplace();
    std::thread guest([&] {
        if (setjmp(stop_jump) == 0) am3d_dispatch(&cpu, cpu.pc);
        mark_host_guest_stopped();
    });

    int status = 0;
    std::uint64_t frames = 0;
    std::uint64_t gp0_words_drawn = 0;
    std::size_t gp0_skipped = 0;
    std::size_t gp0_leftover = 0;
    std::size_t max_drawn = 0;
    std::size_t scene_gp0_count = 0;
    am3d::platform::GpuDisplay shown;
    try {
        SdlPlatform window(title.c_str(), settings, hidden);
        FillVram vram;
        FillVram last_start;
        FillVram scene_start;
        std::vector<std::uint32_t> last_gp0;
        std::vector<std::uint32_t> scene_gp0;
        std::vector<am3d::platform::GpuControlWrite> last_gp1;
        std::vector<am3d::platform::GpuControlWrite> scene_gp1;
        std::vector<std::uint32_t> gp0_sizes;
        std::uint64_t scene_frame = 0;
        bool have_last_start = false;
        bool have_scene_start = false;
        am3d::platform::Gp0RasterContext gp0;
        am3d::platform::GpuDisplay view;
        const char *capture_dir_env = std::getenv("AM3D_RECOMP_CAPTURE_DIR");
        const bool do_capture = capture || capture_dir_env != nullptr;
        const auto await_guest = [&] {
            while (!wait_host_frame_boundary(10)) {
                if (window.pump()) return false;
            }
            return !host_guest_stopped();
        };

        // Presentation. The guest still gets one credit and one pad word
        // per VBlank, paced at 60 per second of wall time. Between
        // credits the window may draw up to settings.video.fps pictures.
        // With blending, each picture is the latest game frame B with its
        // projected screen positions moved back toward frame A. The game
        // shows B only at its next flip, so the blend from A to B fills
        // the time B would otherwise wait, without adding a frame of lag.
        using Clock = std::chrono::steady_clock;
        const auto vblank_period = std::chrono::nanoseconds(16683333);
        const auto present_period = std::chrono::nanoseconds(1000000000LL / settings.video.fps);
        Clock::time_point next_vblank{};
        bool paced = false;
        // Where the picture being drawn falls in its VBlank, 0 to 1.
        double picture_phase = 0.0;
        struct GameFrame {
            FillVram before;
            am3d::platform::Gp0RasterContext context;
            std::vector<std::uint32_t> words;
            std::vector<am3d::platform::GpuControlWrite> controls;
            std::vector<am3d::platform::GteProjection> projections;
            am3d::platform::GpuDisplay region;  // the buffer this frame drew
            am3d::platform::Gp0Coverage coverage;  // which command drew each pixel
            std::uint64_t vblank = 0;  // VBlank when the frame became whole
            bool flipped = false;      // its first batch flipped the display
            unsigned batches = 1;      // GP0 batches joined into this picture
            std::bitset<512> rows;     // rows its batches drew, see batch_draw_rows
        };
        std::optional<GameFrame> frame_a, frame_b;
        // A picture whose batches do not yet cover its buffer.
        std::optional<GameFrame> partial;
        // Full view: the buffer and projections of the picture view 0
        // started, for view 1's list.
        am3d::platform::GpuDisplay full_view_region;
        std::vector<am3d::platform::GteProjection> full_view_projections;
        am3d::platform::FrameBlend blend;
        bool have_blend = false;
        std::uint64_t blend_frame = 0;  // VBlank when frame B arrived
        std::vector<std::uint32_t> blended_words;
        FillVram blended;
        am3d::platform::Gp0Coverage blended_coverage;
        bool closed = false;
        // Seconds one blended picture took, smoothed. A picture that would
        // not finish before the next VBlank shows B as drawn instead, so
        // a slow host never slows the game.
        double blend_cost = 0.0;
        const auto present_blended = [&](Clock::time_point now) {
            const auto region = split_slot <= 1u
                                    ? am3d::platform::local_slot_display(frame_b->region, split_slot)
                                    : frame_b->region;
            // Time counts in VBlanks and pictures, not in when the host
            // happened to receive a frame or start a picture. Both jitter,
            // and uneven steps shake the screen. B arrived at the start of
            // a VBlank and is shown at t = 0. It moves evenly to t = 1 over
            // as many VBlanks as A took to become B.
            const double span = double(frame_b->vblank - frame_a->vblank);
            const double t = span > 0.0 ? (double(frames - frame_b->vblank - 1) + picture_phase) / span : 1.0;
            const auto cost = std::chrono::duration_cast<Clock::duration>(std::chrono::duration<double>(blend_cost));
            if (t >= 1.0) {
                // VRAM still holds B in that buffer until the next batch.
                window.present(vram, region.x, region.y, region.width, region.height);
                return;
            }
            if (now + cost >= next_vblank) {
                // No time for a blended picture. B is a whole step ahead,
                // and the next picture would move back from it. Until
                // halfway, show A, which VRAM still holds in the other
                // buffer, so the picture never moves backward. Let the
                // estimate decay so one slow picture does not stop
                // blending for good.
                const auto a_region = split_slot <= 1u
                                          ? am3d::platform::local_slot_display(frame_a->region, split_slot)
                                          : frame_a->region;
                // A's view is only usable when it is another buffer of the
                // same size. Before the game shows a scene it can be empty.
                // A part drawn next picture may already be over A's buffer.
                const bool show_a = !partial && t < 0.5 && (a_region.x != region.x || a_region.y != region.y) &&
                                    a_region.width == region.width && a_region.height == region.height;
                const auto& late = show_a ? a_region : region;
                window.present(vram, late.x, late.y, late.width, late.height);
                blend_cost *= 0.9;
                return;
            }
            am3d::platform::apply_frame_blend(blend, t, blended_words);
            blended = frame_b->before;
            auto context = frame_b->context;
            am3d::platform::rasterize_gp0_stream(blended, blended_words, frame_b->controls, &context,
                                                 &blended_coverage);
            am3d::platform::close_blend_cracks(blended, blended_coverage, frame_b->coverage, frame_b->region);
            window.present(blended, region.x, region.y, region.width, region.height);
            const double took = std::chrono::duration<double>(Clock::now() - now).count();
            blend_cost = blend_cost == 0.0 ? took : blend_cost * 0.75 + took * 0.25;
        };
        // Present until the next VBlank is due. Returns false when the
        // window closed.
        const auto present_until_next_vblank = [&](const std::function<void(Clock::time_point)> &draw) {
            const auto start = Clock::now();
            if (!paced || next_vblank < start - vblank_period * 4) next_vblank = start;
            paced = true;
            next_vblank += vblank_period;
            for (int picture = 0;; ++picture) {
                const auto now = Clock::now();
                picture_phase = std::min(1.0, double(picture) * present_period.count() / vblank_period.count());
                draw(now);
                if (window.pump()) return false;
                const auto next_picture = now + present_period;
                if (next_picture >= next_vblank) break;
                std::this_thread::sleep_until(next_picture);
            }
            std::this_thread::sleep_until(next_vblank);
            return true;
        };
        while ((frame_limit == 0 || frames < frame_limit) && !host_guest_stopped()) {
            if (!await_guest()) break;
            if (online && online_menu_choice() != OnlineChoice::none) {
                *online = online_menu_choice();
                break;
            }
            const auto pad = window.poll();
            if (pad.quit) break;
            std::uint16_t control_pad1 = 0xffff;
            std::uint16_t control_pad2 = 0xffff;
            if (controlled) {
                control_state << std::hex << frames;
                for (const auto address : watch) control_state << ' ' << guest_word(address);
                control_state << '\n' << std::flush;
                char line[64];
                unsigned word1 = 0;
                unsigned word2 = 0;
                if (!std::fgets(line, sizeof line, control_pads.get()) ||
                    std::sscanf(line, "%x %x", &word1, &word2) != 2 || word1 > 0xffffu ||
                    word2 > 0xffffu) {
                    break;
                }
                control_pad1 = static_cast<std::uint16_t>(word1);
                control_pad2 = static_cast<std::uint16_t>(word2);
            }
            const bool connected = controlled || !input_tape.empty() || pad.connected;
            const auto buttons = controlled           ? control_pad1
                                 : input_tape.empty() ? pad.buttons
                                                      : uint16_t(input_tape[frames]);
            std::uint16_t applied1 = buttons;
            std::uint16_t applied2 = 0xffff;
            bool apply_pad2 = false;
            if (lockstep_pads) {
                std::uint16_t mine = 0xffff;
                std::uint16_t theirs = 0xffff;
                if (lockstep_pads->exchange(buttons, &mine, &theirs) != 0) {
                    std::cerr << "lockstep disconnect\n";
                    status = 2;
                    break;
                }
                applied1 = lockstep_host ? mine : theirs;
                applied2 = lockstep_host ? theirs : mine;
                apply_pad2 = true;
            } else if (config.two_player) {
                applied2 = controlled           ? control_pad2
                           : input_tape2.empty() ? uint16_t(0xffff)
                                                 : uint16_t(input_tape2[frames]);
                // One person with one controller: the controller drives
                // pad 1 and the keyboard and mouse drive pad 2.
                if (!controlled && input_tape.empty() && pad.has_controller) {
                    applied1 = pad.controller;
                    applied2 = pad.keyboard;
                }
                apply_pad2 = true;
            }
            apply_host_pad(connected, applied1);
            if (apply_pad2) apply_host_pad2(true, applied2);
            if (record_pads.is_open()) {
                record_pads << std::hex << std::setw(4) << std::setfill('0') << applied1 << ' '
                            << std::setw(4) << std::setfill('0') << applied2 << '\n';
                record_pads.flush();
            }
            credit_host_vsync(1);
            if (!await_guest()) break;
            if (trace.is_open()) {
                trace << std::dec << frames + 1 << '\t' << connected << '\t' << std::hex
                      << std::setw(4) << std::setfill('0') << applied1 << '\t'
                      << std::setw(4) << std::setfill('0') << applied2 << '\t'
                      << std::setw(8) << cpu.pc;
                for (const auto address : watch) {
                    trace << '\t' << std::setw(8) << guest_word(address);
                }
                trace << '\n';
            }
            if (!gpu_data_words.empty() || !gpu_control_words.empty()) {
                // Key caps for the button glyphs while the player uses the
                // keyboard or mouse. Host picture only (prompt_glyphs.hpp).
                gp0.prompts = window.prompts();
                am3d::recomp::detail::prompt_words_on = gp0.prompts != nullptr;
                gp0.words.swap(am3d::recomp::detail::prompt_words_ready);
                am3d::recomp::detail::prompt_words_ready.clear();
                const bool keep_scene = do_capture && gpu_data_words.size() >= 256u;
                FillVram scene_before;
                if (keep_scene) scene_before = vram;
                const bool new_game_frame = blending && gpu_data_words.size() >= 256u;
                std::optional<GameFrame> game_frame;
                if (new_game_frame) {
                    game_frame.emplace();
                    game_frame->before = vram;
                    game_frame->context = gp0;
                }
                if (do_capture && (frame_limit == 0 || frames + 1 == frame_limit)) {
                    last_start = vram;
                    have_last_start = true;
                }
                const auto stats = am3d::platform::rasterize_gp0_stream(
                    vram, gpu_data_words, gpu_control_words, &gp0,
                    game_frame ? &game_frame->coverage : nullptr);
                const std::size_t drawn = gpu_data_words.size() - stats.leftover;
                gp0_sizes.push_back(static_cast<std::uint32_t>(drawn));
                if (drawn > max_drawn) max_drawn = drawn;
                last_gp0.assign(gpu_data_words.begin(), gpu_data_words.begin() + drawn);
                last_gp1.assign(gpu_control_words.begin(),
                                gpu_control_words.begin() + stats.controls_consumed);
                if (keep_scene && drawn >= 256u) {
                    scene_start = std::move(scene_before);
                    have_scene_start = true;
                    scene_gp0.assign(gpu_data_words.begin(), gpu_data_words.begin() + drawn);
                    scene_gp1.assign(gpu_control_words.begin(),
                                     gpu_control_words.begin() + stats.controls_consumed);
                    scene_frame = frames + 1;
                    scene_gp0_count = scene_gp0.size();
                }
                gpu_data_words.erase(gpu_data_words.begin(), gpu_data_words.begin() + drawn);
                gpu_control_words.erase(gpu_control_words.begin(),
                                         gpu_control_words.begin() + stats.controls_consumed);
                for (auto& control : gpu_control_words) control.gp0_offset -= drawn;
                gp0_words_drawn += drawn;
                gp0_skipped += stats.skipped;
                gp0_leftover = stats.leftover;
                // Full view. Each picture is two scene lists, view 0 then
                // view 1, and a host batch can end inside a picture. The
                // runtime marks where each list starts. The picture this
                // player sees ends with the shown view's list. The other
                // list draws nothing, so the words before that end are
                // the picture.
                std::vector<am3d::recomp::detail::FullViewList> batch_lists;
                while (!full_view_lists.empty() && full_view_lists.front().gp0_offset < drawn) {
                    batch_lists.push_back(std::move(full_view_lists.front()));
                    full_view_lists.erase(full_view_lists.begin());
                }
                for (auto& list : full_view_lists) list.gp0_offset -= drawn;
                const bool full_view_batch = !batch_lists.empty();
                if (full_view_batch) partial.reset();
                for (auto& list : batch_lists) {
                    std::optional<GameFrame> picture;
                    if (list.view == config.shown_view && game_frame) {
                        const std::size_t end = std::min(list.gp0_offset + list.words, last_gp0.size());
                        picture = std::move(game_frame);
                        game_frame.reset();
                        picture->words.assign(last_gp0.begin(), last_gp0.begin() + end);
                        for (const auto& control : last_gp1)
                            if (control.gp0_offset <= end) picture->controls.push_back(control);
                        picture->flipped = true;
                        picture->region = list.view == 0 ? view : full_view_region;
                        picture->projections = list.view == 0 ? list.projections : full_view_projections;
                    }
                    // View 0 starts a picture: the display flips to the
                    // last one and the projections up to here are its.
                    if (list.view == 0) {
                        full_view_region = view;
                        full_view_projections.swap(list.projections);
                    }
                    if (!picture) continue;
                    frame_a = std::move(frame_b);
                    frame_b = std::move(picture);
                    frame_b->vblank = frames;
                    have_blend = false;
                    blend_frame = frames;
                    if (frame_a) {
                        blend = am3d::platform::prepare_frame_blend(
                            frame_b->words, frame_a->projections, frame_b->projections);
                        have_blend = true;
                    }
                }
                if (game_frame && drawn >= 256u && !full_view_batch) {
                    // The batch flips the display to the previous frame,
                    // so this frame drew into the buffer shown before it.
                    const bool flipped = view.enabled && stats.display.enabled &&
                                         (view.x != stats.display.x || view.y != stats.display.y);
                    game_frame->words = last_gp0;
                    game_frame->controls = last_gp1;
                    game_frame->projections.swap(gte_list_projections);
                    gte_list_projections.clear();
                    game_frame->region = view;
                    game_frame->flipped = flipped;
                    const auto rows = am3d::platform::batch_draw_rows(game_frame->words);
                    // A batch that does not flip draws into the buffer that
                    // is not shown, so its drawing area, not the display,
                    // says which picture it continues.
                    const auto buffer_rows = [](const am3d::platform::GpuDisplay& region) {
                        std::bitset<512> covered;
                        for (unsigned y = 0; y < region.height; ++y) covered.set((region.y + y) & 511u);
                        return covered;
                    };
                    const bool same_buffer = partial && !flipped && rows.any() &&
                                             (rows & ~buffer_rows(partial->region)).none();
                    const auto promote = [&] {
                        frame_a = std::move(frame_b);
                        frame_b = std::move(partial);
                        partial.reset();
                        frame_b->vblank = frames;
                        have_blend = false;
                        blend_frame = frames;
                        // A picture drawn in several batches is a split
                        // screen. Its views project the same points to the
                        // same screen range and differ only by the GPU draw
                        // offset, so a point cannot be matched to its view.
                        // It shows as the game displays it.
                        // A full view's pictures blend above.
                        if (frame_b->flipped && frame_b->batches == 1 && frame_a &&
                            !am3d::recomp::full_view_live()) {
                            blend = am3d::platform::prepare_frame_blend(
                                frame_b->words, frame_a->projections, frame_b->projections);
                            have_blend = true;
                        }
                    };
                    if (same_buffer) {
                        // The rest of the picture. It does not blend, so
                        // only its rows count.
                        ++partial->batches;
                    } else {
                        // A picture that never covered its buffer is still
                        // the last one the game drew there.
                        if (partial) promote();
                        partial = std::move(game_frame);
                    }
                    partial->rows |= rows;
                    if ((buffer_rows(partial->region) & ~partial->rows).none()) promote();
                }
                view = stats.display;
            }
            const bool can_show = view.enabled && !view.rgb24 && !view.interlaced &&
                                  view.width != 0 && view.height != 0;
            if (can_show) {
                shown = split_slot <= 1u
                            ? am3d::platform::local_slot_display(view, split_slot)
                            : view;
            }
            ++frames;
            // A game that stops sending scenes (a loading screen) goes
            // back to the plain display.
            if (have_blend && frames - blend_frame > 8u) have_blend = false;
            if (hidden) {
                if (can_show) window.present(vram, shown.x, shown.y, shown.width, shown.height);
            } else if (have_blend && can_show) {
                if (!present_until_next_vblank(present_blended)) closed = true;
            } else {
                bool drawn_once = false;
                const auto draw = [&](Clock::time_point) {
                    if (can_show && !drawn_once)
                        window.present(vram, shown.x, shown.y, shown.width, shown.height);
                    drawn_once = true;
                };
                if (!present_until_next_vblank(draw)) closed = true;
            }
            if (closed) break;
        }
        if (do_capture && view.enabled && view.width != 0 &&
            view.height != 0 && !view.rgb24 && !view.interlaced) {
            const std::filesystem::path dir =
                capture_dir_env ? std::filesystem::u8path(capture_dir_env)
                                : std::filesystem::u8path("build/platform");
            std::filesystem::create_directories(dir);
            window.save_frame((dir / "native_session.bmp").string());
            const auto vram_path = dir / "native_session.vram";
            if (!vram.write_bgr555(vram_path.string().c_str())) {
                throw std::runtime_error("could not write VRAM capture");
            }
            if (have_last_start &&
                !last_start.write_bgr555((dir / "frame-start.vram").string().c_str())) {
                throw std::runtime_error("could not write frame-start VRAM");
            }
            const auto write_gp0 = [&](const char *name, const std::vector<std::uint32_t> &words,
                                       const std::vector<am3d::platform::GpuControlWrite> &controls) {
                if (words.empty()) return;
                std::ofstream gp0_file(dir / name, std::ios::binary);
                gp0_file.write(reinterpret_cast<const char *>(words.data()),
                               static_cast<std::streamsize>(words.size() * 4));
                if (!gp0_file) throw std::runtime_error(std::string("could not write ") + name);
                std::filesystem::path gp1_path(name);
                gp1_path.replace_extension(".gp1");
                std::ofstream gp1_file(dir / gp1_path);
                for (const auto &control : controls) {
                    gp1_file << control.gp0_offset << " 0x" << std::hex << std::setw(8)
                             << std::setfill('0') << control.word << std::dec << '\n';
                }
                if (!gp1_file) throw std::runtime_error("could not write GP1");
            };
            write_gp0("last.gp0", last_gp0, last_gp1);
            write_gp0("scene.gp0", scene_gp0, scene_gp1);
            if (have_scene_start &&
                !scene_start.write_bgr555((dir / "scene-start.vram").string().c_str())) {
                throw std::runtime_error("could not write scene-start VRAM");
            }
            {
                std::ofstream sizes(dir / "gp0-sizes.txt");
                for (const auto n : gp0_sizes) sizes << n << '\n';
            }
            std::ofstream display_log(dir / "display.txt");
            display_log << "gp1_x=" << view.x << " gp1_y=" << view.y
                        << " gp1_w=" << view.width << " gp1_h=" << view.height << '\n';
            display_log << "shown_x=" << shown.x << " shown_y=" << shown.y
                        << " shown_w=" << shown.width << " shown_h=" << shown.height << '\n';
            display_log << "local_slot=";
            if (split_slot <= 1u) display_log << split_slot;
            else if (config.full_view) display_log << "full view " << config.shown_view;
            else display_log << "full";
            display_log << "\nframes=" << frames << " skipped=" << gp0_skipped
                        << " leftover=" << gp0_leftover << " last_gp0=" << last_gp0.size()
                        << " scene_gp0=" << scene_gp0.size() << " scene_frame=" << scene_frame
                        << " max_drawn=" << max_drawn << '\n';
            write_ppm_rect(vram, dir / "display-full.ppm", view.x, view.y, view.width,
                           view.height);
            const auto slot0 = am3d::platform::local_slot_display(view, 0u);
            const auto slot1 = am3d::platform::local_slot_display(view, 1u);
            write_ppm_rect(vram, dir / "display-slot0.ppm", slot0.x, slot0.y, slot0.width,
                           slot0.height);
            write_ppm_rect(vram, dir / "display-slot1.ppm", slot1.x, slot1.y, slot1.width,
                           slot1.height);
        }
        if (trace.is_open()) trace.close();
        if (record_pads.is_open()) record_pads.close();
    } catch (const std::exception& e) {
        std::cerr << "error: " << e.what() << '\n';
        status = 1;
    }
    request_host_stop();
    guest.join();
    am3d::net::lockstep_close(lockstep_fd);
    print_cell_scan();

    const auto entered = [](uint32_t addr) {
        for (int index = 0; index < entered_count; ++index) {
            if (entered_addrs[index] == addr) return 1;
        }
        return 0;
    };
    std::cout << "Native translated: frames=" << frames
              << " gp0=" << gp0_words_drawn + gpu_data_words.size()
              << " skipped=" << gp0_skipped << " leftover=" << gp0_leftover
              << " max_gp0=" << max_drawn << " scene_gp0=" << scene_gp0_count
              << " pc=0x" << std::hex << cpu.pc << std::dec
              << " failures=" << failures
              << " loader=" << entered(0x8004c124u)
              << " frame=" << entered(0x80023c18u)
              << " p2=" << entered(0x8005ecb0u)
              << " cont=" << entered(0x8005e640u)
              << " reset=" << entered(0x800656f4u)
              << " format=" << entered(0x80065b94u)
              << " camset=" << entered(0x80065fb8u)
              << " camslot=" << entered(0x800660c0u)
              << " camobj=" << entered(0x8001ccbcu)
              << " unit=" << entered(0x8004232cu)
              << " turn=" << entered(0x80043d18u)
              << " bind=" << entered(0x800436bcu)
              << " script=" << entered(0x80036ce4u)
              << " stmt=" << entered(0x8003a48cu)
              << " suc=" << entered(0x80041788u)
              << " class=" << entered(0x8004157cu)
              << " idlook=" << entered(0x80038aa0u)
              << " then=" << entered(0x80038be4u)
              << " trig=" << entered(0x800391c4u)
              << " namelook=" << entered(0x800389f8u)
              << " idptr=" << entered(0x80038a60u)
              << " findu=" << entered(0x8004b854u)
              << " setuc=" << entered(0x8004ff70u)
              << " actor=" << entered(0x8003352cu)
              << " cycle=" << entered(0x800343ccu)
              << " swlist=" << entered(0x800439d0u)
              << " pcreate=" << entered(0x80041d20u)
              << " tankai=" << entered(0x80051754u)
              << " tankuc=" << entered(0x80056920u)
              << " tankbig=" << entered(0x800519b4u)
              << " pickup=" << entered(0x80042b04u)
              << " display=" << shown.x << "," << shown.y << "," << shown.width << "x"
              << shown.height;
    if (local_slot <= 1u) {
        std::cout << " slot=" << local_slot;
    }
    std::cout << '\n';
    if (status == 0 && (failures != 0 || unresolved_count != 0)) {
        std::cerr << "translated stop " << stop_kind << " target=0x" << std::hex
                  << stop_target << std::dec << " (" << stop_why << ")\n";
        status = 1;
    }
    return status;
}

