// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "fill_vram.hpp"
#include "display_buffers.hpp"
#include "pad_state.hpp"
#include "host_settings.hpp"
#include "prompt_glyphs.hpp"
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

namespace am3d::platform {

class SdlPlatform : public exe::DisplayEnvironmentGpu {
public:
    SdlPlatform(const char* title, int window_width, int window_height, bool hidden = false);
    // Window, fullscreen, scaling and keyboard and mouse bindings from the
    // host settings. A key or button name SDL does not know is skipped.
    SdlPlatform(const char* title, const HostSettings& settings, bool hidden = false);
    ~SdlPlatform();
    SdlPlatform(const SdlPlatform&) = delete;
    SdlPlatform& operator=(const SdlPlatform&) = delete;

    PadState poll();

    // Key cap labels while the button glyphs should show keys, else null.
    // Follows [video] prompts: auto switches to the device the player last
    // pressed a button on. Presentation only.
    const PromptLabels* prompts() const;

    // Handles window, key and mouse events without taking a pad frame, so

    // held keys and mouse motion carry to the next poll. Returns true once

    // the window asked to close; the next poll reports it too.

    bool pump();
    void apply_display(const exe::DisplayEnvironment& environment) override;
    void apply_draw(const exe::DrawEnvironment& environment) override;
    const exe::DrawEnvironment& drawing_environment() const;
    void present(const FillVram& vram);
    void present(const FillVram& vram, unsigned x, unsigned y, unsigned width, unsigned height);
    void wait_next_frame(std::chrono::nanoseconds period);
    std::vector<std::uint32_t> readback(int& width, int& height) const;
    void save_frame(const std::string& path) const;

    // settings.ini in the per user folder SDL picks for this program, or
    // an empty path when SDL cannot name one.
    static std::filesystem::path default_settings_path();

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
