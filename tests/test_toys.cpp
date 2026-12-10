// SPDX-License-Identifier: GPL-3.0-or-later
// Disc-free checks of the toy rules: settings, the shared random numbers,
// the sarge spots and the Slipper Stampede's stomps.
#include "toys.hpp"

#include <cstdint>
#include <cstdio>

using namespace am3d::recomp::detail;

static int failures = 0;

static void check(bool ok, const char* what) {
    if (!ok) {
        std::printf("FAIL %s\n", what);
        ++failures;
    }
}

int main() {
    // 1. Settings: keys in any case, comments, bad values skipped.
    const ToySettings settings = parse_toy_settings("; note\r\nstartms = 5000\r\nNear=2x\r\nRadius = -3 ; c\r\n");
    check(settings.get("StartMs", 1) == 5000, "key in another case");
    check(settings.get("Near", 7) == 7, "a bad value keeps the default");
    check(settings.get("radius", 0) == -3, "a negative value");
    const StampedeSettings stampede = stampede_settings(settings);
    check(stampede.start_ms == 5000 && stampede.radius == 1, "stampede settings clamp");

    // 2. The same seed gives the same numbers; range stays inside.
    ToyRandom a, b;
    bool same = true, inside = true;
    for (int i = 0; i < 100; ++i) {
        const std::int32_t x = a.range(-5, 5);
        same = same && x == b.range(-5, 5);
        inside = inside && x >= -5 && x <= 5;
    }
    check(same && inside, "random is shared and in range");

    // 3. Spots: one a gap, the newest 256 kept.
    ToySpots spots;
    check(spots.empty(), "no spots at first");
    spots.note({10, 20}, 1000);
    spots.note({11, 21}, 1200);
    check(spots.count == 1, "a note inside the gap is skipped");
    for (std::uint32_t i = 0; i < 300; ++i) spots.note({int32_t(i), 0}, 2000 + 600 * i);
    ToyRandom r;
    bool newest = true;
    for (int i = 0; i < 50; ++i) newest = newest && spots.pick(r).x >= 44;
    check(newest, "old spots are dropped");

    // 4. A stomp: nothing before StartMs, then warning, fall, blast,
    // rest, rise and gone, with gaps that shrink.
    StampedeSettings s;
    s.start_ms = 1000;
    s.first_gap_ms = 4000;
    s.last_gap_ms = 1000;
    s.ramp_ms = 8000;
    s.warn_ms = 500;
    s.fall_ms = 200;
    s.rest_ms = 300;
    s.rise_ms = 100;
    s.near = 0;
    StampedeState state;
    ToyRandom random;
    const ToyPoint sarge{50000, 60000};
    std::array<StompChange, 3> changes{};
    stampede_update(state, s, 10000, &sarge, 1, random, changes);
    check(!changes[0].began && state.stomps[0].phase == StompPhase::idle, "no stomp before StartMs");
    stampede_update(state, s, 11000, &sarge, 1, random, changes);
    check(changes[0].began && state.stomps[0].at.x == 50000 && state.stomps[0].at.y == 60000, "first stomp on the sarge");
    check(state.next == 15000, "first gap");
    stampede_update(state, s, 11250, &sarge, 1, random, changes);
    check(changes[0].shadow == 2048 && changes[0].height == s.drop_height, "shadow grows while the foot waits");
    stampede_update(state, s, 11500, &sarge, 1, random, changes);
    check(changes[0].fell && state.stomps[0].phase == StompPhase::falling, "the foot falls");
    stampede_update(state, s, 11600, &sarge, 1, random, changes);
    check(changes[0].height == s.drop_height / 4, "falls as the square of the time left");
    stampede_update(state, s, 11700, &sarge, 1, random, changes);
    check(changes[0].blast && changes[0].height == 0, "blast on landing");
    stampede_update(state, s, 11750, &sarge, 1, random, changes);
    check(!changes[0].blast, "one blast a stomp");
    stampede_update(state, s, 12000, &sarge, 1, random, changes);
    check(state.stomps[0].phase == StompPhase::rising, "rises after resting");
    stampede_update(state, s, 12100, &sarge, 1, random, changes);
    check(changes[0].gone && state.stomps[0].phase == StompPhase::idle, "gone after rising");
    stampede_update(state, s, 15000, &sarge, 1, random, changes);
    check(changes[0].began, "the next stomp after the gap");
    check(state.next == 15000 + 4000 - 3000 * 4000 / 8000, "the gap shrinks");
    StampedeState none;
    stampede_update(none, s, 1, nullptr, 0, random, changes);
    stampede_update(none, s, 5000, nullptr, 0, random, changes);
    check(!changes[0].began, "no stomp without a sarge");

    if (failures == 0) std::printf("toys: ok\n");
    return failures == 0 ? 0 : 1;
}
