// SPDX-License-Identifier: GPL-3.0-or-later
// Disc-free checks of the launcher's own logic. The pictures are synthetic
// bytes in the layouts recorded in docs/research/re/menu-background.md and
// docs/research/re/front-tim.md.
#include "menu_font.hpp"
#include "launcher_core.hpp"
#include "process.hpp"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

using namespace am3d::launcher;
using namespace am3d::platform;

namespace {

int fail(int code, const char* what) {
    std::fprintf(stderr, "test_launcher_core: %s\n", what);
    return code;
}

void put32(std::vector<std::uint8_t>& out, std::uint32_t value) {
    for (int i = 0; i < 4; ++i) out.push_back(std::uint8_t(value >> (8 * i)));
}

void put16(std::vector<std::uint8_t>& out, std::uint16_t value) {
    out.push_back(std::uint8_t(value));
    out.push_back(std::uint8_t(value >> 8));
}

}  // namespace

int main() {
    // Menu background: 20-byte header, then 15-bit pixels.
    std::vector<std::uint8_t> bg;
    put32(bg, 0x58585433u);
    put32(bg, 1);
    put32(bg, 2);
    put32(bg, 1);
    put32(bg, 2);
    put16(bg, 0x001f);  // red
    put16(bg, 0x7c00);  // blue
    auto image = decode_menu_background(bg.data(), bg.size());
    if (!image || image->width != 2 || image->height != 1 || image->rgba[0] != 255 || image->rgba[2] != 0 ||
        image->rgba[6] != 255 || image->rgba[7] != 255)
        return fail(1, "menu background pixels");
    bg.push_back(0);
    if (decode_menu_background(bg.data(), bg.size())) return fail(2, "accepted a wrong size");

    // FRONT.TIM layout: 4-bit pixels, 16 colors, entry 0 transparent.
    std::vector<std::uint8_t> tim;
    put32(tim, 0x10);
    put32(tim, 0x8);
    put32(tim, 44);
    for (std::uint16_t v : {512, 506, 16, 1}) put16(tim, v);
    put16(tim, 0);
    put16(tim, 0x03e0);  // green
    for (int i = 2; i < 16; ++i) put16(tim, 0x7fff);
    put32(tim, 12 + 2);
    for (std::uint16_t v : {640, 0, 1, 1}) put16(tim, v);
    put16(tim, 0x0010);  // pixels 0, 1, 0, 0
    auto soldier = decode_front_tim(tim.data(), tim.size());
    if (!soldier || soldier->width != 4 || soldier->height != 1) return fail(3, "FRONT.TIM size");
    if (soldier->rgba[3] != 0 || soldier->rgba[4 + 1] != 255 || soldier->rgba[4 + 3] != 255)
        return fail(4, "FRONT.TIM transparency and color");

    // track.txt to the game's environment.
    const char* track = "launcher-track.txt";
    {
        std::ofstream out(track, std::ios::binary);
        out << "path=/discs/game (Track 01).bin\r\nfirst=0\ncount=33247\ntoc=306089,150,33547\n";
    }
    const auto env = track_environment(track);
    if (env.size() != 4 || env[0].first != "AM3D_RECOMP_TRACK_FILE" || env[0].second != "/discs/game (Track 01).bin" ||
        env[3].second != "306089,150,33547")
        return fail(5, "track environment");
    {
        std::ofstream out(track, std::ios::binary);
        out << "path=x\n";
    }
    if (!track_environment(track).empty()) return fail(6, "partial track file accepted");
    std::remove(track);

    if (!is_disc_image("C:/Games/Army Men 3D.CUE") || !is_disc_image("a.iso") || is_disc_image("a.bin") ||
        is_disc_image("cue"))
        return fail(7, "disc image names");
    {
        const auto candidates = python_candidates("/opt/py", "bundle");
        if (candidates.size() < 3 || candidates[0].front() != "/opt/py") return fail(8, "AM3D_PYTHON first");
#ifdef _WIN32
        const std::string bundled = (std::filesystem::path("bundle") / "python" / "python.exe").u8string();
#else
        const std::string bundled = (std::filesystem::path("bundle") / "python" / "bin" / "python3").u8string();
#endif
        if (candidates[1] != std::vector<std::string>{bundled}) return fail(8, "bundled Python second");
        if (python_candidates(nullptr, "bundle").front() != std::vector<std::string>{bundled})
            return fail(8, "bundled Python first without AM3D_PYTHON");
    }
    if (last_error_line({"step: x", "error: no SLUS_004.91", "done"}) != "no SLUS_004.91")
        return fail(9, "last error line");

    for (const char* label : {"ARMY MEN 3D", "PLAY", "BUILD GAME", "SETTINGS", "SELECT DISC", "QUIT",
                              "CHOOSE YOUR .CUE OR .ISO, OR DROP IT HERE", "PYTHON 3.9 OR NEWER IS NEEDED.",
                              "Alpha 0.1.0-alpha"})
        if (!font_covers(label)) return fail(10, label);

    // A child process: output lines and the exit status.
#ifdef _WIN32
    const std::vector<std::string> echo = {"cmd", "/c", "echo one& echo two& exit 3"};
#else
    const std::vector<std::string> echo = {"sh", "-c", "echo one; echo two >&2; exit 3"};
#endif
    int code = 0;
    const auto lines = run_and_capture(echo, &code);
    if (code != 3 || lines.size() != 2 || lines[0] != "one" || lines[1] != "two") return fail(11, "child process");
    Process env_child;
    Environment changes;
    changes.set = {{"AM3D_LAUNCHER_TEST", "set here"}};
#ifdef _WIN32
    env_child.start({"cmd", "/c", "echo %AM3D_LAUNCHER_TEST%"}, changes);
#else
    env_child.start({"sh", "-c", "echo \"$AM3D_LAUNCHER_TEST\""}, changes);
#endif
    env_child.wait();
    const auto seen = env_child.all_lines();
    if (seen.empty() || seen.front() != "set here") return fail(12, "child environment");

    // Mods: install order, clashes, the copy the game reads, removal.
    {
        Paths mods_paths;
        mods_paths.work = std::filesystem::temp_directory_path() / "am3d-launcher-mods-test";
        std::error_code ignored;
        std::filesystem::remove_all(mods_paths.work, ignored);
        const auto put = [&](const char* mod, const char* rel, const char* text) {
            const auto path = mods_paths.mods() / mod / rel;
            std::filesystem::create_directories(path.parent_path());
            std::ofstream(path, std::ios::binary) << text;
        };
        put("Shoe", "DATA/MUL2.TXT", "shoe");
        put("Shoe", "DATA/BIGSHOE.INI", "ini");
        put("Other", "DATA/MUL2.TXT", "other");
        put("Maps", "DATA/MUL1.TXT", "maps");
        std::filesystem::create_directories(mods_paths.mods() / ".incoming-x");
        if (!is_mod_archive("A.ZIP") || !is_mod_archive("b.7z") || !is_mod_archive("c.rar") || is_mod_archive("d.cue"))
            return fail(20, "mod archive names");
        auto mods = list_mods(mods_paths);
        if (mods.size() != 3 || mods[0].name != "Maps" || mods[2].name != "Shoe" || mods[2].files.size() != 2 ||
            mods[2].files[0] != "data/bigshoe.ini")
            return fail(21, "mod list");
        mods[2].enabled = true;
        mods[0].enabled = true;
        if (mod_conflict(mods, 1) != "Shoe" || !mod_conflict(mods, 0).empty()) return fail(22, "mod clash");
        save_enabled_mods(mods_paths, mods);
        mods = list_mods(mods_paths);
        if (mods[0].name != "Maps" || !mods[0].enabled || mods[1].name != "Shoe" || !mods[1].enabled ||
            mods[2].enabled)
            return fail(23, "enabled order");
        std::string error;
        if (!assemble_mods(mods_paths, mods, error) || !error.empty()) return fail(24, "assemble");
        std::ifstream copied(mods_paths.active_mods() / "DATA" / "MUL2.TXT");
        std::string word;
        copied >> word;
        if (word != "shoe" || !std::filesystem::exists(mods_paths.active_mods() / "DATA" / "MUL1.TXT"))
            return fail(25, "assembled files");
        if (!remove_mod(mods_paths, "Shoe") || remove_mod(mods_paths, "../x")) return fail(26, "remove");
        mods = list_mods(mods_paths);
        if (mods.size() != 2 || !mods[0].enabled || mods[1].enabled) return fail(27, "after remove");
        for (auto& mod : mods) mod.enabled = false;
        if (assemble_mods(mods_paths, mods, error) || !error.empty()) return fail(28, "nothing enabled");
        std::filesystem::remove_all(mods_paths.work, ignored);
    }

    std::puts("test_launcher_core: ok");
    return 0;
}
