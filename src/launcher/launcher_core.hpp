// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace am3d::launcher {

// RGBA, 8 bits per channel, rows top to bottom.
struct Image {
    unsigned width = 0;
    unsigned height = 0;
    std::vector<std::uint8_t> rgba;
};

// DATA/AM3D.BG, the main menu background. See
// docs/research/re/menu-background.md for the header words.
std::optional<Image> decode_menu_background(const std::uint8_t* bytes, std::size_t size);

// DATA/FRONT.TIM, the soldier beside the menus, through the existing
// FRONT.TIM reader. Palette entry 0 is transparent.
std::optional<Image> decode_front_tim(const std::uint8_t* bytes, std::size_t size);

std::vector<std::uint8_t> read_file(const std::filesystem::path& path);

// WORK/track.txt from tools/release/prepare_disc.py, as the AM3D_RECOMP_TRACK_*
// environment the game reads. Empty when the file is missing or malformed.
std::vector<std::pair<std::string, std::string>> track_environment(const std::filesystem::path& path);

// Interpreter commands to try for Python 3, in order. AM3D_PYTHON wins,
// then the Python in the release bundle (tools/release/fetch_python.py),
// then the system's.
std::vector<std::vector<std::string>> python_candidates(const char* override_command,
                                                        const std::filesystem::path& bundle);

// What the launcher offers, from what the work folder holds.
enum class Stage { no_disc, disc_ready, game_ready };

struct Paths {
    std::filesystem::path bundle;  // the release folder, read only
    std::filesystem::path work;    // per user folder the launcher writes
    std::filesystem::path disc() const { return work / "disc"; }
    std::filesystem::path track() const { return work / "track.txt"; }
    std::filesystem::path game_dir() const { return work / "game"; }
    std::filesystem::path game() const;
    std::filesystem::path exe() const { return disc() / "SLUS_004.91"; }
    std::filesystem::path script(const char* name) const { return bundle / "tools" / "release" / name; }
    // The relay Host game starts for internet matches (src/relay/main.cpp).
    std::filesystem::path relay() const;
    // One folder per installed mod, from tools/release/install_mod.py.
    std::filesystem::path mods() const { return work / "mods"; }
    // The enabled mods copied together for the game's AM3D_MODS.
    std::filesystem::path active_mods() const { return work / "active-mods"; }
};

Stage stage_of(const Paths& paths, bool build_current);

// Remembered disc image path, one line in WORK/launcher.txt.
std::string load_disc_choice(const Paths& paths);
void save_disc_choice(const Paths& paths, const std::string& image);

bool is_disc_image(const std::string& path);

// A .zip, .7z or .rar the mod installer can open.
bool is_mod_archive(const std::string& path);

struct Mod {
    std::string name;                // its folder under Paths::mods()
    bool enabled = false;
    std::vector<std::string> files;  // disc paths, lower case, '/' separated
};

// Installed mods, in install order of WORK/mods/enabled.txt, then by name.
std::vector<Mod> list_mods(const Paths& paths);
// Writes the names of the enabled mods to WORK/mods/enabled.txt.
void save_enabled_mods(const Paths& paths, const std::vector<Mod>& mods);
// The name of an enabled mod that changes a file mods[index] also
// changes, or empty. The game reads one copy of each disc file, so two
// such mods cannot both be on.
std::string mod_conflict(const std::vector<Mod>& mods, std::size_t index);
// Copies the enabled mods into Paths::active_mods(). Returns false with
// nothing enabled or when a copy fails; error then holds the reason.
bool assemble_mods(const Paths& paths, const std::vector<Mod>& mods, std::string& error);
bool remove_mod(const Paths& paths, const std::string& name);

// Last line of a log that starts with "error:", or the last line.
std::string last_error_line(const std::vector<std::string>& lines);

}  // namespace am3d::launcher
