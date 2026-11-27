// SPDX-License-Identifier: GPL-3.0-or-later
#define SDL_MAIN_HANDLED
#include <SDL.h>
#ifdef __APPLE__
#include <CommonCrypto/CommonDigest.h>
#endif
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iomanip>
#include <vector>

namespace {

class Presenter {
public:
    ~Presenter() {
        if (texture) SDL_DestroyTexture(texture);
        if (renderer) SDL_DestroyRenderer(renderer);
        if (window) SDL_DestroyWindow(window);
        if (initialized) SDL_QuitSubSystem(SDL_INIT_VIDEO);
    }

    bool draw(const std::uint16_t* vram, int x, int y, int width, int height) {
        if (!window && !open(width, height)) return false;
        if (width != width_ || height != height_) return false;
        for (int row = 0; row < height; ++row) {
            for (int col = 0; col < width; ++col) {
                const auto color = vram[(y + row) * 1024 + x + col];
                const auto expand = [](unsigned channel) { return (channel << 3) | (channel >> 2); };
                pixels[row * width + col] = 0xff000000u | (expand(color & 31) << 16) |
                    (expand((color >> 5) & 31) << 8) | expand((color >> 10) & 31);
            }
        }
        if (SDL_UpdateTexture(texture, nullptr, pixels.data(), width * 4) != 0) return false;
        return show();
    }

    bool events(bool wait) const {
        SDL_Event event;
        while (wait ? SDL_WaitEvent(&event) : SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT ||
                (event.type == SDL_WINDOWEVENT && event.window.event == SDL_WINDOWEVENT_CLOSE))
                return false;
            if (event.type == SDL_WINDOWEVENT && event.window.event == SDL_WINDOWEVENT_EXPOSED &&
                !show())
                return false;
        }
        return !wait;
    }

private:
    bool open(int width, int height) {
        SDL_SetMainReady();
        if (SDL_InitSubSystem(SDL_INIT_VIDEO) != 0) return false;
        initialized = true;
        SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0");
        window = SDL_CreateWindow("Army Men 3D - Legal Screen", SDL_WINDOWPOS_CENTERED,
            SDL_WINDOWPOS_CENTERED, width * scale, height * scale, SDL_WINDOW_SHOWN);
        if (!window) return false;
        renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);
        if (!renderer) return false;
        texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888,
                                    SDL_TEXTUREACCESS_STREAMING, width, height);
        if (!texture || SDL_SetTextureScaleMode(texture, SDL_ScaleModeNearest) != 0) return false;
        pixels.resize(static_cast<std::size_t>(width) * height);
        width_ = width;
        height_ = height;
        return true;
    }

    bool show() const {
        if (SDL_RenderCopy(renderer, texture, nullptr, nullptr) != 0) return false;
        if (!hashed && !hash_rendered_frame()) return false;
        SDL_RenderPresent(renderer);
        return true;
    }

    bool hash_rendered_frame() const {
#ifdef __APPLE__
        int width, height;
        if (SDL_GetRendererOutputSize(renderer, &width, &height) != 0) return false;
        if (width != width_ * scale || height != height_ * scale) {
            SDL_SetError("legal-screen output is not the expected integer scale");
            return false;
        }
        std::vector<std::uint8_t> rgba(static_cast<std::size_t>(width) * height * 4);
        if (SDL_RenderReadPixels(renderer, nullptr, SDL_PIXELFORMAT_RGBA32,
                                rgba.data(), width * 4) != 0) return false;
        unsigned char digest[CC_SHA256_DIGEST_LENGTH];
        CC_SHA256(rgba.data(), static_cast<CC_LONG>(rgba.size()), digest);
        std::ofstream output("build/window-screenshot.sha256");
        for (unsigned byte : digest) output << std::hex << std::setw(2) << std::setfill('0') << byte;
        output << '\n';
        if (!output) {
            SDL_SetError("could not write the legal-screen screenshot hash");
            return false;
        }
#endif
        hashed = true;
        return true;
    }

    static constexpr int scale = 2;
    mutable bool hashed = false;
    bool initialized = false;
    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;
    SDL_Texture* texture = nullptr;
    int width_ = 0;
    int height_ = 0;
    std::vector<std::uint32_t> pixels;
};

Presenter presenter;

}  // namespace

bool hybrid_sdl_present(const std::uint16_t* vram, int x, int y, int width, int height) {
    if (presenter.draw(vram, x, y, width, height)) return true;
    std::fprintf(stderr, "legal-screen SDL presentation failed: %s\n", SDL_GetError());
    return false;
}

bool hybrid_sdl_events(bool wait) {
    return presenter.events(wait);
}
