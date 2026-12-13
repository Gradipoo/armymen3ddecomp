// SPDX-License-Identifier: GPL-3.0-or-later
#include "host_settings.hpp"

#include <array>
#include <cctype>
#include <charconv>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>

namespace am3d::platform {
namespace {

// Bit order of the active-low PS1 digital pad word.
constexpr std::array<const char*, 16> kButtonNames{
    "select", "l3", "r3", "start", "up", "right", "down", "left",
    "l2", "r2", "l1", "r1", "triangle", "circle", "cross", "square",
};

std::string lower(std::string_view text) {
    std::string out(text);
    for (auto& c : out) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return out;
}

std::string_view trim(std::string_view text) {
    while (!text.empty() && std::isspace(static_cast<unsigned char>(text.front()))) text.remove_prefix(1);
    while (!text.empty() && std::isspace(static_cast<unsigned char>(text.back()))) text.remove_suffix(1);
    return text;
}

bool parse_int(std::string_view text, int minimum, int maximum, int& out) {
    int value = 0;
    const auto result = std::from_chars(text.data(), text.data() + text.size(), value);
    if (result.ec != std::errc{} || result.ptr != text.data() + text.size()) return false;
    if (value < minimum || value > maximum) return false;
    out = value;
    return true;
}

bool parse_number(std::string_view text, double minimum, double maximum, double& out) {
    // std::from_chars for double is missing from some standard libraries.
    const std::string copy(text);
    char* end = nullptr;
    const double value = std::strtod(copy.c_str(), &end);
    if (copy.empty() || end != copy.c_str() + copy.size()) return false;
    if (!(value >= minimum && value <= maximum)) return false;
    out = value;
    return true;
}

bool parse_switch(std::string_view text, bool& out) {
    const auto value = lower(text);
    if (value == "on" || value == "true" || value == "1" || value == "yes") out = true;
    else if (value == "off" || value == "false" || value == "0" || value == "no") out = false;
    else return false;
    return true;
}

// host:port with a port from 1 to 65535.
bool valid_endpoint(std::string_view text) {
    const auto colon = text.rfind(':');
    if (colon == std::string_view::npos || colon == 0) return false;
    int port = 0;
    return parse_int(text.substr(colon + 1), 1, 65535, port);
}

const char* fullscreen_name(FullscreenMode mode) {
    switch (mode) {
    case FullscreenMode::desktop: return "desktop";
    case FullscreenMode::exclusive: return "exclusive";
    default: return "off";
    }
}

const char* prompt_mode_name(PromptMode mode) {
    switch (mode) {
    case PromptMode::keyboard: return "keyboard";
    case PromptMode::controller: return "controller";
    default: return "auto";
    }
}

const char* scaling_name(ScalingMode mode) {
    switch (mode) {
    case ScalingMode::linear: return "linear";
    case ScalingMode::integer: return "integer";
    default: return "nearest";
    }
}

bool is_mouse_button(std::string_view name) {
    return name == "left" || name == "right" || name == "middle" || name == "x1" || name == "x2";
}

}  // namespace

int pad_button_bit(std::string_view name) {
    const auto key = lower(name);
    for (int bit = 0; bit < static_cast<int>(kButtonNames.size()); ++bit) {
        if (key == kButtonNames[bit]) return bit;
    }
    return -1;
}

const char* pad_button_name(int bit) {
    return bit >= 0 && bit < static_cast<int>(kButtonNames.size()) ? kButtonNames[bit] : "";
}

HostSettings default_host_settings() {
    HostSettings settings;
    // The tank stays a digital turner: W and S drive, A and D turn.
    settings.input.keys = {
        {"W", "up"},       {"S", "down"},      {"A", "left"},     {"D", "right"},
        {"Up", "up"},      {"Down", "down"},   {"Left", "left"},  {"Right", "right"},
        {"Space", "cross"}, {"E", "square"},   {"Q", "triangle"}, {"F", "circle"},
        {"Z", "l1"},       {"C", "r1"},        {"1", "l2"},       {"3", "r2"},
        {"Return", "start"}, {"Tab", "select"},
    };
    settings.input.mouse_buttons = {{"left", "cross"}, {"right", "circle"}, {"middle", "triangle"}};
    return settings;
}

HostSettings parse_host_settings(std::string_view text, std::vector<std::string>* warnings) {
    HostSettings settings = default_host_settings();
    bool keys_seen = false;
    bool mouse_seen = false;
    std::string section;
    int line_number = 0;
    const auto warn = [&](const std::string& message) {
        if (warnings) warnings->push_back("line " + std::to_string(line_number) + ": " + message);
    };
    while (!text.empty()) {
        const auto newline = text.find('\n');
        auto line = trim(text.substr(0, newline));
        text = newline == std::string_view::npos ? std::string_view{} : text.substr(newline + 1);
        ++line_number;
        if (line.empty() || line.front() == '#' || line.front() == ';') continue;
        if (line.front() == '[') {
            if (line.back() != ']') {
                warn("bad section header");
                continue;
            }
            section = lower(trim(line.substr(1, line.size() - 2)));
            if (section == "keys" && !keys_seen) {
                settings.input.keys.clear();
                keys_seen = true;
            } else if (section == "mouse" && !mouse_seen) {
                settings.input.mouse_buttons.clear();
                mouse_seen = true;
            } else if (section != "video" && section != "keys" && section != "mouse" &&
                       section != "online" && section != "game") {
                warn("unknown section " + section);
            }
            continue;
        }
        const auto equals = line.find('=');
        if (equals == std::string_view::npos) {
            warn("expected name = value");
            continue;
        }
        const auto name = trim(line.substr(0, equals));
        const auto value = trim(line.substr(equals + 1));
        const auto key = lower(name);
        if (section == "video") {
            std::string error;
            if (!apply_video_option(settings.video, "--" + key, value, error)) warn(error);
        } else if (section == "keys") {
            if (pad_button_bit(value) < 0) warn("unknown PS1 button " + std::string(value));
            else settings.input.keys.emplace_back(std::string(name), lower(value));
        } else if (section == "mouse") {
            if (key == "steer") {
                if (!parse_number(value, 0.0, 4.0, settings.input.mouse_steer)) warn("steer must be 0 to 4");
            } else if (key == "capture") {
                if (!parse_switch(value, settings.input.mouse_capture)) warn("capture must be on or off");
            } else if (!is_mouse_button(key)) {
                warn("unknown mouse button " + key);
            } else if (pad_button_bit(value) < 0) {
                warn("unknown PS1 button " + std::string(value));
            } else {
                settings.input.mouse_buttons.emplace_back(key, lower(value));
            }
        } else if (section == "game") {
            if (key != "speed") warn("unknown game setting " + key);
            else if (!parse_int(value, 100, 200, settings.game.speed)) warn("speed must be 100 to 200");
        } else if (section == "online") {
            if (key == "full_view") {
                if (!parse_switch(value, settings.online.full_view)) warn("full_view must be on or off");
            } else if (key != "listen" && key != "join") warn("unknown online setting " + key);
            else if (!valid_endpoint(value)) warn(key + " must be host:port");
            else (key == "listen" ? settings.online.listen : settings.online.join) = std::string(value);
        } else {
            warn("setting outside a known section");
        }
    }
    return settings;
}

bool apply_video_option(VideoSettings& video, std::string_view option, std::string_view value,
                        std::string& error) {
    const auto mode = lower(value);
    if (option == "--width") {
        if (parse_int(value, 320, 16384, video.width)) return true;
        error = "width must be 320 to 16384";
    } else if (option == "--height") {
        if (parse_int(value, 240, 16384, video.height)) return true;
        error = "height must be 240 to 16384";
    } else if (option == "--display") {
        if (parse_int(value, 0, 63, video.display)) return true;
        error = "display must be 0 to 63";
    } else if (option == "--fullscreen") {
        if (mode == "off") video.fullscreen = FullscreenMode::off;
        else if (mode == "desktop") video.fullscreen = FullscreenMode::desktop;
        else if (mode == "exclusive") video.fullscreen = FullscreenMode::exclusive;
        else {
            error = "fullscreen must be off, desktop or exclusive";
            return false;
        }
        return true;
    } else if (option == "--scaling") {
        if (mode == "nearest") video.scaling = ScalingMode::nearest;
        else if (mode == "linear") video.scaling = ScalingMode::linear;
        else if (mode == "integer") video.scaling = ScalingMode::integer;
        else {
            error = "scaling must be nearest, linear or integer";
            return false;
        }
        return true;
    } else if (option == "--fps") {
        if (parse_int(value, 30, 360, video.fps)) return true;
        error = "fps must be 30 to 360";
    } else if (option == "--interpolate") {
        if (parse_switch(value, video.interpolate)) return true;
        error = "interpolate must be on or off";
    } else if (option == "--prompts") {
        if (mode == "auto") video.prompts = PromptMode::automatic;
        else if (mode == "keyboard") video.prompts = PromptMode::keyboard;
        else if (mode == "controller") video.prompts = PromptMode::controller;
        else {
            error = "prompts must be auto, keyboard or controller";
            return false;
        }
        return true;
    } else {
        error = "unknown video setting " + std::string(option.substr(option.rfind('-') + 1));
    }
    return false;
}

std::string format_host_settings(const HostSettings& settings) {
    std::ostringstream out;
    out << "# Army Men 3D native host settings.\n"
           "# Only the PS1 pad word reaches the game, so replays and online play stay in step.\n"
           "\n[video]\n"
        << "width = " << settings.video.width << '\n'
        << "height = " << settings.video.height << '\n'
        << "# off, desktop or exclusive. Alt+Enter or F11 toggles in the window.\n"
        << "fullscreen = " << fullscreen_name(settings.video.fullscreen) << '\n'
        << "display = " << settings.video.display << '\n'
        << "# nearest, linear or integer. The picture always keeps 4:3.\n"
        << "scaling = " << scaling_name(settings.video.scaling) << '\n'
        << "# Pictures per second, 30 to 360. The game itself still runs at its own rate.\n"
        << "fps = " << settings.video.fps << '\n'
        << "# on blends the last two game frames into the extra pictures.\n"
        << "interpolate = " << (settings.video.interpolate ? "on" : "off") << '\n'
        << "# Button glyphs: auto follows the last device you pressed a button on,\n"
           "# keyboard always shows key caps, controller always shows the original.\n"
        << "prompts = " << prompt_mode_name(settings.video.prompts) << '\n'
        << "\n[game]\n"
           "# CPU and GPU speed in percent of the PlayStation's, 100 to 200. Higher\n"
           "# draws more pictures a second in busy scenes like the split screen.\n"
           "# The game keeps its pace. 100 is the console. Online, both players\n"
           "# need the same speed.\n"
        << "speed = " << settings.game.speed << '\n'
        << "\n[keys]\n"
           "# Key names are SDL scancode names. Buttons: up down left right cross circle\n"
           "# square triangle l1 r1 l2 r2 l3 r3 start select.\n";
    for (const auto& [key, button] : settings.input.keys) out << key << " = " << button << '\n';
    out << "\n[mouse]\n"
           "# Mouse X turns with pulsed left and right. 0 turns it off.\n";
    char steer[32];
    std::snprintf(steer, sizeof steer, "%g", settings.input.mouse_steer);
    out << "steer = " << steer << '\n'
        << "capture = " << (settings.input.mouse_capture ? "on" : "off") << '\n';
    for (const auto& [button, pad] : settings.input.mouse_buttons) out << button << " = " << pad << '\n';
    // Host game gives a join link and Join game reads it, so no address is
    // written here. listen and join are still read, for the tools' direct
    // link on one computer (AM3D_ONLINE_DIRECT=1).
    out << "\n[online]\n"
           "# 2 Players, Online. Host game shows a link to send; Join game reads it.\n"
        << "# on: your own view fills the screen. off: the original split screen.\n"
           "# Both players need the same setting.\n"
        << "full_view = " << (settings.online.full_view ? "on" : "off") << '\n';
    return out.str();
}

HostSettings load_host_settings(const std::filesystem::path& path, bool create_missing,
                                std::vector<std::string>* warnings) {
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        const auto settings = default_host_settings();
        if (create_missing) {
            std::error_code ignored;
            if (path.has_parent_path()) std::filesystem::create_directories(path.parent_path(), ignored);
            std::ofstream out(path, std::ios::binary | std::ios::trunc);
            out << format_host_settings(settings);
            if (!out && warnings) warnings->push_back("could not write " + path.string());
        }
        return settings;
    }
    std::ostringstream text;
    text << in.rdbuf();
    return parse_host_settings(text.str(), warnings);
}

}  // namespace am3d::platform
