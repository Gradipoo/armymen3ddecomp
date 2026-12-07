// SPDX-License-Identifier: GPL-3.0-or-later
#include "sdl_platform.hpp"
#include "display_clear.hpp"
#include "native_session.hpp"
#include <SDL.h>
#include <iostream>
#include <stdexcept>

using namespace am3d;

int main() {
    try {
        SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
        platform::SdlPlatform host("Platform integration test", 128, 128, true);
        platform::FillVram vram;
        exe::fill_display(0x0000ffu, {0, 0, 0, 0, 512, 240}, vram);
        host.present(vram, 0, 0, 512, 240);
        int width = 0, height = 0;
        const auto pixels = host.readback(width, height);
        if (width != 128 || height != 128 || pixels[64 * width + 64] != 0xffff0000u ||
            pixels[0] != 0xff000000u) return 1;

        // The selected page is displayed while the next page becomes the draw target.
        exe::fill_display(0x00ff00u, {0, 256, 0, 0, 512, 240}, vram);
        exe::DisplayBufferState buffers;
        buffers.buffers = {{1, 0, 0}, {std::nullopt, 0, 256}};
        buffers.width = buffers.right = 512;
        buffers.height = buffers.bottom = 240;
        buffers.mode = 2;
        buffers.buffer_count = 2;
        exe::clear_display_buffers(0, buffers, host, vram);
        if (vram.pixel(0, 0) != 0 || vram.pixel(0, 256) != 0 || buffers.drawing != 0) return 8;
        exe::fill_display(0x0000ffu, {0, 0, 0, 0, 512, 240}, vram);
        exe::fill_display(0x00ff00u, {0, 256, 0, 0, 512, 240}, vram);
        exe::advance_display_buffers(buffers, host);
        host.present(vram);
        if (host.readback(width, height)[64 * width + 64] != 0xffff0000u ||
            host.drawing_environment().y != 256) return 6;
        exe::advance_display_buffers(buffers, host);
        host.present(vram);
        if (host.readback(width, height)[64 * width + 64] != 0xff00ff00u ||
            host.drawing_environment().y != 0) return 7;

        const int device = SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER,
            SDL_CONTROLLER_AXIS_MAX, SDL_CONTROLLER_BUTTON_MAX, 0);
        if (device < 0) throw std::runtime_error(SDL_GetError());
        SDL_Joystick* joystick = SDL_JoystickOpen(device);
        if (!joystick) throw std::runtime_error(SDL_GetError());
        SDL_JoystickSetVirtualAxis(joystick, SDL_CONTROLLER_AXIS_TRIGGERLEFT, -32768);
        SDL_JoystickSetVirtualAxis(joystick, SDL_CONTROLLER_AXIS_TRIGGERRIGHT, -32768);
        host.poll();
        SDL_JoystickSetVirtualButton(joystick, SDL_CONTROLLER_BUTTON_A, 1);
        SDL_JoystickSetVirtualButton(joystick, SDL_CONTROLLER_BUTTON_DPAD_RIGHT, 1);
        SDL_JoystickSetVirtualAxis(joystick, SDL_CONTROLLER_AXIS_TRIGGERLEFT, 32767);
        const auto held = host.poll();
        constexpr std::uint16_t held_mask = (1u << 14) | (1u << 5) | (1u << 8);
        if (!held.connected || held.held() != held_mask || held.pressed != held_mask ||
            held.released) return 11;
        const auto repeated = host.poll();
        if (!repeated.connected || repeated.held() != held_mask || repeated.pressed ||
            repeated.released) return 12;
        platform::NativeSession session;
        platform::step_native_session(session, held);
        platform::step_native_session(session, repeated);
        if (session.x != 242 || session.frames != 2 || !session.alternate_color) return 14;
        platform::draw_native_session(session, exe::drawing_fill_state(buffers),
                                      vram, nullptr, 0);
        exe::advance_display_buffers(buffers, host);
        host.present(vram);
        if ((held.buttons & (1u << 14)) || (held.buttons & (1u << 5)) ||
            (held.buttons & (1u << 8))) return 2;
        SDL_JoystickSetVirtualButton(joystick, SDL_CONTROLLER_BUTTON_A, 0);
        SDL_JoystickSetVirtualButton(joystick, SDL_CONTROLLER_BUTTON_DPAD_RIGHT, 0);
        SDL_JoystickSetVirtualAxis(joystick, SDL_CONTROLLER_AXIS_TRIGGERLEFT, -32768);
        const auto released = host.poll();
        if (released.buttons != 0xffff || !released.connected || released.pressed ||
            released.released != held_mask) return 3;
        SDL_JoystickSetVirtualButton(joystick, SDL_CONTROLLER_BUTTON_A, 1);
        if (host.poll().pressed != (1u << 14)) return 13;
        SDL_JoystickClose(joystick);
        SDL_JoystickDetachVirtual(device);
        const auto unplugged = host.poll();
        if (unplugged.buttons != 0xffff || unplugged.connected || unplugged.pressed ||
            unplugged.released != (1u << 14)) return 4;

        exe::fill_display(0x0000ffu, {0, 0, 0, 0, 512, 240}, vram);
        platform::SdlPlatform wide("Widescreen", 1280, 720, true);
        wide.present(vram, 0, 0, 512, 240);
        const auto wide_pixels = wide.readback(width, height);
        if (width != 1280 || height != 720 || wide_pixels[0] != 0xff000000u ||
            wide_pixels[360 * 1280 + 640] != 0xffff0000u) return 15;

        // Keyboard and mouse from host settings become pad bits.
        auto settings = platform::default_host_settings();
        settings.video.width = 1000;
        settings.video.height = 700;
        settings.video.scaling = platform::ScalingMode::integer;
        settings.input.mouse_capture = false;
        settings.input.mouse_steer = 0.05;
        platform::SdlPlatform keyed("Keyboard", settings, true);
        // A bound keyboard is a plugged in pad before the first key, as in a replay.
        const auto idle = keyed.poll();
        if (!idle.connected || idle.buttons != 0xffff) return 20;
        SDL_Event key{};
        key.type = SDL_KEYDOWN;
        key.key.windowID = 0;
        key.key.keysym.scancode = SDL_SCANCODE_W;
        SDL_PushEvent(&key);
        key.key.keysym.scancode = SDL_SCANCODE_E;
        SDL_PushEvent(&key);
        const auto keys_down = keyed.poll();
        if (!keys_down.connected || keys_down.buttons != static_cast<std::uint16_t>(~((1u << 4) | (1u << 15))))
            return 16;
        key.type = SDL_KEYUP;
        key.key.keysym.scancode = SDL_SCANCODE_W;
        SDL_PushEvent(&key);
        key.key.keysym.scancode = SDL_SCANCODE_E;
        SDL_PushEvent(&key);
        SDL_Event motion{};
        motion.type = SDL_MOUSEMOTION;
        motion.motion.xrel = 20;
        SDL_PushEvent(&motion);
        SDL_Event click{};
        click.type = SDL_MOUSEBUTTONDOWN;
        click.button.button = SDL_BUTTON_LEFT;
        SDL_PushEvent(&click);
        const auto steered = keyed.poll();
        if (steered.buttons != static_cast<std::uint16_t>(~((1u << 5) | (1u << 14)))) return 17;
        click.type = SDL_MOUSEBUTTONUP;
        SDL_PushEvent(&click);
        if (keyed.poll().buttons != 0xffff) return 18;

        // Integer scaling: 240 lines fit twice in 700, so the picture is 640 by 480.
        keyed.present(vram, 0, 0, 512, 240);
        const auto scaled = keyed.readback(width, height);
        if (width != 1000 || height != 700 || scaled[350 * 1000 + 170] != 0xff000000u ||
            scaled[350 * 1000 + 190] != 0xffff0000u || scaled[100 * 1000 + 500] != 0xff000000u ||
            scaled[120 * 1000 + 500] != 0xffff0000u) return 19;

        host.wait_next_frame(std::chrono::milliseconds(1));
        SDL_Event quit{};
        quit.type = SDL_QUIT;
        if (SDL_PushEvent(&quit) != 1 || !host.poll().quit) return 5;
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 10;
    }
}
