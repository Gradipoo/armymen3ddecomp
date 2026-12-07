// SPDX-License-Identifier: GPL-3.0-or-later
#include "launcher_core.hpp"

#include "fill_vram.hpp"
#include "front_tim.hpp"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <iterator>
#include <memory>

namespace am3d::launcher {
namespace {

std::uint32_t word_at(const std::uint8_t* bytes, std::size_t offset) {
    return std::uint32_t(bytes[offset]) | std::uint32_t(bytes[offset + 1]) << 8 |
           std::uint32_t(bytes[offset + 2]) << 16 | std::uint32_t(bytes[offset + 3]) << 24;
}

// 15-bit PlayStation color to RGBA.
void put_color(std::uint8_t* out, std::uint16_t color) {
    const auto expand = [](unsigned v) { return std::uint8_t(v << 3 | v >> 2); };
    out[0] = expand(color & 31u);
    out[1] = expand(color >> 5 & 31u);
    out[2] = expand(color >> 10 & 31u);
    out[3] = 255;
}

std::string lower(std::string text) {
    for (auto& c : text) c = char(std::tolower(static_cast<unsigned char>(c)));
    return text;
}

}  // namespace

std::optional<Image> decode_menu_background(const std::uint8_t* bytes, std::size_t size) {
    // Header words: kind, then 1, width, height, bytes per pixel.
    constexpr std::size_t header = 20;
    if (!bytes || size < header) return std::nullopt;
    const std::uint32_t width = word_at(bytes, 8);
    const std::uint32_t height = word_at(bytes, 12);
    if (word_at(bytes, 4) != 1 || word_at(bytes, 16) != 2 || width == 0 || height == 0 ||
        width > 1024 || height > 512 || size != header + std::size_t(width) * height * 2)
        return std::nullopt;
    Image image{width, height, std::vector<std::uint8_t>(std::size_t(width) * height * 4)};
    for (std::size_t i = 0; i < std::size_t(width) * height; ++i) {
        const std::uint16_t color = std::uint16_t(bytes[header + 2 * i] | bytes[header + 2 * i + 1] << 8);
        put_color(&image.rgba[i * 4], color);
    }
    return image;
}

std::optional<Image> decode_front_tim(const std::uint8_t* bytes, std::size_t size) {
    auto vram = std::make_unique<platform::FillVram>();
    platform::FrontTim tim;
    if (!bytes || !platform::paint_front_tim(bytes, size, 0, 0, *vram, &tim) || tim.width == 0) return std::nullopt;
    Image image{tim.width, tim.height, std::vector<std::uint8_t>(std::size_t(tim.width) * tim.height * 4)};
    for (unsigned y = 0; y < tim.height; ++y) {
        for (unsigned x = 0; x < tim.width; ++x) {
            const std::uint16_t color = vram->pixel(x, y);
            std::uint8_t* out = &image.rgba[(std::size_t(y) * tim.width + x) * 4];
            put_color(out, color);
            if ((color & 0x7fffu) == 0) out[3] = 0;
        }
    }
    return image;
}

std::vector<std::uint8_t> read_file(const std::filesystem::path& path) {
    std::ifstream in(path, std::ios::binary);
    return in ? std::vector<std::uint8_t>(std::istreambuf_iterator<char>(in), {}) : std::vector<std::uint8_t>{};
}

std::vector<std::pair<std::string, std::string>> track_environment(const std::filesystem::path& path) {
    std::ifstream in(path, std::ios::binary);
    std::vector<std::pair<std::string, std::string>> env;
    std::string line;
    const std::pair<const char*, const char*> names[] = {
        {"path", "AM3D_RECOMP_TRACK_FILE"}, {"first", "AM3D_RECOMP_TRACK_FIRST"},
        {"count", "AM3D_RECOMP_TRACK_COUNT"}, {"toc", "AM3D_RECOMP_TRACK_TOC"}};
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        const auto equals = line.find('=');
        if (equals == std::string::npos) continue;
        const std::string key = line.substr(0, equals);
        for (const auto& [name, variable] : names)
            if (key == name) env.emplace_back(variable, line.substr(equals + 1));
    }
    if (env.size() != 4) env.clear();
    return env;
}

std::vector<std::vector<std::string>> python_candidates(const char* override_command) {
    std::vector<std::vector<std::string>> list;
    if (override_command && *override_command) list.push_back({override_command});
#ifdef _WIN32
    list.push_back({"py", "-3"});
    list.push_back({"python"});
    list.push_back({"python3"});
#else
    list.push_back({"python3"});
    list.push_back({"python"});
#endif
    return list;
}

std::filesystem::path Paths::game() const {
#ifdef _WIN32
    return game_dir() / "am3d_game.exe";
#else
    return game_dir() / "am3d_game";
#endif
}

Stage stage_of(const Paths& paths, bool build_current) {
    std::error_code ignored;
    if (!std::filesystem::is_regular_file(paths.exe(), ignored) ||
        !std::filesystem::is_regular_file(paths.track(), ignored))
        return Stage::no_disc;
    if (!build_current || !std::filesystem::is_regular_file(paths.game(), ignored)) return Stage::disc_ready;
    return Stage::game_ready;
}

std::string load_disc_choice(const Paths& paths) {
    std::ifstream in(paths.work / "launcher.txt", std::ios::binary);
    std::string line;
    std::getline(in, line);
    if (!line.empty() && line.back() == '\r') line.pop_back();
    return line;
}

void save_disc_choice(const Paths& paths, const std::string& image) {
    std::ofstream out(paths.work / "launcher.txt", std::ios::binary | std::ios::trunc);
    out << image << '\n';
}

bool is_disc_image(const std::string& path) {
    const auto dot = path.rfind('.');
    if (dot == std::string::npos) return false;
    const std::string ext = lower(path.substr(dot));
    return ext == ".cue" || ext == ".iso";
}

std::string last_error_line(const std::vector<std::string>& lines) {
    for (auto it = lines.rbegin(); it != lines.rend(); ++it)
        if (it->rfind("error:", 0) == 0) return it->substr(6 + (it->size() > 6 && (*it)[6] == ' '));
    return lines.empty() ? std::string{} : lines.back();
}

}  // namespace am3d::launcher
