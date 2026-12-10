// SPDX-License-Identifier: GPL-3.0-or-later
// Disc-free checks of the Big Shoe rules: the settings file, the aiming
// cursor, the fall and the time a unit at the centre has to get out.
#include "big_shoe.hpp"

#include <cmath>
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
    // 1. Settings: case-free keys, comments, ranges.
    BigShoeSettings settings;
    check(parse_big_shoe_settings("; comment\r\nfallms = 2500\r\nShoeRadius=1500 ; c\r\n", settings),
          "settings read");
    check(settings.fall_ms == 2500 && settings.shoe_radius == 1500, "settings values");
    BigShoeSettings untouched;
    check(!parse_big_shoe_settings("FallMs = -4\nShoeRadius = 2x\nNoSuch = 3\n", untouched), "bad lines skipped");
    check(untouched.fall_ms == BigShoeSettings{}.fall_ms, "bad value kept the default");
    const BigShoeSettings defaults;

    // 2. Aiming. Held buttons at the start do not drop. Up follows the
    // heading, Right is to its right, and the cursor stays in reach.
    BigShoeSettings aim = defaults;
    aim.cursor_speed = 5000;
    aim.aim_ms = 600000;
    BigShoeState state;
    big_shoe_start(state, 1, {100000, 100000}, 0, 4096, pad_cross, 1000);
    check(state.phase == BigShoePhase::aiming && state.player == 1, "aiming starts");
    check(!big_shoe_aim(state, pad_cross, 1100, aim), "a held X does not drop");
    // 100 ms at cursor_speed.
    const std::int32_t step = aim.cursor_speed / 10;
    check(!big_shoe_aim(state, pad_up, 1200, aim), "up does not drop");
    check(state.cursor.x == 100000 && state.cursor.y == 100000 + step, "up moves ahead");
    big_shoe_aim(state, pad_up, 1200, aim);
    check(state.cursor.y == 100000 + step, "a second call in the same millisecond does not move");
    big_shoe_aim(state, pad_right, 1300, aim);
    check(state.cursor.x == 100000 + step, "right moves to the right of the heading");
    big_shoe_aim(state, pad_right, 60000, aim);
    check(state.cursor.x == 100000 + step + aim.cursor_speed / 5, "a stall moves at most 200 ms");
    for (int i = 0; i < 40; ++i) big_shoe_aim(state, pad_up, 60000u + 100u * std::uint32_t(i + 1), aim);
    const double reach = std::hypot(double(state.cursor.x - 100000), double(state.cursor.y - 100000));
    check(std::fabs(reach - aim.aim_radius) <= 1.0, "the cursor stops at the aim radius");
    check(big_shoe_aim(state, pad_square, 1500, aim), "a new Square press drops");
    check(state.phase == BigShoePhase::falling && state.since == 1500, "the fall starts at the press");

    BigShoeState turned;
    big_shoe_start(turned, 0, {50000, 50000}, 4096, 0, 0, 0);
    big_shoe_aim(turned, pad_up, 100, aim);
    check(turned.cursor.x == 50000 + step && turned.cursor.y == 50000, "up follows a turned heading");
    big_shoe_aim(turned, std::uint16_t(pad_right | pad_up), 200, aim);
    check(turned.cursor.y < 50000, "right of a +x heading is -y");

    BigShoeState edge;
    big_shoe_start(edge, 0, {1500, 1500}, 0, 4096, 0, 0);
    for (int i = 0; i < 10; ++i) big_shoe_aim(edge, pad_down, 100u * std::uint32_t(i + 1), aim);
    check(edge.cursor.y == 1024, "the cursor stays on the map");

    BigShoeState slow;
    big_shoe_start(slow, 0, {50000, 50000}, 0, 4096, 0, 0xfffff000u);
    check(!big_shoe_aim(slow, 0, 0xfffff000u + std::uint32_t(defaults.aim_ms) - 1u, defaults), "aiming waits");
    check(big_shoe_aim(slow, 0, 0xfffff000u + std::uint32_t(defaults.aim_ms), defaults),
          "aiming runs out across the clock wrap");

    // 3. The fall: a steady drop, one impact, then the landed time.
    check(big_shoe_fall(state, 1500, defaults).height == defaults.drop_height, "starts at the drop height");
    check(big_shoe_fall(state, 1500 + defaults.fall_ms / 2, defaults).height == defaults.drop_height / 2,
          "halfway down at half the time");
    const BigShoeFall impact = big_shoe_fall(state, 1500 + defaults.fall_ms, defaults);
    check(impact.impact && impact.height == 0 && state.phase == BigShoePhase::landed, "impact at fall_ms");
    check(!big_shoe_fall(state, 1500 + defaults.fall_ms + 10, defaults).impact, "one impact");
    const BigShoeFall done = big_shoe_fall(state, 1500 + defaults.fall_ms + defaults.land_ms, defaults);
    check(done.done && state.phase == BigShoePhase::idle, "the shoe leaves after land_ms");

    // 4. A sarge at the centre that starts running 0.5 s after the shadow
    // gets out. On the owner's MUL1 tape with the Cabin Fever files a
    // sarge running from the centre covered 3574 units in the 1.5 s left
    // (docs/research/re/big-shoe-host.md).
    check(big_shoe_escape_margin(defaults, 500, 3574 * 2 / 3) > 0, "the centre can escape");
    check(big_shoe_escape_margin(defaults, 500, 1000) < 0, "a slow unit cannot");

    if (failures == 0) std::printf("big shoe: all checks passed\n");
    return failures == 0 ? 0 : 1;
}
