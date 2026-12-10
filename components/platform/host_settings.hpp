// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace am3d::platform {

// Host presentation and input settings. Only the PS1 pad word and the
// game speed reach the guest. Tapes and lockstep carry the speed, so they
// stay deterministic.
enum class FullscreenMode { off, desktop, exclusive };
enum class ScalingMode { nearest, linear, integer };
// Which button glyphs the picture shows. automatic follows the last
// device the player pressed a button on.
enum class PromptMode { automatic, keyboard, controller };

struct VideoSettings {
    int width = 1280;
    int height = 720;
    FullscreenMode fullscreen = FullscreenMode::off;
    int display = 0;
    ScalingMode scaling = ScalingMode::nearest;
    // Pictures per second the window may draw, 30 to 360.
    int fps = 60;
    // Draw extra pictures between game frames by blending the screen
    // positions of the last two. Presentation only.
    bool interpolate = true;
    // Key caps for the face button glyphs. Presentation only.
    PromptMode prompts = PromptMode::automatic;
};

struct InputSettings {
    // Host key name (SDL scancode name) to PS1 button name.
    std::vector<std::pair<std::string, std::string>> keys;
    // Mouse button name (left, right, middle, x1, x2) to PS1 button name.
    std::vector<std::pair<std::string, std::string>> mouse_buttons;
    // Turn pulses per mouse count. 0 turns mouse steering off.
    double mouse_steer = 0.15;
    bool mouse_capture = true;
};

struct OnlineSettings {
    // Host game listens here. 0.0.0.0 accepts other computers.
    std::string listen = "127.0.0.1:47391";
    // Join game connects here.
    std::string join = "127.0.0.1:47391";
    // Each player sees their own view on the whole screen. Both players
    // need the same setting.
    bool full_view = true;
};

struct GameSettings {
    // CPU and GPU speed in percent of the PlayStation's, 100 to 200. Busy
    // scenes such as the split screen then draw more pictures a second.
    // The game keeps its own pace. Above 200 the pad stops answering.
    // See docs/research/re/cpu-speed.md.
    int speed = 200;
};

struct HostSettings {
    VideoSettings video;
    InputSettings input;
    OnlineSettings online;
    GameSettings game;
};

HostSettings default_host_settings();

// INI text with [video], [game], [keys], [mouse] and [online] sections. Unknown or invalid
// lines are skipped and reported in warnings. A [keys] or [mouse]
// section in the text replaces the default bindings of that section.
HostSettings parse_host_settings(std::string_view text, std::vector<std::string>* warnings = nullptr);
std::string format_host_settings(const HostSettings& settings);

// Reads the settings file. When it is missing and create_missing is set,
// writes the defaults there first so the owner can edit them.
HostSettings load_host_settings(const std::filesystem::path& path, bool create_missing,
                                std::vector<std::string>* warnings = nullptr);

// PS1 digital pad bit for a button name (up, cross, l1, start...), or -1.
int pad_button_bit(std::string_view name);
const char* pad_button_name(int bit);

// Applies "--width N", "--height N", "--fullscreen MODE", "--display N",
// "--scaling MODE", "--fps N" and "--interpolate on|off". Returns false
// and sets error on a bad value.
bool apply_video_option(VideoSettings& video, std::string_view option, std::string_view value,
                        std::string& error);

}  // namespace am3d::platform
