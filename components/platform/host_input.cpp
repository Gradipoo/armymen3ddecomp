// SPDX-License-Identifier: GPL-3.0-or-later
#include "host_input.hpp"

#include <algorithm>

namespace am3d::platform {
namespace {

constexpr int kRightBit = 5;
constexpr int kLeftBit = 7;
// A pulse fires once the accumulated turn reaches half a pulse, so a
// small flick still turns once. A pulse never carries the remainder
// past zero, so one direction cannot trigger the other. At most this
// much turn is banked, so a quick flick keeps turning for up to 12
// frames, about a fifth of a second, at the same rate as a held key.
constexpr double kPulseThreshold = 0.5;
constexpr double kMaxBankedTurn = 12.0;
// With no motion the leftover fraction fades, so the turn stops soon
// after the mouse stops.
constexpr double kIdleDecay = 0.5;

}  // namespace

void HostInputMap::bind_key(int code, int pad_bit) {
    if (code < 0 || code >= kKeyCodes || pad_bit < 0 || pad_bit > 15) return;
    key_bits_[code] = static_cast<std::uint16_t>(key_bits_[code] | (1u << pad_bit));
    bound_ = true;
}

void HostInputMap::bind_mouse_button(int button, int pad_bit) {
    if (button < 0 || button >= kMouseButtons || pad_bit < 0 || pad_bit > 15) return;
    mouse_bits_[button] = static_cast<std::uint16_t>(mouse_bits_[button] | (1u << pad_bit));
    bound_ = true;
}

void HostInputMap::set_mouse_steer(double pulses_per_count) {
    steer_ = std::max(0.0, pulses_per_count);
    if (steer_ > 0.0) bound_ = true;
}

void HostInputMap::key(int code, bool down) {
    if (code < 0 || code >= kKeyCodes || key_bits_[code] == 0) return;
    keys_down_[code] = down;
    used_ = true;
}

void HostInputMap::mouse_button(int button, bool down) {
    if (button < 0 || button >= kMouseButtons || mouse_bits_[button] == 0) return;
    mouse_down_[button] = down;
    used_ = true;
}

void HostInputMap::mouse_motion(int dx) {
    if (steer_ <= 0.0 || dx == 0) return;
    turn_ = std::clamp(turn_ + dx * steer_, -kMaxBankedTurn, kMaxBankedTurn);
    used_ = true;
}

void HostInputMap::release_all() {
    keys_down_.fill(false);
    mouse_down_.fill(false);
    turn_ = 0.0;
}

std::uint16_t HostInputMap::frame_mask() {
    std::uint16_t held = 0;
    for (int code = 0; code < kKeyCodes; ++code) {
        if (keys_down_[code]) held = static_cast<std::uint16_t>(held | key_bits_[code]);
    }
    for (int button = 0; button < kMouseButtons; ++button) {
        if (mouse_down_[button]) held = static_cast<std::uint16_t>(held | mouse_bits_[button]);
    }
    const bool key_turn = (held & ((1u << kLeftBit) | (1u << kRightBit))) != 0;
    if (turn_ >= kPulseThreshold) {
        if (!key_turn) held = static_cast<std::uint16_t>(held | (1u << kRightBit));
        turn_ = std::max(0.0, turn_ - 1.0);
    } else if (turn_ <= -kPulseThreshold) {
        if (!key_turn) held = static_cast<std::uint16_t>(held | (1u << kLeftBit));
        turn_ = std::min(0.0, turn_ + 1.0);
    } else {
        turn_ *= kIdleDecay;
    }
    return held;
}

}  // namespace am3d::platform
