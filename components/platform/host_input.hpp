// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <array>
#include <cstdint>

namespace am3d::platform {

// Keyboard and mouse state folded into one PS1 digital pad word per
// frame. Codes are host key codes below kKeyCodes (SDL scancodes in the
// SDL backend). Masks are active high: bit set means held.
class HostInputMap {
public:
    static constexpr int kKeyCodes = 512;
    static constexpr int kMouseButtons = 8;

    void bind_key(int code, int pad_bit);
    void bind_mouse_button(int button, int pad_bit);
    // Turn pulses per mouse count. 0 turns mouse steering off.
    void set_mouse_steer(double pulses_per_count);

    void key(int code, bool down);
    void mouse_button(int button, bool down);
    void mouse_motion(int dx);
    // Focus loss or a released mouse capture drops every held input.
    void release_all();

    // True once any bound key or mouse input has been seen.
    bool used() const { return used_; }
    // True when any key, mouse button or mouse steering is bound. A
    // bound keyboard is a pad that is plugged in from the first frame,
    // so a recording never starts with an unplugged stretch that a
    // replay cannot reproduce.
    bool bound() const { return bound_; }

    // Held pad bits for the next VBlank. Mouse motion turns as at most
    // one Left or Right pulse per frame, like tapping the d-pad. A
    // held turn key wins over the mouse in the same direction.
    std::uint16_t frame_mask();

private:
    std::array<std::uint16_t, kKeyCodes> key_bits_{};
    std::array<std::uint16_t, kMouseButtons> mouse_bits_{};
    std::array<bool, kKeyCodes> keys_down_{};
    std::array<bool, kMouseButtons> mouse_down_{};
    double steer_ = 0.0;
    double turn_ = 0.0;
    bool used_ = false;
    bool bound_ = false;
};

}  // namespace am3d::platform
