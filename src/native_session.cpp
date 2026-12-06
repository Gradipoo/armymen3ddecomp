// SPDX-License-Identifier: GPL-3.0-or-later
#include "native_session.hpp"
#include "sdl_platform.hpp"
#include "display_clear.hpp"
#include "disc_front_tim_load.hpp"
#ifdef AM3D_RECOMP_SESSION
#include "host_session.hpp"
#endif
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace {

// The settings file is --config, then AM3D_CONFIG, then settings.ini in
// the per user folder, which is written with the defaults when missing.
// Hidden runs without --config keep the defaults so tests and tape
// replays do not depend on the owner's file. Command line options win.
[[maybe_unused]] am3d::platform::HostSettings session_settings(
    const std::filesystem::path& config, bool hidden,
    const std::vector<std::pair<std::string, std::string>>& video_options) {
    auto settings = am3d::platform::default_host_settings();
    std::filesystem::path path = config;
    bool create_missing = false;
    if (path.empty() && !hidden) {
        if (const char* env = std::getenv("AM3D_CONFIG"); env && *env) path = env;
        else {
            path = am3d::platform::SdlPlatform::default_settings_path();
            create_missing = true;
        }
    }
    if (!path.empty()) {
        if (!create_missing && !std::filesystem::is_regular_file(path))
            throw std::invalid_argument("settings file does not exist: " + path.string());
        std::vector<std::string> warnings;
        settings = am3d::platform::load_host_settings(path, create_missing, &warnings);
        std::cout << "settings: " << path.string() << '\n';
        for (const auto& warning : warnings) std::cerr << "settings: " << warning << '\n';
    }
    for (const auto& [option, value] : video_options) {
        std::string error;
        if (!am3d::platform::apply_video_option(settings.video, option, value, error))
            throw std::invalid_argument(error);
    }
    return settings;
}

}  // namespace

int main(int argc, char** argv) {
    try {
        std::uint64_t frame_limit = 0;
        bool hidden = false, capture = false, alp1 = false, synthetic = false, translated = false;
        std::filesystem::path disc_root, config;
        std::vector<std::pair<std::string, std::string>> video_options;
        for (int i = 1; i < argc; ++i) {
            const std::string arg = argv[i];
            if (arg == "--hidden") hidden = true;
            else if (arg == "--config" && i + 1 < argc) config = argv[++i];
            else if ((arg == "--width" || arg == "--height" || arg == "--display" ||
                      arg == "--fullscreen" || arg == "--scaling" || arg == "--fps" ||
                      arg == "--interpolate") && i + 1 < argc)
                video_options.emplace_back(arg, argv[++i]);
            else if (arg == "--capture") capture = true;
            else if (arg == "--synthetic") synthetic = true;
            else if (arg == "--translated") translated = true;
            else if (arg == "--disc-root" && i + 1 < argc) disc_root = argv[++i];
            else if (arg == "--mission" && i + 1 < argc) {
                if (std::string(argv[++i]) != "ALP1")
                    throw std::invalid_argument("the development entry supports --mission ALP1");
                alp1 = true;
            }
            else if (arg == "--frames" && i + 1 < argc) {
                const std::string value = argv[++i];
                if (value.empty() || value.find_first_not_of("0123456789") != std::string::npos)
                    throw std::invalid_argument("frames must be 1 through 216000");
                frame_limit = std::stoull(value);
                if (frame_limit < 1 || frame_limit > 216000)
                    throw std::invalid_argument("frames must be 1 through 216000");
            } else throw std::invalid_argument(
                "use --mission ALP1, --disc-root PATH, --synthetic, --translated, --frames NUMBER, "
                "--hidden, --capture, --config PATH, --width N, --height N, --display N, "
                "--fullscreen off|desktop|exclusive, --scaling nearest|linear|integer, "
                "--fps 30-360, or --interpolate on|off");
        }
        if (hidden && frame_limit == 0)
            throw std::invalid_argument("hidden sessions require --frames NUMBER");
        if (synthetic && !disc_root.empty())
            throw std::invalid_argument("choose --synthetic or --disc-root, not both");
        if (translated && synthetic)
            throw std::invalid_argument("choose --translated or --synthetic, not both");
        if (translated) {
#ifdef AM3D_RECOMP_SESSION
            std::filesystem::path exe = disc_root / "SLUS_004.91";
            if (!std::filesystem::is_regular_file(exe)) exe = "build/disc/SLUS_004.91";
            if (!std::filesystem::is_regular_file(exe)) {
#ifdef AM3D_RECOMP_EXE_PATH
                exe = AM3D_RECOMP_EXE_PATH;
#endif
            }
            if (!std::filesystem::is_regular_file(exe))
                throw std::invalid_argument("translated ALP1 needs the local PS-X EXE");
            return am3d::recomp::run_translated_session(
                "Army Men 3D translated ALP1", hidden, frame_limit, capture, exe,
                session_settings(config, hidden, video_options));
#else
            throw std::invalid_argument("translated session requires AM3D_RECOMP_EXE at configure time");
#endif
        }
        if (!disc_root.empty() && !std::filesystem::is_directory(disc_root))
            throw std::invalid_argument("disc root does not exist: " + disc_root.string());
        if (!synthetic && disc_root.empty()) {
            if (std::filesystem::is_directory("build/disc")) disc_root = "build/disc";
            else if (std::filesystem::is_directory("disc")) disc_root = "disc";
        }
        am3d::platform::NativeSession session;
        if (alp1) {
            am3d::platform::enter_alp1_session(session, disc_root);
            std::cout << "ALP1 development entry: spawn_source="
                      << (session.spawn_from_pad ? "owner-pad" : "synthetic")
                      << " x=" << session.world.x << " z=" << session.world.z
                      << " heading=" << session.world.heading
                      << " terrain=" << (session.spawn_ground ? "owner-map-triangle" : "synthetic-triangle")
                      << " startup_trigger="
                      << (session.startup_trigger_armed ? "armed" : "off")
                      << "\n";
        }
        const auto front = alp1 ? std::vector<std::uint8_t>{} :
            am3d::platform::load_front_tim_disc_bytes(disc_root);
        am3d::platform::SdlPlatform host(alp1 ? "Army Men 3D ALP1 development - ground triangle" :
            "Army Men 3D native session - diagnostic", 640, 480, hidden);
        am3d::platform::FillVram vram;
        am3d::exe::DisplayBufferState display;
        display.buffers = {{1, 0, 0}, {std::nullopt, 0, 256}};
        display.width = display.right = 512;
        display.height = display.bottom = 240;
        display.mode = 2;
        display.buffer_count = 2;
        am3d::exe::clear_display_buffers(0, display, host, vram);
        while (!session.quit && (frame_limit == 0 || session.frames < frame_limit)) {
            am3d::platform::step_native_session(session, host.poll());
            if (session.quit) break;
            am3d::platform::draw_native_session(session,
                am3d::exe::drawing_fill_state(display), vram, front.data(), front.size());
            am3d::exe::advance_display_buffers(display, host);
            host.present(vram);
            if (!hidden) host.wait_next_frame(std::chrono::nanoseconds(16666667));
        }
        if (capture && session.frames != 0) {
            std::filesystem::create_directories("build/platform");
            host.save_frame("build/platform/native_session.bmp");
        }
        std::cout << "Native diagnostic: frames=" << session.frames
                  << " x=" << session.x << " y=" << session.y
                  << " alternate=" << session.alternate_color
                  << " quit=" << session.quit << '\n';
        if (alp1) std::cout << "ALP1 world: x=" << session.world.x
                           << " z=" << session.world.z
                           << " heading=" << session.world.heading << '\n';
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "error: " << e.what() << '\n';
        return 1;
    }
}
