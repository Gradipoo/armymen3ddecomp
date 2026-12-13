// SPDX-License-Identifier: GPL-3.0-or-later
#include "audio_ring.hpp"

namespace am3d::recomp {

bool AudioRing::push(const std::int16_t* frames, std::size_t count) {
    if (fill_ + count > kMost) return false;
    for (std::size_t i = 0; i < count; ++i) {
        const std::size_t at = (read_ + fill_ + i) % kCapacity;
        frames_[at * 2] = frames[i * 2];
        frames_[at * 2 + 1] = frames[i * 2 + 1];
    }
    fill_ += count;
    return true;
}

void AudioRing::pull(std::int16_t* out, std::size_t count) {
    for (std::size_t i = 0; i < count; ++i) {
        if (!playing_ && fill_ >= kStart) {
            playing_ = true;
            fade_in_ = 0;
        }
        if (playing_ && fill_ > 0) {
            const std::size_t at = read_ % kCapacity;
            read_ = (read_ + 1) % kCapacity;
            --fill_;
            for (int c = 0; c < 2; ++c) {
                std::int32_t sample = frames_[at * 2 + c];
                if (fade_in_ < kFade) sample = sample * std::int32_t(fade_in_) / std::int32_t(kFade);
                last_[c] = std::int16_t(sample);
                out[i * 2 + c] = last_[c];
            }
            if (fade_in_ < kFade) ++fade_in_;
            fade_out_ = 0;
            continue;
        }
        // Nothing to play: fade the last sample out, then silence until
        // enough is waiting again.
        playing_ = false;
        for (int c = 0; c < 2; ++c) {
            const std::int32_t left = std::int32_t(kFade - (fade_out_ < kFade ? fade_out_ : kFade));
            out[i * 2 + c] = std::int16_t(std::int32_t(last_[c]) * left / std::int32_t(kFade));
        }
        if (fade_out_ < kFade) ++fade_out_;
        if (fade_out_ >= kFade) last_[0] = last_[1] = 0;
    }
}

}  // namespace am3d::recomp
