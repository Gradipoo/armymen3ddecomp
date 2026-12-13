// SPDX-License-Identifier: GPL-3.0-or-later
// The host's sound buffer: it waits for 50 ms before playing, fades out
// instead of stopping dead when the game falls behind, fades back in, and
// drops a VBlank rather than grow past 150 ms.
#include "audio_ring.hpp"

#include <cstdio>
#include <cstdlib>
#include <vector>

using am3d::recomp::AudioRing;

namespace {

int failures = 0;

void check(bool ok, const char* what) {
    if (!ok) {
        std::fprintf(stderr, "FAIL: %s\n", what);
        ++failures;
    }
}

// One VBlank of a loud constant tone.
std::vector<std::int16_t> vblank(std::int16_t level) {
    return std::vector<std::int16_t>(735 * 2, level);
}

}  // namespace

int main() {
    AudioRing ring;
    std::vector<std::int16_t> out(256 * 2);
    const auto loud = vblank(20000);

    ring.push(loud.data(), 735);
    ring.pull(out.data(), 256);
    check(!ring.playing() && out[0] == 0 && out[511] == 0, "silent until 50 ms wait");

    ring.push(loud.data(), 735);
    ring.push(loud.data(), 735);
    check(ring.waiting() >= AudioRing::kStart, "enough waiting");
    ring.pull(out.data(), 256);
    check(ring.playing() && out[0] == 0 && out[2 * 255] > out[2 * 10] && out[2 * 255] == 20000,
          "fades in, then plays");

    // Starve it: play everything, then ask for more.
    std::vector<std::int16_t> rest(ring.waiting() * 2);
    ring.pull(rest.data(), ring.waiting());
    std::vector<std::int16_t> dry(AudioRing::kFade * 2 * 2);
    ring.pull(dry.data(), AudioRing::kFade * 2);
    int largest_step = std::abs(dry[0] - rest[rest.size() - 2]);
    for (std::size_t i = 2; i < dry.size(); i += 2) largest_step = (std::max)(largest_step, std::abs(dry[i] - dry[i - 2]));
    check(largest_step < 200, "no click when it runs dry");
    check(dry[dry.size() - 2] == 0 && !ring.playing(), "silence after the fade");

    ring.push(loud.data(), 735);
    ring.pull(out.data(), 256);
    check(out[2 * 255] == 0, "waits for 50 ms again after running dry");

    AudioRing full;
    int kept = 0;
    for (int i = 0; i < 20; ++i) kept += full.push(loud.data(), 735);
    check(full.waiting() <= AudioRing::kMost && kept == int(AudioRing::kMost / 735), "drops past 150 ms");

    if (failures) return 1;
    std::printf("test_audio_ring: ok\n");
    return 0;
}
