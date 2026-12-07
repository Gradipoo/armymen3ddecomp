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

enum class Job { none, pick, prepare, check, build, game };
enum class Action { play, build, settings, select_disc, quit };

struct Item {
    const char* label;
    Action action;
};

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
            case SDL_SCANCODE_ESCAPE: return job_ == Job::none ? false : true;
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
            break;
        case SDL_MOUSEMOTION: {
            const int row = row_at(event.motion.x, event.motion.y);
            if (row >= 0) selected_ = row;
            break;
        }
        case SDL_MOUSEBUTTONDOWN:
            if (event.button.button == SDL_BUTTON_LEFT && row_at(event.button.x, event.button.y) >= 0)
                return activate();
            break;
        case SDL_DROPFILE: {
            const std::string dropped = event.drop.file;
            SDL_free(event.drop.file);
            if (job_ == Job::none) use_disc(dropped);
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
        const int height = 84 + int(items_.size()) * 30;
        fill({150, top, 340, height}, kPanel);
        outline({150, top, 340, height}, kPanelEdge);
        text_centered("ARMY MEN 3D", kWidth / 2, top + 16, 4, kWhite);
        for (std::size_t i = 0; i < items_.size(); ++i) {
            const bool chosen = int(i) == selected_;
            const bool enabled = item_enabled(items_[i]);
            const Color color = !enabled ? kDim : chosen ? kWhite : kGray;
            text_centered(items_[i].label, kWidth / 2, row_y(int(i)), 3, color);
        }
        draw_status();
        text(std::string("ALPHA ") + AM3D_VERSION, 8, kHeight - 14, 1, kDim);
    }

    bool waiting_on_game() const { return job_ == Job::game; }

private:
    // Layout ---------------------------------------------------------------
    int row_y(int row) const { return 150 + 62 + row * 30; }

    int row_at(int x, int y) const {
        if (x < 150 || x > 490) return -1;
        for (int i = 0; i < int(items_.size()); ++i)
            if (y >= row_y(i) - 4 && y < row_y(i) + 26) return i;
        return -1;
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
        text(job_ == Job::none ? "QUIT" : "WAIT", 352, 25, 2, kWhite);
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
        if (stage == Stage::game_ready) items_.push_back({"PLAY", Action::play});
        if (stage == Stage::disc_ready) items_.push_back({"BUILD GAME", Action::build});
        if (stage == Stage::game_ready) items_.push_back({"SETTINGS", Action::settings});
        items_.push_back({"SELECT DISC", Action::select_disc});
        items_.push_back({"QUIT", Action::quit});
        selected_ = std::clamp(selected_, 0, int(items_.size()) - 1);
        if (stage == Stage::no_disc && job_ == Job::none && status_.empty())
            status_ = "CHOOSE YOUR .CUE OR .ISO, OR DROP IT HERE";
    }

    bool item_enabled(const Item& item) const {
        if (item.action == Action::quit) return true;
        return job_ == Job::none && !python_.empty();
    }

    void move(int step) {
        if (items_.empty()) return;
        selected_ = (selected_ + step + int(items_.size())) % int(items_.size());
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
        for (const auto& candidate : python_candidates(std::getenv("AM3D_PYTHON"))) {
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
        env.unset = {"AM3D_RECOMP_INPUT_TAPE", "AM3D_RECOMP_INPUT_TAPE2", "AM3D_RECOMP_INPUT_PADS"};
        if (run(Job::game, {path_text(paths_.game()), "--translated", "--disc-root", path_text(paths_.disc())}, env,
                path_text(paths_.game_dir()))) {
            set_status("PLAYING");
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
            set_status(build_current_ ? "READY" : "BUILD THE GAME FROM YOUR DISC");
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
        refresh_items();
        if (!items_.empty() && items_.front().action == Action::play && job == Job::build) selected_ = 0;
    }

    SDL_Window* window_;
    SDL_Renderer* renderer_;
    Paths paths_;
    SDL_Texture* background_ = nullptr;
    SDL_Texture* soldier_ = nullptr;
    std::vector<std::string> python_;
    std::vector<Item> items_;
    int selected_ = 0;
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
    if (char* pref = SDL_GetPrefPath("am3d", "launcher")) {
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
