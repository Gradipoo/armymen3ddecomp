// SPDX-License-Identifier: GPL-3.0-or-later
#include "sdl_platform.hpp"
#include "host_input.hpp"
#include <SDL.h>
#include <algorithm>
#include <array>
#include <iostream>
#include <stdexcept>
#include <thread>

namespace am3d::platform {
namespace {
std::runtime_error error(const char* operation) {
    return std::runtime_error(std::string(operation) + ": " + SDL_GetError());
}
}

struct SdlPlatform::Impl {
    bool quit_pending = false;
    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;
    SDL_Texture* texture = nullptr;
    SDL_GameController* controller = nullptr;
    unsigned texture_width = 0;
    unsigned texture_height = 0;
    std::vector<std::uint32_t> pixels;
    std::chrono::steady_clock::time_point deadline = std::chrono::steady_clock::now();
    bool initialized = false;
    bool paced = false;
    exe::DisplayEnvironment display{};
    exe::DrawEnvironment drawing{};
    bool have_display = false;
    PadState pad{};
    HostInputMap input;
    VideoSettings video;
    bool mouse_capture = false;
    bool captured = false;
    PromptLabels prompt_labels;
    bool keyboard_prompts = false;
    std::uint16_t last_keyboard = 0xffff;
    std::uint16_t last_controller = 0xffff;

    void follow_device(std::uint16_t keyboard, std::uint16_t controller) {
        keyboard_prompts = prompts_follow_keyboard(keyboard_prompts, last_keyboard, keyboard, last_controller,
                                                   controller);
        last_keyboard = keyboard;
        last_controller = controller;
    }

    ~Impl() {
        if (captured) SDL_SetRelativeMouseMode(SDL_FALSE);
        if (controller) SDL_GameControllerClose(controller);
        if (texture) SDL_DestroyTexture(texture);
        if (renderer) SDL_DestroyRenderer(renderer);
        if (window) SDL_DestroyWindow(window);
        if (initialized) SDL_QuitSubSystem(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER);
    }

    void open_controller() {
        if (controller && !SDL_GameControllerGetAttached(controller)) {
            SDL_GameControllerClose(controller);
            controller = nullptr;
        }
        if (controller) return;
        for (int i = 0; i < SDL_NumJoysticks(); ++i) {
            if (SDL_IsGameController(i)) {
                controller = SDL_GameControllerOpen(i);
                if (controller) break;
            }
        }
    }

    void draw_view(int width, int height) const {
        if (!texture || width <= 0 || height <= 0) throw std::runtime_error("no display frame available");
        // The active GPU rectangle is a 4:3 TV picture. A 16:9 window
        // pillarboxes that picture. Do not use square framebuffer pixels.
        SDL_Rect destination{0, 0, width, height};
        if (video.scaling == ScalingMode::integer && texture_height != 0) {
            // Whole multiples of the scanline count, at 4:3.
            const int lines = static_cast<int>(texture_height);
            const int base_width = lines * 4 / 3;
            const int scale = std::max(1, std::min(width / base_width, height / lines));
            destination.w = base_width * scale;
            destination.h = lines * scale;
            destination.x = (width - destination.w) / 2;
            destination.y = (height - destination.h) / 2;
        } else if (width * 3 > height * 4) {
            destination.w = height * 4 / 3;
            destination.x = (width - destination.w) / 2;
        } else {
            destination.h = width * 3 / 4;
            destination.y = (height - destination.h) / 2;
        }
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        if (SDL_RenderClear(renderer) != 0 || SDL_RenderCopy(renderer, texture, nullptr, &destination) != 0)
            throw error("render view");
    }

    void set_captured(bool on) {
        if (captured == on) return;
        captured = on;
        SDL_SetRelativeMouseMode(on ? SDL_TRUE : SDL_FALSE);
        if (!on) input.release_all();
    }

    void toggle_fullscreen() {
        const bool on = (SDL_GetWindowFlags(window) &
                         (SDL_WINDOW_FULLSCREEN | SDL_WINDOW_FULLSCREEN_DESKTOP)) != 0;
        const Uint32 mode = video.fullscreen == FullscreenMode::exclusive ? SDL_WINDOW_FULLSCREEN
                                                                         : SDL_WINDOW_FULLSCREEN_DESKTOP;
        SDL_SetWindowFullscreen(window, on ? 0 : mode);
    }

    void bind(const InputSettings& settings) {
        for (const auto& [name, button] : settings.keys) {
            const SDL_Scancode code = SDL_GetScancodeFromName(name.c_str());
            if (code == SDL_SCANCODE_UNKNOWN) {
                std::cerr << "settings: unknown key name " << name << '\n';
                continue;
            }
            input.bind_key(static_cast<int>(code), pad_button_bit(button));
        }
        for (const auto& [name, button] : settings.mouse_buttons) {
            int sdl_button = 0;
            if (name == "left") sdl_button = SDL_BUTTON_LEFT;
            else if (name == "middle") sdl_button = SDL_BUTTON_MIDDLE;
            else if (name == "right") sdl_button = SDL_BUTTON_RIGHT;
            else if (name == "x1") sdl_button = SDL_BUTTON_X1;
            else if (name == "x2") sdl_button = SDL_BUTTON_X2;
            input.bind_mouse_button(sdl_button, pad_button_bit(button));
        }
        input.set_mouse_steer(settings.mouse_steer);
        mouse_capture = settings.mouse_capture;
        prompt_labels = am3d::platform::prompt_labels(settings.keys, settings.mouse_buttons);
    }

    void handle(const SDL_Event& event, PadState& state) {
        switch (event.type) {
        case SDL_KEYDOWN:
        case SDL_KEYUP: {
            const bool down = event.type == SDL_KEYDOWN;
            const auto code = event.key.keysym.scancode;
            if (down && !event.key.repeat &&
                (code == SDL_SCANCODE_F11 ||
                 (code == SDL_SCANCODE_RETURN && (event.key.keysym.mod & KMOD_ALT)))) {
                toggle_fullscreen();
                return;
            }
            if (code == SDL_SCANCODE_ESCAPE && captured) {
                if (down) set_captured(false);
                return;
            }
            if (!event.key.repeat) input.key(static_cast<int>(code), down);
            return;
        }
        case SDL_MOUSEBUTTONDOWN:
            if (mouse_capture && !captured && !(SDL_GetWindowFlags(window) & SDL_WINDOW_HIDDEN)) {
                // The click that captures the mouse is not passed to the game.
                set_captured(true);
                return;
            }
            input.mouse_button(event.button.button, true);
            return;
        case SDL_MOUSEBUTTONUP:
            input.mouse_button(event.button.button, false);
            return;
        case SDL_MOUSEMOTION:
            if (captured || !mouse_capture) input.mouse_motion(event.motion.xrel);
            return;
        case SDL_WINDOWEVENT:
            if (event.window.windowID != SDL_GetWindowID(window)) return;
            if (event.window.event == SDL_WINDOWEVENT_CLOSE) state.quit = true;
            if (event.window.event == SDL_WINDOWEVENT_FOCUS_LOST) {
                set_captured(false);
                input.release_all();
            }
            return;
        case SDL_QUIT:
            state.quit = true;
            return;
        default:
            return;
        }
    }
};

SdlPlatform::SdlPlatform(const char* title, int width, int height, bool hidden)
    : impl_(std::make_unique<Impl>()) {
    if (width <= 0 || height <= 0) throw std::invalid_argument("invalid window size");
    SDL_SetMainReady();
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0");
    if (SDL_InitSubSystem(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) != 0) throw error("SDL init");
    impl_->initialized = true;
    impl_->window = SDL_CreateWindow(title, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        width, height, SDL_WINDOW_RESIZABLE | (hidden ? SDL_WINDOW_HIDDEN : SDL_WINDOW_SHOWN));
    if (!impl_->window) throw error("create window");
    impl_->renderer = SDL_CreateRenderer(impl_->window, -1, SDL_RENDERER_ACCELERATED);
    if (!impl_->renderer) impl_->renderer = SDL_CreateRenderer(impl_->window, -1, SDL_RENDERER_SOFTWARE);
    if (!impl_->renderer) throw error("create renderer");
    impl_->open_controller();
}

SdlPlatform::SdlPlatform(const char* title, const HostSettings& settings, bool hidden)
    : impl_(std::make_unique<Impl>()) {
    const auto& video = settings.video;
    if (video.width <= 0 || video.height <= 0) throw std::invalid_argument("invalid window size");
    SDL_SetMainReady();
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, video.scaling == ScalingMode::linear ? "1" : "0");
    if (SDL_InitSubSystem(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) != 0) throw error("SDL init");
    impl_->initialized = true;
    impl_->video = video;
    const int display = video.display < SDL_GetNumVideoDisplays() ? video.display : 0;
    Uint32 flags = SDL_WINDOW_RESIZABLE | (hidden ? SDL_WINDOW_HIDDEN : SDL_WINDOW_SHOWN);
    if (!hidden && video.fullscreen == FullscreenMode::desktop) flags |= SDL_WINDOW_FULLSCREEN_DESKTOP;
    impl_->window = SDL_CreateWindow(title, SDL_WINDOWPOS_CENTERED_DISPLAY(display),
        SDL_WINDOWPOS_CENTERED_DISPLAY(display), video.width, video.height, flags);
    if (!impl_->window) throw error("create window");
    if (!hidden && video.fullscreen == FullscreenMode::exclusive) {
        SDL_DisplayMode wanted{};
        wanted.w = video.width;
        wanted.h = video.height;
        SDL_DisplayMode closest{};
        if (SDL_GetClosestDisplayMode(display, &wanted, &closest) != nullptr)
            SDL_SetWindowDisplayMode(impl_->window, &closest);
        if (SDL_SetWindowFullscreen(impl_->window, SDL_WINDOW_FULLSCREEN) != 0)
            SDL_SetWindowFullscreen(impl_->window, SDL_WINDOW_FULLSCREEN_DESKTOP);
    }
    impl_->renderer = SDL_CreateRenderer(impl_->window, -1, SDL_RENDERER_ACCELERATED);
    if (!impl_->renderer) impl_->renderer = SDL_CreateRenderer(impl_->window, -1, SDL_RENDERER_SOFTWARE);
    if (!impl_->renderer) throw error("create renderer");
    impl_->bind(settings.input);
    impl_->open_controller();
}

SdlPlatform::~SdlPlatform() = default;

std::filesystem::path SdlPlatform::default_settings_path() {
    char* folder = SDL_GetPrefPath("am3d", "native");
    if (!folder) return {};
    std::filesystem::path path = std::filesystem::path(folder) / "settings.ini";
    SDL_free(folder);
    return path;
}

void SdlPlatform::apply_display(const exe::DisplayEnvironment& environment) {
    impl_->display = environment;
    impl_->have_display = true;
}

void SdlPlatform::apply_draw(const exe::DrawEnvironment& environment) {
    impl_->drawing = environment;
}

const exe::DrawEnvironment& SdlPlatform::drawing_environment() const {
    return impl_->drawing;
}

void SdlPlatform::present(const FillVram& vram) {
    if (!impl_->have_display) throw std::runtime_error("display environment not set");
    if (impl_->display.interlaced) throw std::invalid_argument("interlaced display is not implemented");
    if (impl_->display.rgb24) throw std::invalid_argument("24-bit display is not implemented");
    present(vram, impl_->display.x & 1023, impl_->display.y & 511,
        impl_->display.width, impl_->display.height);
}

const PromptLabels* SdlPlatform::prompts() const {
    switch (impl_->video.prompts) {
    case PromptMode::keyboard: return &impl_->prompt_labels;
    case PromptMode::controller: return nullptr;
    default: return impl_->keyboard_prompts ? &impl_->prompt_labels : nullptr;
    }
}

bool SdlPlatform::pump() {
    PadState ignored;
    SDL_Event event;
    while (SDL_PollEvent(&event)) impl_->handle(event, ignored);
    if (ignored.quit) impl_->quit_pending = true;
    return impl_->quit_pending;
}

PadState SdlPlatform::poll() {
    PadState state;
    SDL_Event event;
    while (SDL_PollEvent(&event)) impl_->handle(event, state);
    if (impl_->quit_pending) state.quit = true;
    impl_->open_controller();
    SDL_GameControllerUpdate();
    // Keyboard and mouse share the pad word with a controller.
    const auto keyboard = static_cast<std::uint16_t>(~impl_->input.frame_mask());
    state.buttons = keyboard;
    if (!impl_->controller) {
        impl_->pad = advance_pad_state(impl_->pad, impl_->input.bound(), state.buttons, state.quit);
        impl_->pad.keyboard = keyboard;
        impl_->follow_device(keyboard, 0xffff);
        return impl_->pad;
    }
    std::uint16_t controller = 0xffff;
    const std::array<SDL_GameControllerButton, 16> mapping{
        SDL_CONTROLLER_BUTTON_BACK, SDL_CONTROLLER_BUTTON_LEFTSTICK, SDL_CONTROLLER_BUTTON_RIGHTSTICK,
        SDL_CONTROLLER_BUTTON_START, SDL_CONTROLLER_BUTTON_DPAD_UP, SDL_CONTROLLER_BUTTON_DPAD_RIGHT,
        SDL_CONTROLLER_BUTTON_DPAD_DOWN, SDL_CONTROLLER_BUTTON_DPAD_LEFT,
        SDL_CONTROLLER_BUTTON_INVALID, SDL_CONTROLLER_BUTTON_INVALID,
        SDL_CONTROLLER_BUTTON_LEFTSHOULDER, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER,
        SDL_CONTROLLER_BUTTON_Y, SDL_CONTROLLER_BUTTON_B, SDL_CONTROLLER_BUTTON_A, SDL_CONTROLLER_BUTTON_X,
    };
    for (unsigned bit = 0; bit < mapping.size(); ++bit) {
        if (mapping[bit] != SDL_CONTROLLER_BUTTON_INVALID &&
            SDL_GameControllerGetButton(impl_->controller, mapping[bit])) {
            controller &= static_cast<std::uint16_t>(~(1u << bit));
        }
    }
    if (SDL_GameControllerGetAxis(impl_->controller, SDL_CONTROLLER_AXIS_TRIGGERLEFT) > 8192)
        controller &= static_cast<std::uint16_t>(~(1u << 8));
    if (SDL_GameControllerGetAxis(impl_->controller, SDL_CONTROLLER_AXIS_TRIGGERRIGHT) > 8192)
        controller &= static_cast<std::uint16_t>(~(1u << 9));
    state.buttons &= controller;
    impl_->pad = advance_pad_state(impl_->pad, true, state.buttons, state.quit);
    impl_->pad.keyboard = keyboard;
    impl_->pad.controller = controller;
    impl_->pad.has_controller = true;
    impl_->follow_device(keyboard, controller);
    return impl_->pad;
}

void SdlPlatform::present(const FillVram& vram, unsigned x, unsigned y, unsigned width, unsigned height) {
    if (!width || !height || width > FillVram::width || height > FillVram::height ||
        x >= FillVram::width || y >= FillVram::height) throw std::invalid_argument("invalid display view");
    if (width != impl_->texture_width || height != impl_->texture_height) {
        if (impl_->texture) SDL_DestroyTexture(impl_->texture);
        impl_->texture = SDL_CreateTexture(impl_->renderer, SDL_PIXELFORMAT_ARGB8888,
            SDL_TEXTUREACCESS_STREAMING, static_cast<int>(width), static_cast<int>(height));
        if (!impl_->texture) throw error("create texture");
        impl_->texture_width = width;
        impl_->texture_height = height;
        impl_->pixels.resize(width * height);
    }
    for (unsigned row = 0; row < height; ++row) {
        for (unsigned col = 0; col < width; ++col) {
            impl_->pixels[row * width + col] = vram.argb((x + col) & 1023, (y + row) & 511);
        }
    }
    if (SDL_UpdateTexture(impl_->texture, nullptr, impl_->pixels.data(), width * 4) != 0)
        throw error("update texture");
    int output_width = 0, output_height = 0;
    if (SDL_GetRendererOutputSize(impl_->renderer, &output_width, &output_height) != 0)
        throw error("renderer output size");
    if (output_width <= 0 || output_height <= 0) return;
    impl_->draw_view(output_width, output_height);
    SDL_RenderPresent(impl_->renderer);
}

void SdlPlatform::wait_next_frame(std::chrono::nanoseconds period) {
    if (period.count() <= 0) throw std::invalid_argument("frame period must be positive");
    const auto now = std::chrono::steady_clock::now();
    if (!impl_->paced || impl_->deadline < now - period * 4) impl_->deadline = now;
    impl_->paced = true;
    impl_->deadline += period;
    std::this_thread::sleep_until(impl_->deadline);
}

std::vector<std::uint32_t> SdlPlatform::readback(int& width, int& height) const {
    if (SDL_GetRendererOutputSize(impl_->renderer, &width, &height) != 0) throw error("readback size");
    // Present invalidates the back buffer on some renderers. Redraw before reading.
    impl_->draw_view(width, height);
    std::vector<std::uint32_t> pixels(static_cast<std::size_t>(width) * height);
    if (SDL_RenderReadPixels(impl_->renderer, nullptr, SDL_PIXELFORMAT_ARGB8888,
        pixels.data(), width * 4) != 0) throw error("read frame");
    return pixels;
}

void SdlPlatform::save_frame(const std::string& path) const {
    int width, height;
    auto pixels = readback(width, height);
    SDL_Surface* surface = SDL_CreateRGBSurfaceWithFormatFrom(pixels.data(), width, height,
        32, width * 4, SDL_PIXELFORMAT_ARGB8888);
    if (!surface) throw error("capture surface");
    const int result = SDL_SaveBMP(surface, path.c_str());
    SDL_FreeSurface(surface);
    if (result != 0) throw error("save frame");
}

}
