// SPDX-License-Identifier: GPL-3.0-or-later
#include "host_input.hpp"
#include "host_settings.hpp"

#include <cstdio>
#include <string>
#include <vector>

using namespace am3d::platform;

namespace {

int fail(int code, const char* what) {
    std::fprintf(stderr, "test_host_input: %s\n", what);
    return code;
}

bool has_key(const InputSettings& input, const char* key, const char* button) {
    for (const auto& [k, b] : input.keys) {
        if (k == key && b == button) return true;
    }
    return false;
}

}  // namespace

int main() {
    // Pad bit names follow the active-low PS1 word.
    if (pad_button_bit("up") != 4 || pad_button_bit("LEFT") != 7 || pad_button_bit("cross") != 14 ||
        pad_button_bit("square") != 15 || pad_button_bit("start") != 3 || pad_button_bit("jump") != -1)
        return fail(1, "button names");

    const auto defaults = default_host_settings();
    if (defaults.video.width != 1280 || defaults.video.height != 720 ||
        defaults.video.fullscreen != FullscreenMode::off || defaults.video.scaling != ScalingMode::nearest)
        return fail(2, "video defaults");
    if (!has_key(defaults.input, "W", "up") || !has_key(defaults.input, "A", "left") ||
        !has_key(defaults.input, "E", "square") || defaults.input.mouse_steer <= 0.0)
        return fail(3, "input defaults");

    // The written defaults parse back to the same settings.
    std::vector<std::string> warnings;
    const auto round = parse_host_settings(format_host_settings(defaults), &warnings);
    if (!warnings.empty() || round.input.keys != defaults.input.keys ||
        round.input.mouse_buttons != defaults.input.mouse_buttons ||
        round.input.mouse_steer != defaults.input.mouse_steer || round.video.width != defaults.video.width)
        return fail(4, "round trip");

    warnings.clear();
    const auto edited = parse_host_settings(
        "[video]\nwidth = 1920\nheight=1080\nfullscreen = desktop\nscaling = integer\nwidth = 10\n"
        "[keys]\nLeft Shift = l1\nK = jump\n[mouse]\nsteer = 0.2\ncapture = off\nleft = square\n"
        "[sound]\nvolume = 3\n",
        &warnings);
    if (edited.video.width != 1920 || edited.video.height != 1080 ||
        edited.video.fullscreen != FullscreenMode::desktop || edited.video.scaling != ScalingMode::integer)
        return fail(5, "video section");
    if (edited.input.keys.size() != 1 || !has_key(edited.input, "Left Shift", "l1"))
        return fail(6, "a [keys] section replaces the defaults");
    if (edited.input.mouse_steer != 0.2 || edited.input.mouse_capture ||
        edited.input.mouse_buttons.size() != 1 || edited.input.mouse_buttons[0].second != "square")
        return fail(7, "mouse section");
    // width = 10, K = jump, [sound] and volume = 3 are reported, not applied.
    if (warnings.size() != 4) return fail(8, "warnings");

    VideoSettings video;
    std::string error;
    if (!apply_video_option(video, "--fullscreen", "exclusive", error) ||
        video.fullscreen != FullscreenMode::exclusive)
        return fail(9, "fullscreen option");
    if (apply_video_option(video, "--scaling", "bilinear", error) || error.empty())
        return fail(10, "bad scaling rejected");
    if (defaults.video.fps != 60 || !defaults.video.interpolate) return fail(23, "presentation defaults");
    if (!apply_video_option(video, "--fps", "280", error) || video.fps != 280 ||
        !apply_video_option(video, "--interpolate", "off", error) || video.interpolate ||
        apply_video_option(video, "--fps", "500", error))
        return fail(24, "fps and interpolate options");
    if (parse_host_settings("[video]\nfps = 144\ninterpolate = off\n").video.fps != 144)
        return fail(25, "fps in the file");
    if (defaults.video.prompts != PromptMode::automatic ||
        !apply_video_option(video, "--prompts", "keyboard", error) || video.prompts != PromptMode::keyboard ||
        apply_video_option(video, "--prompts", "mouse", error) ||
        parse_host_settings("[video]\nprompts = controller\n").video.prompts != PromptMode::controller ||
        round.video.prompts != PromptMode::automatic)
        return fail(26, "prompts option");

    // [online] takes host:port. A bad port or name is reported, not applied.
    warnings.clear();
    const auto online = parse_host_settings(
        "[online]\nlisten = 0.0.0.0:5000\njoin = 192.168.1.20:5000\njoin = here\nport = 9\n", &warnings);
    if (online.online.listen != "0.0.0.0:5000" || online.online.join != "192.168.1.20:5000" ||
        warnings.size() != 2 || round.online.listen != defaults.online.listen ||
        round.online.join != defaults.online.join)
        return fail(40, "online section");
    // Full view is on unless the file turns it off, and it round-trips.
    warnings.clear();
    const auto split = parse_host_settings("[online]\nfull_view = off\nfull_view = maybe\n", &warnings);
    if (!defaults.online.full_view || !round.online.full_view || split.online.full_view ||
        warnings.size() != 1 || parse_host_settings(format_host_settings(split)).online.full_view)
        return fail(41, "online full view");

    // [game] speed is 100 to 200, 200 by default, and survives a round trip.
    warnings.clear();
    const auto speed = parse_host_settings("[game]\nspeed = 150\nspeed = 300\npace = 2\n", &warnings);
    if (defaults.game.speed != 200 || round.game.speed != 200 || speed.game.speed != 150 || warnings.size() != 2 ||
        parse_host_settings(format_host_settings(speed)).game.speed != 150)
        return fail(42, "game speed");

    // Keys and mouse buttons fold into held pad bits.
    HostInputMap map;
    map.bind_key(26, pad_button_bit("up"));
    map.bind_key(4, pad_button_bit("left"));
    map.bind_mouse_button(1, pad_button_bit("cross"));
    map.set_mouse_steer(0.1);
    if (map.used() || !map.bound() || map.frame_mask() != 0) return fail(11, "idle");
    if (HostInputMap{}.bound()) return fail(22, "nothing bound");
    map.key(99, true);
    if (map.used()) return fail(12, "unbound key ignored");
    map.key(26, true);
    map.mouse_button(1, true);
    if (map.frame_mask() != ((1u << 4) | (1u << 14))) return fail(13, "held keys and mouse");
    map.key(26, false);
    map.mouse_button(1, false);
    if (map.frame_mask() != 0) return fail(14, "released");

    // Ten counts right at 0.1 is one Right pulse, then nothing.
    map.mouse_motion(10);
    if (map.frame_mask() != (1u << 5)) return fail(15, "one right pulse");
    if (map.frame_mask() != 0) return fail(16, "no carry past zero");
    // A fast move turns on consecutive frames, capped at twelve banked pulses.
    map.mouse_motion(-200);
    int lefts = 0;
    for (int frame = 0; frame < 20; ++frame) {
        if (map.frame_mask() == (1u << 7)) ++lefts;
    }
    if (lefts != 12) return fail(17, "banked left pulses");
    // A held turn key wins over the mouse and still spends the pulse.
    map.key(4, true);
    map.mouse_motion(10);
    if (map.frame_mask() != (1u << 7)) return fail(18, "key turn wins");
    map.key(4, false);
    if (map.frame_mask() != 0) return fail(19, "pulse spent");
    // A slow drift below half a pulse fades without turning.
    map.mouse_motion(4);
    for (int frame = 0; frame < 5; ++frame) {
        if (map.frame_mask() != 0) return fail(20, "small drift");
    }
    map.key(26, true);
    map.mouse_motion(30);
    map.release_all();
    if (map.frame_mask() != 0) return fail(21, "release all");
    return 0;
}
