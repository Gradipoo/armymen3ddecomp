// SPDX-License-Identifier: GPL-3.0-or-later
// Army Men 3D launcher. The player picks their own disc image. The launcher
// reads it, builds the game from the player's executable with the bundled
// toolchain, and starts it. It is styled after the game's own menus and
// shows the menu background and soldier from the player's disc.
#include "menu_font.hpp"
#include "host_settings.hpp"
#include "launcher_core.hpp"
#include "process.hpp"

#include <SDL.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <memory>
#include <string>
#include <vector>

#ifndef AM3D_VERSION
#define AM3D_VERSION "dev"
#endif

namespace {

using namespace am3d::launcher;
using namespace am3d::platform;

constexpr int kWidth = 640;
constexpr int kHeight = 480;

struct Color {
    Uint8 r, g, b, a;
};
constexpr Color kWhite{255, 255, 255, 255};
constexpr Color kGray{150, 150, 150, 255};
constexpr Color kDim{85, 90, 85, 255};
constexpr Color kPanel{34, 52, 30, 185};
constexpr Color kPanelEdge{70, 92, 60, 230};
constexpr Color kCyan{40, 200, 210, 255};
constexpr Color kGreen{60, 170, 70, 255};
constexpr Color kRed{230, 90, 80, 255};

enum class Job { none, pick, prepare, check, build, game, pick_mod, install };
enum class Action { play, build, settings, mods, select_disc, quit, toggle_mod, install_mod, back };
enum class Screen { main, mods };

struct Item {
    std::string label;
    Action action;
    int mod = -1;  // index into the mod list for toggle_mod
};

// Rows the menu panel shows at once; the mods list scrolls past that.
constexpr int kVisibleRows = 5;

std::filesystem::path u8path(const std::string& text) { return std::filesystem::u8path(text); }

std::string path_text(const std::filesystem::path& path) { return path.u8string(); }

// The game's settings file, as SdlPlatform::default_settings_path names it.
std::filesystem::path game_settings_path() {
    char* folder = SDL_GetPrefPath("am3d", "native");
    if (!folder) return {};
    std::filesystem::path path = std::filesystem::u8path(folder) / "settings.ini";
    SDL_free(folder);
    return path;
}

std::string printable(std::string text, std::size_t limit) {
    for (auto& c : text)
        if (static_cast<unsigned char>(c) >= 128 || !glyph_rows(c)) c = '?';
    if (text.size() > limit) text = "..." + text.substr(text.size() - (limit - 3));
    return text;
}

class Launcher {
public:
    Launcher(SDL_Window* window, SDL_Renderer* renderer, Paths paths)
        : window_(window), renderer_(renderer), paths_(std::move(paths)) {}

    // image: a disc image from the command line, or empty.
    void start(const std::string& image) {
        find_python();
        load_disc_art();
        if (!python_.empty() && !image.empty()) use_disc(image);
        else if (!python_.empty() && stage_of(paths_, true) != Stage::no_disc) check_build();
        refresh_items();
    }

    bool idle() const { return job_ == Job::none; }

    bool handle(const SDL_Event& event) {
        switch (event.type) {
        case SDL_QUIT:
            return false;
        case SDL_KEYDOWN:
            switch (event.key.keysym.scancode) {
            case SDL_SCANCODE_UP:
            case SDL_SCANCODE_W: move(-1); break;
            case SDL_SCANCODE_DOWN:
            case SDL_SCANCODE_S: move(1); break;
            case SDL_SCANCODE_RETURN:
            case SDL_SCANCODE_KP_ENTER:
            case SDL_SCANCODE_SPACE: return activate();
            case SDL_SCANCODE_DELETE:
            case SDL_SCANCODE_BACKSPACE: ask_remove(); break;
            case SDL_SCANCODE_ESCAPE:
                if (screen_ == Screen::mods) {
                    if (job_ == Job::none) show_main();
                    return true;
                }
                return job_ == Job::none ? false : true;
            default: break;
            }
            break;
        case SDL_CONTROLLERDEVICEADDED:
            if (SDL_IsGameController(event.cdevice.which)) SDL_GameControllerOpen(event.cdevice.which);
            break;
        case SDL_CONTROLLERBUTTONDOWN:
            if (event.cbutton.button == SDL_CONTROLLER_BUTTON_DPAD_UP) move(-1);
            else if (event.cbutton.button == SDL_CONTROLLER_BUTTON_DPAD_DOWN) move(1);
            else if (event.cbutton.button == SDL_CONTROLLER_BUTTON_A) return activate();
            else if (event.cbutton.button == SDL_CONTROLLER_BUTTON_B && screen_ == Screen::mods && job_ == Job::none)
                show_main();
            else if (event.cbutton.button == SDL_CONTROLLER_BUTTON_X) ask_remove();
            break;
        case SDL_MOUSEMOTION: {
            const int row = row_at(event.motion.x, event.motion.y);
            if (row >= 0 && row != selected_) select(row);
            break;
        }
        case SDL_MOUSEBUTTONDOWN:
            if (event.button.button == SDL_BUTTON_LEFT && row_at(event.button.x, event.button.y) >= 0)
                return activate();
            break;
        case SDL_MOUSEWHEEL:
            if (event.wheel.y) move(event.wheel.y > 0 ? -1 : 1);
            break;
        case SDL_DROPFILE: {
            const std::string dropped = event.drop.file;
            SDL_free(event.drop.file);
            if (job_ != Job::none) break;
            std::error_code ignored;
            if (is_mod_archive(dropped) || std::filesystem::is_directory(u8path(dropped), ignored)) install_mod(dropped);
            else use_disc(dropped);
            break;
        }
        default:
            break;
        }
        return true;
    }

    void update() {
        if (!process_ || job_ == Job::none) return;
        for (auto& line : process_->take_lines()) on_line(line);
        if (process_->running()) return;
        process_->wait();
        for (auto& line : process_->take_lines()) on_line(line);
        finish_job();
    }

    void draw() {
        draw_background();
        draw_hints();
        if (soldier_) {
            SDL_Rect where{56, 150, 88, 256};
            SDL_RenderCopy(renderer_, soldier_, nullptr, &where);
        }
        const int top = 150;
        const int shown = std::min(int(items_.size()), kVisibleRows);
        const SDL_Rect panel{panel_left(), top, panel_width(), 84 + shown * 30};
        const int cx = panel.x + panel.w / 2;
        fill(panel, kPanel);
        outline(panel, kPanelEdge);
        text_centered(screen_ == Screen::mods ? "MODS" : "ARMY MEN 3D", cx, top + 16, 4, kWhite);
        for (int i = first_; i < std::min(int(items_.size()), first_ + kVisibleRows); ++i) {
            const Item& item = items_[std::size_t(i)];
            const bool chosen = i == selected_;
            const Color color = !item_enabled(item) ? kDim : chosen ? kWhite : kGray;
            if (item.mod >= 0) draw_mod_row(item, row_y(i), color, chosen);
            else text_centered(item.label, cx, row_y(i), 3, color);
        }
        // Arrows when the list runs past the panel.
        set(kGray);
        if (first_ > 0)
            for (int i = 0; i < 8; ++i)
                SDL_RenderDrawLine(renderer_, panel.x + panel.w - 20 - i, top + 52 + i, panel.x + panel.w - 20 + i,
                                   top + 52 + i);
        if (first_ + kVisibleRows < int(items_.size()))
            for (int i = 0; i < 8; ++i)
                SDL_RenderDrawLine(renderer_, panel.x + panel.w - 20 - i, panel.y + panel.h - 12 - i,
                                   panel.x + panel.w - 20 + i, panel.y + panel.h - 12 - i);
        draw_status();
        text(std::string("ALPHA ") + AM3D_VERSION, 8, kHeight - 14, 1, kDim);
    }

    bool waiting_on_game() const { return job_ == Job::game; }

    void open_mods() {
        if (stage_of(paths_, true) != Stage::no_disc) show_mods();
    }

private:
    // Layout ---------------------------------------------------------------
    int row_y(int row) const { return 150 + 62 + (row - first_) * 30; }
    // The mods list is wider and sits right of the soldier.
    int panel_left() const { return screen_ == Screen::mods ? 160 : 150; }
    int panel_width() const { return screen_ == Screen::mods ? 420 : 340; }

    int row_at(int x, int y) const {
        if (x < panel_left() || x > panel_left() + panel_width()) return -1;
        for (int i = first_; i < std::min(int(items_.size()), first_ + kVisibleRows); ++i)
            if (y >= row_y(i) - 4 && y < row_y(i) + 26) return i;
        return -1;
    }

    // A mod: a box like the game's option boxes, ticked when it is on.
    void draw_mod_row(const Item& item, int y, Color color, bool chosen) {
        const bool on = mods_[std::size_t(item.mod)].enabled;
        const SDL_Rect box{panel_left() + 22, y, 20, 20};
        fill(box, {10, 24, 10, 230});
        outline(box, chosen ? kWhite : kPanelEdge);
        if (on) {
            set(kGreen);
            for (int t = 0; t < 3; ++t) {
                SDL_RenderDrawLine(renderer_, box.x + 4, box.y + 10 + t, box.x + 8, box.y + 14 + t);
                SDL_RenderDrawLine(renderer_, box.x + 8, box.y + 14 + t, box.x + 16, box.y + 4 + t);
            }
        }
        text(printable(item.label, 19), panel_left() + 56, y + 1, 3, on && color.r == kGray.r ? Color{190, 215, 180, 255} : color);
    }

    // Drawing ----------------------------------------------------------------
    void set(Color c) { SDL_SetRenderDrawColor(renderer_, c.r, c.g, c.b, c.a); }

    void fill(SDL_Rect rect, Color c) {
        set(c);
        SDL_RenderFillRect(renderer_, &rect);
    }

    void outline(SDL_Rect rect, Color c) {
        set(c);
        SDL_RenderDrawRect(renderer_, &rect);
    }

    void glyphs(const std::string& line, int x, int y, int scale, Color c) {
        set(c);
        for (const char ch : line) {
            if (const std::uint8_t* rows = glyph_rows(ch)) {
                for (int row = 0; row < kGlyphHeight; ++row)
                    for (int col = 0; col < kGlyphWidth; ++col)
                        if (rows[row] >> (kGlyphWidth - 1 - col) & 1) {
                            // Wider than tall, for the heavy look of the game's labels.
                            SDL_Rect pixel{x + col * scale, y + row * scale, scale + (scale + 1) / 2, scale};
                            SDL_RenderFillRect(renderer_, &pixel);
                        }
            }
            x += kGlyphAdvance * scale;
        }
    }

    // Text with a dark drop shadow, like the game's menu labels.
    void text(const std::string& line, int x, int y, int scale, Color c) {
        glyphs(line, x + std::max(1, scale / 2), y + std::max(1, scale / 2), scale, {0, 0, 0, 200});
        glyphs(line, x, y, scale, c);
    }

    static int text_width(const std::string& line, int scale) {
        return line.empty() ? 0 : int(line.size()) * kGlyphAdvance * scale - scale;
    }

    void text_centered(const std::string& line, int cx, int y, int scale, Color c) {
        text(line, cx - text_width(line, scale) / 2, y, scale, c);
    }

    void draw_background() {
        if (background_) {
            SDL_RenderCopy(renderer_, background_, nullptr, nullptr);
            return;
        }
        // Before a disc is chosen: night sky over dark ground.
        for (int y = 0; y < kHeight; y += 4) {
            const int sky = y < 260 ? 6 + y / 40 : 26 - (y - 260) / 20;
            fill({0, y, kWidth, 4}, {Uint8(sky), Uint8(sky + 3), Uint8(sky), 255});
        }
    }

    void draw_hints() {
        const SDL_Rect bar{170, 18, 300, 26};
        fill(bar, kPanel);
        outline(bar, kPanelEdge);
        glyphs("X", 196, 25, 2, kCyan);
        text("SELECT", 212, 25, 2, kWhite);
        // A triangle for back, as on the pad.
        set(kGreen);
        for (int i = 0; i < 12; ++i) SDL_RenderDrawLine(renderer_, 340 - i / 2, 26 + i, 340 + i / 2, 26 + i);
        text(job_ != Job::none ? "WAIT" : screen_ == Screen::mods ? "BACK" : "QUIT", 352, 25, 2, kWhite);
    }

    void draw_status() {
        if (status_.empty()) return;
        const SDL_Rect box{60, 400, 520, progress_ >= 0 ? 50 : 34};
        fill(box, kPanel);
        outline(box, kPanelEdge);
        text_centered(printable(status_, 50), kWidth / 2, 410, 2, error_ ? kRed : kWhite);
        if (progress_ >= 0) {
            const SDL_Rect bar{170, 432, 300, 10};
            fill(bar, {10, 30, 10, 255});
            fill({bar.x, bar.y, int(bar.w * std::min(progress_, 1.0f)), bar.h}, {20, 150, 30, 255});
            outline(bar, {40, 90, 40, 255});
        }
    }

    SDL_Texture* texture(const Image& image) {
        SDL_Texture* tex = SDL_CreateTexture(renderer_, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STATIC,
                                             int(image.width), int(image.height));
        if (!tex) return nullptr;
        SDL_UpdateTexture(tex, nullptr, image.rgba.data(), int(image.width * 4));
        SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);
        return tex;
    }

    void load_disc_art() {
        if (background_) SDL_DestroyTexture(background_);
        if (soldier_) SDL_DestroyTexture(soldier_);
        background_ = soldier_ = nullptr;
        const auto bg = read_file(paths_.disc() / "DATA" / "AM3D.BG");
        if (auto image = decode_menu_background(bg.data(), bg.size())) background_ = texture(*image);
        const auto tim = read_file(paths_.disc() / "DATA" / "FRONT.TIM");
        if (auto image = decode_front_tim(tim.data(), tim.size())) soldier_ = texture(*image);
    }

    // Menu -----------------------------------------------------------------
    void refresh_items() {
        const Stage stage = python_.empty() ? Stage::no_disc : stage_of(paths_, build_current_);
        items_.clear();
        if (stage == Stage::no_disc) screen_ = Screen::main;
        if (screen_ == Screen::mods) {
            mods_ = list_mods(paths_);
            for (std::size_t i = 0; i < mods_.size(); ++i)
                items_.push_back({mods_[i].name, Action::toggle_mod, int(i)});
            items_.push_back({"INSTALL MOD", Action::install_mod});
            items_.push_back({"BACK", Action::back});
        } else {
            if (stage == Stage::game_ready) items_.push_back({"PLAY", Action::play});
            if (stage == Stage::disc_ready) items_.push_back({"BUILD GAME", Action::build});
            if (stage == Stage::game_ready) items_.push_back({"SETTINGS", Action::settings});
            if (stage != Stage::no_disc) items_.push_back({mods_label(), Action::mods});
            items_.push_back({"SELECT DISC", Action::select_disc});
            items_.push_back({"QUIT", Action::quit});
        }
        selected_ = std::clamp(selected_, 0, int(items_.size()) - 1);
        scroll_to_selection();
        if (stage == Stage::no_disc && job_ == Job::none && status_.empty())
            status_ = "CHOOSE YOUR .CUE OR .ISO, OR DROP IT HERE";
    }

    bool item_enabled(const Item& item) const {
        if (item.action == Action::quit || item.action == Action::back) return job_ == Job::none || item.action == Action::quit;
        return job_ == Job::none && !python_.empty();
    }

    void move(int step) {
        if (items_.empty()) return;
        select((selected_ + step + int(items_.size())) % int(items_.size()));
    }

    void select(int row) {
        selected_ = row;
        remove_asked_ = false;
        scroll_to_selection();
        if (screen_ == Screen::mods && job_ == Job::none) describe_selection();
    }

    void scroll_to_selection() {
        if (selected_ < first_) first_ = selected_;
        if (selected_ >= first_ + kVisibleRows) first_ = selected_ - kVisibleRows + 1;
        first_ = std::clamp(first_, 0, std::max(0, int(items_.size()) - kVisibleRows));
    }

    // Mods ---------------------------------------------------------------------
    std::string mods_label() const {
        const auto mods = list_mods(paths_);
        const auto on = std::count_if(mods.begin(), mods.end(), [](const Mod& m) { return m.enabled; });
        return on ? "MODS (" + std::to_string(on) + " ON)" : "MODS";
    }

    void describe_selection() {
        const Item& item = items_[std::size_t(selected_)];
        if (item.mod >= 0) {
            const Mod& mod = mods_[std::size_t(item.mod)];
            set_status(std::string(mod.enabled ? "ON" : "OFF") + ". " + std::to_string(mod.files.size()) +
                       " FILES. DELETE KEY REMOVES IT");
        } else if (item.action == Action::install_mod) {
            set_status("A .ZIP, .7Z OR .RAR. OR DROP IT HERE");
        } else {
            set_status("");
        }
    }

    void show_mods() {
        screen_ = Screen::mods;
        selected_ = first_ = 0;
        set_status("");
        refresh_items();
        if (mods_.empty()) {
            selected_ = 0;
            set_status("NO MODS YET. INSTALL ONE OR DROP IT HERE");
        } else {
            describe_selection();
        }
    }

    void show_main() {
        screen_ = Screen::main;
        selected_ = first_ = 0;
        set_status("");
        refresh_items();
        for (int i = 0; i < int(items_.size()); ++i)
            if (items_[std::size_t(i)].action == Action::mods) selected_ = i;
        scroll_to_selection();
    }

    void toggle_mod(int index) {
        Mod& mod = mods_[std::size_t(index)];
        if (!mod.enabled) {
            const std::string other = mod_conflict(mods_, std::size_t(index));
            if (!other.empty()) {
                set_status("TURN OFF " + printable(other, 20) + " FIRST. THEY CHANGE THE SAME FILES", true);
                return;
            }
        }
        mod.enabled = !mod.enabled;
        save_enabled_mods(paths_, mods_);
        set_status("");
        describe_selection();
    }

    void ask_remove() {
        if (screen_ != Screen::mods || job_ != Job::none || items_.empty()) return;
        const Item item = items_[std::size_t(selected_)];
        if (item.mod < 0) return;
        if (!remove_asked_) {
            remove_asked_ = true;
            set_status("PRESS DELETE AGAIN TO REMOVE " + printable(item.label, 18), true);
            return;
        }
        remove_asked_ = false;
        const bool removed = remove_mod(paths_, item.label);
        refresh_items();
        set_status(removed ? "REMOVED " + printable(item.label, 30) : "COULD NOT REMOVE " + printable(item.label, 24),
                   !removed);
    }

    void pick_mod() {
#if defined(__APPLE__)
        run(Job::pick_mod, {"osascript", "-e",
                            "POSIX path of (choose file with prompt \"Choose a mod (.zip, .7z or .rar)\")"});
#elif defined(_WIN32)
        run(Job::pick_mod, {"powershell", "-NoProfile", "-STA", "-Command",
                            "Add-Type -AssemblyName System.Windows.Forms; "
                            "$d = New-Object System.Windows.Forms.OpenFileDialog; "
                            "$d.Filter = 'Mod (*.zip;*.7z;*.rar)|*.zip;*.7z;*.rar'; "
                            "if ($d.ShowDialog() -eq 'OK') { [Console]::OutputEncoding = [Text.Encoding]::UTF8; $d.FileName }"});
#else
        if (!run(Job::pick_mod, {"zenity", "--file-selection", "--file-filter=Mod | *.zip *.7z *.rar"}))
            set_status("DROP THE MOD ON THIS WINDOW", false);
#endif
        if (job_ == Job::pick_mod) set_status("CHOOSE A MOD");
    }

    void install_mod(const std::string& source) {
        if (screen_ != Screen::mods) {
            screen_ = Screen::mods;
            selected_ = first_ = 0;
            refresh_items();
        }
        auto args = python_args("install_mod.py");
        args.insert(args.end(), {source, "--disc", path_text(paths_.disc()), "--mods", path_text(paths_.mods())});
        if (run(Job::install, args)) set_status("INSTALLING THE MOD");
    }

    // After an install: turn the new mod on unless it clashes with one on.
    void finish_install(const std::vector<std::string>& lines, int code) {
        std::string name;
        for (const auto& line : lines)
            if (line.rfind("installed: ", 0) == 0) name = line.substr(11, line.find(" (") - 11);
        if (code != 0 || name.empty()) {
            set_status(printable(last_error_line(lines), 50), true);
            return;
        }
        refresh_items();
        for (std::size_t i = 0; i < mods_.size(); ++i) {
            if (mods_[i].name != name) continue;
            selected_ = int(i);
            scroll_to_selection();
            const std::string other = mod_conflict(mods_, i);
            if (other.empty() && !mods_[i].enabled) {
                mods_[i].enabled = true;
                save_enabled_mods(paths_, mods_);
            }
            set_status(other.empty() ? "INSTALLED " + printable(name, 20) + ". IT IS ON"
                                     : "INSTALLED. OFF: IT CLASHES WITH " + printable(other, 16),
                       !other.empty());
        }
    }

    bool activate() {
        if (items_.empty()) return true;
        const Item item = items_[std::size_t(selected_)];
        if (!item_enabled(item)) return true;
        switch (item.action) {
        case Action::quit: return false;
        case Action::select_disc: pick_disc(); break;
        case Action::build: build(); break;
        case Action::play: play(); break;
        case Action::settings: open_settings(); break;
        case Action::mods: show_mods(); break;
        case Action::toggle_mod: toggle_mod(item.mod); break;
        case Action::install_mod: pick_mod(); break;
        case Action::back: show_main(); break;
        }
        return true;
    }

    // Jobs -------------------------------------------------------------------
    void set_status(std::string text, bool error = false, float progress = -1) {
        status_ = std::move(text);
        error_ = error;
        progress_ = progress;
    }

    bool run(Job job, std::vector<std::string> args, Environment env = {}, std::string cwd = {}) {
        process_ = std::make_unique<Process>();
        if (!process_->start(args, env, cwd)) {
            set_status("COULD NOT START " + printable(args.front(), 30), true);
            process_.reset();
            return false;
        }
        job_ = job;
        return true;
    }

    std::vector<std::string> python_args(const char* script) const {
        std::vector<std::string> args = python_;
        args.push_back(path_text(paths_.script(script)));
        return args;
    }

    void find_python() {
        for (const auto& candidate : python_candidates(std::getenv("AM3D_PYTHON"), paths_.bundle)) {
            std::vector<std::string> args = candidate;
            args.insert(args.end(), {"-c", "import sys; print(sys.version_info >= (3, 9))"});
            int code = -1;
            const auto lines = run_and_capture(args, &code);
            if (code == 0 && !lines.empty() && lines.back() == "True") {
                python_ = candidate;
                return;
            }
        }
        set_status("PYTHON 3.9 OR NEWER IS NEEDED. GET IT FROM PYTHON.ORG", true);
    }

    void pick_disc() {
#if defined(__APPLE__)
        run(Job::pick, {"osascript", "-e",
                        "POSIX path of (choose file with prompt \"Choose your Army Men 3D disc (.cue or .iso)\")"});
#elif defined(_WIN32)
        run(Job::pick, {"powershell", "-NoProfile", "-STA", "-Command",
                        "Add-Type -AssemblyName System.Windows.Forms; "
                        "$d = New-Object System.Windows.Forms.OpenFileDialog; "
                        "$d.Filter = 'Disc image (*.cue;*.iso)|*.cue;*.iso'; "
                        "if ($d.ShowDialog() -eq 'OK') { [Console]::OutputEncoding = [Text.Encoding]::UTF8; $d.FileName }"});
#else
        if (!run(Job::pick, {"zenity", "--file-selection", "--file-filter=Disc image | *.cue *.iso"}))
            set_status("DROP YOUR .CUE OR .ISO ON THIS WINDOW", false);
#endif
        if (job_ == Job::pick) set_status("CHOOSE YOUR DISC IMAGE");
    }

    void use_disc(const std::string& image) {
        if (!is_disc_image(image)) {
            set_status("THAT IS NOT A .CUE OR .ISO FILE", true);
            return;
        }
        save_disc_choice(paths_, image);
        build_current_ = false;
        std::error_code ignored;
        std::filesystem::remove(paths_.track(), ignored);
        std::filesystem::remove_all(paths_.disc(), ignored);
        refresh_items();
        auto args = python_args("prepare_disc.py");
        args.insert(args.end(), {image, "--out", path_text(paths_.work)});
        if (run(Job::prepare, args)) set_status("READING THE DISC", false, 0.0f);
    }

    void check_build() {
        auto args = python_args("build_game.py");
        args.insert(args.end(), {"--exe", path_text(paths_.exe()), "--out", path_text(paths_.game_dir()), "--check"});
        run(Job::check, args);
    }

    void build() {
        auto args = python_args("build_game.py");
        args.insert(args.end(), {"--exe", path_text(paths_.exe()), "--out", path_text(paths_.game_dir())});
        if (run(Job::build, args)) set_status("BUILDING THE GAME FROM YOUR DISC", false, 0.0f);
    }

    void play() {
        Environment env;
        env.set = track_environment(paths_.track());
        if (env.set.empty()) {
            set_status("THE DISC NEEDS TO BE READ AGAIN. SELECT DISC.", true);
            return;
        }
        // The CD audio tracks are read from the cue the owner chose.
        const std::string disc = load_disc_choice(paths_);
        if (disc.size() > 4 && disc.compare(disc.size() - 4, 4, ".cue") == 0)
            env.set.emplace_back("AM3D_RECOMP_CUE", disc);
        env.set.emplace_back("AM3D_FRONTEND", "1");
        env.set.emplace_back("AM3D_TWO_PLAYER", "1");
        // Host game starts this relay; both players must run the same build.
        env.set.emplace_back("AM3D_RELAY", path_text(paths_.relay()));
        env.set.emplace_back("AM3D_BUILD", AM3D_VERSION);
        env.unset = {"AM3D_RECOMP_INPUT_TAPE", "AM3D_RECOMP_INPUT_TAPE2", "AM3D_RECOMP_INPUT_PADS"};
        // The enabled mods, copied into one folder, the one the game reads.
        const auto mods = list_mods(paths_);
        std::string mod_error;
        const auto on = std::count_if(mods.begin(), mods.end(), [](const Mod& m) { return m.enabled; });
        if (assemble_mods(paths_, mods, mod_error)) {
            env.set.emplace_back("AM3D_MODS", path_text(paths_.active_mods()));
        } else if (!mod_error.empty()) {
            set_status(printable(mod_error, 50), true);
            return;
        } else {
            // An empty folder, so no stray mods folder is read.
            std::error_code ignored;
            std::filesystem::create_directories(paths_.active_mods(), ignored);
            env.set.emplace_back("AM3D_MODS", path_text(paths_.active_mods()));
        }
        if (run(Job::game, {path_text(paths_.game()), "--translated", "--disc-root", path_text(paths_.disc())}, env,
                path_text(paths_.game_dir()))) {
            set_status(on ? "PLAYING WITH " + std::to_string(on) + (on == 1 ? " MOD" : " MODS") : "PLAYING");
            SDL_HideWindow(window_);
        }
    }

    void open_settings() {
        const auto path = game_settings_path();
        am3d::platform::load_host_settings(path, true);
#if defined(__APPLE__)
        int code = 0;
        run_and_capture({"open", "-t", path_text(path)}, &code);
#else
        const std::string url = "file://" + std::string(path.generic_u8string().front() == '/' ? "" : "/") +
                                path.generic_u8string();
        SDL_OpenURL(url.c_str());
#endif
        set_status("SETTINGS: " + printable(path_text(path), 38));
    }

    void on_line(const std::string& line) {
        if (line.rfind("step: ", 0) != 0) return;
        const std::string step = line.substr(6);
        if (job_ == Job::build) {
            const auto slash = step.find('/');
            if (step.rfind("compiling ", 0) == 0 && slash != std::string::npos) {
                const float done = std::strtof(step.c_str() + 10, nullptr);
                const float total = std::strtof(step.c_str() + slash + 1, nullptr);
                set_status("COMPILING THE GAME", false, total > 0 ? 0.1f + 0.85f * done / total : 0.1f);
            } else if (step == "linking") {
                set_status("LINKING", false, 0.97f);
            } else if (step.rfind("translating", 0) == 0) {
                set_status("TRANSLATING YOUR GAME EXECUTABLE", false, 0.05f);
            }
        }
    }

    void write_log(const char* name) {
        std::ofstream log(paths_.work / name, std::ios::binary | std::ios::trunc);
        for (const auto& line : process_->all_lines()) log << line << '\n';
    }

    void finish_job() {
        const Job job = job_;
        const int code = process_->exit_code();
        const auto lines = process_->all_lines();
        job_ = Job::none;
        switch (job) {
        case Job::pick_mod: {
            std::string chosen;
            for (const auto& line : lines)
                if (!line.empty()) chosen = line;
            set_status("");
            if (code == 0 && !chosen.empty()) install_mod(chosen);
            break;
        }
        case Job::install:
            write_log("mod.log");
            finish_install(lines, code);
            break;
        case Job::pick: {
            std::string chosen;
            for (const auto& line : lines)
                if (!line.empty()) chosen = line;
            set_status("");
            if (code == 0 && !chosen.empty()) use_disc(chosen);
            break;
        }
        case Job::prepare:
            write_log("disc.log");
            if (code != 0) {
                set_status(printable(last_error_line(lines), 50), true);
                break;
            }
            load_disc_art();
            set_status("DISC READY");
            build();
            break;
        case Job::check:
            build_current_ = code == 0;
            if (screen_ == Screen::main) set_status(build_current_ ? "READY" : "BUILD THE GAME FROM YOUR DISC");
            break;
        case Job::build:
            write_log("build.log");
            build_current_ = code == 0;
            if (build_current_) set_status("READY. CHOOSE PLAY.");
            else set_status(printable(last_error_line(lines), 50), true);
            break;
        case Job::game:
            write_log("game.log");
            SDL_ShowWindow(window_);
            SDL_RaiseWindow(window_);
            if (code == 0) set_status("");
            else set_status("THE GAME STOPPED WITH CODE " + std::to_string(code) + ". SEE GAME.LOG", true);
            break;
        case Job::none:
            break;
        }
        if (job_ == Job::none) process_.reset();
        if (job != Job::install) refresh_items();
        if (!items_.empty() && items_.front().action == Action::play && job == Job::build) selected_ = 0;
    }

    SDL_Window* window_;
    SDL_Renderer* renderer_;
    Paths paths_;
    SDL_Texture* background_ = nullptr;
    SDL_Texture* soldier_ = nullptr;
    std::vector<std::string> python_;
    std::vector<Item> items_;
    std::vector<Mod> mods_;
    Screen screen_ = Screen::main;
    int selected_ = 0;
    int first_ = 0;
    bool remove_asked_ = false;
    Job job_ = Job::none;
    std::unique_ptr<Process> process_;
    std::string status_;
    bool error_ = false;
    float progress_ = -1;
    bool build_current_ = false;
};

}  // namespace

int main(int argc, char** argv) {
    // A disc image may be passed on the command line ("Open with").
    const std::string image = argc > 1 ? argv[1] : "";
    // Diagnostic: AM3D_LAUNCHER_SHOT=PATH saves the window as a BMP once the
    // launcher is idle, then quits.
    const char* shot = std::getenv("AM3D_LAUNCHER_SHOT");
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) != 0) {
        std::fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
        return 1;
    }
    Paths paths;
    if (char* base = SDL_GetBasePath()) {
        paths.bundle = u8path(base);
        SDL_free(base);
    }
    // AM3D_LAUNCHER_WORK moves the work folder, for tests.
    if (const char* work = std::getenv("AM3D_LAUNCHER_WORK"); work && *work) {
        paths.work = u8path(work);
    } else if (char* pref = SDL_GetPrefPath("am3d", "launcher")) {
        paths.work = u8path(pref);
        SDL_free(pref);
    }
    std::error_code ignored;
    std::filesystem::create_directories(paths.work, ignored);
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0");
    SDL_Window* window = SDL_CreateWindow("Army Men 3D", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 960, 720,
                                          SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);
    SDL_Renderer* renderer = window ? SDL_CreateRenderer(window, -1, SDL_RENDERER_PRESENTVSYNC) : nullptr;
    if (!renderer) {
        std::fprintf(stderr, "window: %s\n", SDL_GetError());
        return 1;
    }
    SDL_RenderSetLogicalSize(renderer, kWidth, kHeight);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_EventState(SDL_DROPFILE, SDL_ENABLE);

    Launcher launcher(window, renderer, paths);
    launcher.start(image);
    // Diagnostic, with AM3D_LAUNCHER_SHOT: AM3D_LAUNCHER_SCREEN=mods shows the mods screen.
    if (const char* screen = std::getenv("AM3D_LAUNCHER_SCREEN"); screen && std::string(screen) == "mods")
        launcher.open_mods();
    bool open = true;
    int idle_frames = 0;
    while (open) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) open = launcher.handle(event) && open;
        launcher.update();
        if (launcher.waiting_on_game()) {
            SDL_Delay(100);
            continue;
        }
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);
        launcher.draw();
        if (shot && (launcher.idle() ? ++idle_frames : (idle_frames = 0)) == 30) {
            int w = 0, h = 0;
            SDL_GetRendererOutputSize(renderer, &w, &h);
            if (SDL_Surface* surface = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_ARGB8888)) {
                SDL_RenderReadPixels(renderer, nullptr, SDL_PIXELFORMAT_ARGB8888, surface->pixels, surface->pitch);
                SDL_SaveBMP(surface, shot);
                SDL_FreeSurface(surface);
            }
            open = false;
        }
        SDL_RenderPresent(renderer);
    }
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
