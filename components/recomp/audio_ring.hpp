// SPDX-License-Identifier: GPL-3.0-or-later
// The sound waiting for the host's audio device: the guest queues one
// VBlank of stereo frames at a time, the device takes what it needs.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace am3d::recomp {

class AudioRing {
public:
    static constexpr unsigned kRate = 44100;
    // About 50 ms must be waiting before sound starts, or starts again after
    // the game fell behind (an online peer late, a host stall).
    static constexpr std::size_t kStart = kRate / 20;
    // More than about 150 ms waiting: a VBlank is dropped instead of letting
    // the delay grow.
    static constexpr std::size_t kMost = kRate * 3 / 20;
    // When the sound runs out, the last sample fades to silence over 5 ms,
    // and the next sound fades in as long, instead of a click.
    static constexpr std::size_t kFade = kRate / 200;

    // frames holds count stereo frames. False when it was dropped.
    bool push(const std::int16_t* frames, std::size_t count);
    // Fills out with count stereo frames.
    void pull(std::int16_t* out, std::size_t count);
    std::size_t waiting() const { return fill_; }
    bool playing() const { return playing_; }

private:
    // Fixed size: never grows during a match.
    static constexpr std::size_t kCapacity = kMost + kRate / 10;
    std::array<std::int16_t, kCapacity * 2> frames_{};
    std::size_t read_ = 0, fill_ = 0;
    bool playing_ = false;
    std::size_t fade_in_ = 0, fade_out_ = kFade;
    std::int16_t last_[2] = {0, 0};
};

}  // namespace am3d::recomp
