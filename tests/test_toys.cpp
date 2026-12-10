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
    spots.note({500, 600}, 1200, 1);
    check(spots.count == 2, "each sarge has its own gap");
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

    // 5. Sines: a quarter turn apart, and the sign in each quarter.
    check(toy_sine(0) == 0 && toy_sine(1024) == 4096 && toy_sine(2048) == 0 && toy_sine(3072) == -4096,
          "sine at the quarters");
    check(toy_cosine(0) == 4096 && toy_sine(512) == toy_cosine(512) && toy_sine(-1024) == -4096, "cosine");

    // 6. Bowling: a pin where a sarge stood, taken by the sarge who
    // reaches it, aimed with Left and Right, let go with X, then the
    // roll, the hits, the stop and the next pin.
    BowlingSettings bs;
    bs.first_pin_ms = 1000;
    bs.pin_gap_ms = 5000;
    bs.pickup = 400;
    bs.aim_ms = 5000;
    bs.turn_speed = 1024;
    bs.speed = 4096;
    bs.range = 8192;
    bs.start = 1000;
    bs.hit_every_ms = 250;
    bs.rest_ms = 500;
    BowlingState bowl;
    ToySpots pin_spots;
    pin_spots.note({70000, 80000}, 1);
    ToyRandom pin_random;
    BowlingSarge players[2];
    players[0] = {true, {10000, 10000}, 0, 0};
    players[1] = {true, {70000, 79000}, 1024, toy_pad_cross};
    BowlingChange bc;
    bowling_update(bowl, bs, 100, players, 2, pin_spots, pin_random, bc);
    check(!bc.pin_shown && bowl.phase == BowlingPhase::waiting, "no pin before FirstPinMs");
    bowling_update(bowl, bs, 1200, players, 2, pin_spots, pin_random, bc);
    check(bc.pin_shown && bowl.pin.x == 70000 && bowl.pin.y == 80000, "pin at a sarge's spot");
    bowling_update(bowl, bs, 1300, players, 2, pin_spots, pin_random, bc);
    check(bowl.phase == BowlingPhase::pin, "too far to take the pin");
    players[1].at = {70100, 79700};
    bowling_update(bowl, bs, 1400, players, 2, pin_spots, pin_random, bc);
    check(bc.aim_began && bowl.player == 1 && bowl.heading == 1024, "the near sarge aims along its heading");
    bowling_update(bowl, bs, 1500, players, 2, pin_spots, pin_random, bc);
    check(bowl.phase == BowlingPhase::aiming, "an X held from before does not let go");
    players[1].held = toy_pad_left;
    bowling_update(bowl, bs, 2000, players, 2, pin_spots, pin_random, bc);
    check(bc.aimed && bowl.heading == 512, "Left turns the aim");
    players[1].held = toy_pad_cross;
    bowling_update(bowl, bs, 2100, players, 2, pin_spots, pin_random, bc);
    check(bc.released && bowl.phase == BowlingPhase::rolling, "X lets go");
    check(bowl.ball.x == 70100 + 1000 * toy_sine(512) / 4096 && bowl.ball.y == 79700 + 1000 * toy_cosine(512) / 4096,
          "the ball starts ahead of the sarge");
    bowling_update(bowl, bs, 2200, players, 2, pin_spots, pin_random, bc);
    check(bc.rolled && bc.hit && bowl.travelled == 409, "rolls and hits");
    bowling_update(bowl, bs, 2300, players, 2, pin_spots, pin_random, bc);
    check(bc.rolled && !bc.hit, "hits are spaced");
    bowling_update(bowl, bs, 4200, players, 2, pin_spots, pin_random, bc);
    check(bowl.phase == BowlingPhase::resting && bc.hit, "stops at its range with a last hit");
    bowling_update(bowl, bs, 4800, players, 2, pin_spots, pin_random, bc);
    check(bc.done && bowl.phase == BowlingPhase::waiting, "the ball goes");
    bowling_update(bowl, bs, 8000, players, 2, pin_spots, pin_random, bc);
    check(!bc.pin_shown, "the next pin waits PinGapMs");
    bowling_update(bowl, bs, 9900, players, 2, pin_spots, pin_random, bc);
    check(bc.pin_shown, "the next pin");
    BowlingState rolling = bowl;
    rolling.phase = BowlingPhase::rolling;
    BowlingChange stop;
    bowling_stop(rolling, 10000, stop);
    check(rolling.phase == BowlingPhase::resting && stop.hit, "a rise stops the ball");

    // 7. Lava: the first patch after FirstMs away from the sarges, growth
    // every GrowMs up to the largest size, a burn every BurnEveryMs, and
    // no more patches than Most.
    LavaSettings ls;
    ls.first_ms = 1000;
    ls.gap_ms = 2000;
    ls.grow_ms = 1000;
    ls.most = 2;
    ls.keep_away = 5000;
    ls.burn_every_ms = 500;
    LavaState lava;
    ToySpots lava_spots;
    lava_spots.note({100000, 100000}, 1);
    ToyRandom lava_random;
    const ToyPoint standing[1] = {{100000, 100000}};
    const ToyPoint away[1] = {{20000, 20000}};
    LavaChange lc;
    lava_update(lava, ls, 100, away, 1, lava_spots, lava_random, lc);
    check(!lc.opened[0] && !lc.burn, "no lava before FirstMs");
    lava_update(lava, ls, 1100, standing, 1, lava_spots, lava_random, lc);
    check(!lc.opened[0] && !lava.patches[0].open, "no patch under a sarge");
    lava_update(lava, ls, 3200, away, 1, lava_spots, lava_random, lc);
    check(lc.opened[0] && lava.patches[0].size == 0, "a patch opens");
    check(lava.patches[0].at.x >= 98500 && lava.patches[0].at.x <= 101500, "near a spot");
    lava_update(lava, ls, 3300, away, 1, lava_spots, lava_random, lc);
    check(lc.burn, "it burns");
    lava_update(lava, ls, 3400, away, 1, lava_spots, lava_random, lc);
    check(!lc.burn, "burns are spaced");
    lava_update(lava, ls, 4200, away, 1, lava_spots, lava_random, lc);
    check(lc.grew[0] && lava.patches[0].size == 1, "it grows");
    for (std::uint32_t t = 5200; t <= 12200; t += 1000) lava_update(lava, ls, t, away, 1, lava_spots, lava_random, lc);
    check(lava.patches[0].size == lava_sizes - 1 && lava.patches[1].open, "grows to the largest size; a second patch");
    for (std::uint32_t t = 13200; t <= 30000; t += 1000) lava_update(lava, ls, t, away, 1, lava_spots, lava_random, lc);
    check(!lava.patches[2].open, "no more than Most");
    const LavaSettings read = lava_settings(parse_toy_settings("Radius3 = 1234\nMost = 20\n"));
    check(read.radius[2] == 1234 && read.most == lava_patches, "lava settings");

    // 8. Floors: flat and sloped, a later floor over an earlier one, the
    // lunchbox's frame, and bad lines left out.
    const std::vector<ToyFloor> floors = parse_toy_floors(
        "Floor = 0, 0, 1000, 1000, 0, 100, 0\r\n"
        "floor=200,200,400,400,0,900,0 ; a block\r\n"
        "Floor = 0, 1000, 1000, 2000, 100, 1100, 1\r\n"
        "Floor = 0, 0, 0, 10, 0, 5, 0\r\n"
        "Floor = 1, 2, 3\r\n"
        "Step = 320\r\n");
    check(floors.size() == 3, "three good floors");
    std::int32_t height = 0;
    check(toy_floor_at(floors, 50, 50, height) && height == 100, "flat floor");
    check(toy_floor_at(floors, 300, 300, height) && height == 900, "a later floor covers");
    check(toy_floor_at(floors, 500, 1500, height) && height == 600, "a slope halfway up");
    check(!toy_floor_at(floors, 500, 2000, height) && !toy_floor_at(floors, -1, 50, height), "outside every floor");
    const ToyPoint ahead = toy_local({1000, 3000}, {1000, 2000}, 0);
    const ToyPoint right = toy_local({2000, 2000}, {1000, 2000}, 1024);
    check(ahead.x == 0 && ahead.y == 1000 && right.x == 0 && right.y == 1000, "the lunchbox's frame");

    // 9. Lunchbox: asks for a spot after FirstMs, shadow, fall, land,
    // stand until the prize is taken and AfterPrizeMs, leave, wait GapMs.
    LunchboxSettings lb;
    lb.first_ms = 1000;
    lb.gap_ms = 5000;
    lb.warn_ms = 1000;
    lb.fall_ms = 500;
    lb.drop_height = 8000;
    lb.stand_ms = 20000;
    lb.open_ms = 1000;
    lb.unfold_ms = 1000;
    lb.away_ms = 1000;
    lb.after_prize_ms = 2000;
    lb.leave_ms = 1000;
    LunchboxState box;
    LunchboxChange bx;
    lunchbox_update(box, lb, 100, bx);
    check(!bx.want_spot, "no lunchbox before FirstMs");
    lunchbox_update(box, lb, 1200, bx);
    check(bx.want_spot, "asks for a spot");
    lunchbox_retry(box, 1200);
    lunchbox_update(box, lb, 2000, bx);
    check(!bx.want_spot, "waits after no spot");
    lunchbox_update(box, lb, 4300, bx);
    check(bx.want_spot, "asks again");
    lunchbox_drop(box, {50000, 60000}, 512, 4300);
    lunchbox_update(box, lb, 4800, bx);
    check(box.phase == LunchboxPhase::warning && bx.shadow == 2048 && bx.height == 8000, "the shadow grows");
    lunchbox_update(box, lb, 5300, bx);
    check(bx.fell && box.phase == LunchboxPhase::falling, "it falls");
    lunchbox_update(box, lb, 5550, bx);
    check(bx.height == 2000 && !lunchbox_floors_up(box), "falling, no floors yet");
    lunchbox_update(box, lb, 5800, bx);
    check(bx.landed && !lunchbox_floors_up(box) && bx.height == 0 && bx.lid == 0, "it lands shut");
    lunchbox_update(box, lb, 6300, bx);
    check(bx.lid == 2048 && bx.unfold == 0 && !lunchbox_floors_up(box), "the lid swings open");
    lunchbox_update(box, lb, 7300, bx);
    check(bx.lid == 4096 && bx.unfold == 2048 && !bx.opened, "then the dollhouse pops up");
    lunchbox_update(box, lb, 7800, bx);
    check(bx.opened && lunchbox_floors_up(box), "open, with its floors");
    lunchbox_update(box, lb, 8000, bx);
    check(!bx.opened && lunchbox_floors_up(box), "opened once");
    check(bx.box_lift > 0 && bx.box_lift < 400 && !bx.box_gone && bx.height == 0, "the box lifts off, faster and faster");
    lunchbox_update(box, lb, 8800, bx);
    check(bx.box_gone && bx.unfold == 4096 && lunchbox_floors_up(box), "the box is away, the dollhouse stays");
    lunchbox_update(box, lb, 9000, bx);
    check(!bx.left, "it stands");
    lunchbox_prize_taken(box, 9000);
    lunchbox_prize_taken(box, 10000);
    lunchbox_update(box, lb, 10900, bx);
    check(!bx.left, "stands a while after the prize");
    lunchbox_update(box, lb, 11000, bx);
    check(bx.left && !lunchbox_floors_up(box), "leaves AfterPrizeMs after the first take");
    lunchbox_update(box, lb, 11500, bx);
    check(bx.height == 0 && bx.unfold == 2048 && bx.box_gone && bx.shadow == 0, "the dollhouse folds down");
    lunchbox_update(box, lb, 12000, bx);
    check(bx.gone && box.phase == LunchboxPhase::waiting, "gone");
    lunchbox_update(box, lb, 16900, bx);
    check(!bx.want_spot, "waits GapMs");
    lunchbox_update(box, lb, 17000, bx);
    check(bx.want_spot, "the next drop");
    LunchboxState untaken;
    lunchbox_drop(untaken, {}, 0, 100);
    lunchbox_update(untaken, lb, 1100, bx);
    lunchbox_update(untaken, lb, 1600, bx);
    lunchbox_update(untaken, lb, 21500, bx);
    check(!bx.left, "stands StandMs");
    lunchbox_update(untaken, lb, 21600, bx);
    check(bx.left, "leaves after StandMs with the prize untaken");

    // 10. Bead Maze: stops spread out and in order round their middle, a
    // wire low at stops and clear of a hill, riders on and off.
    ToySpots walked;
    const ToyPoint places[] = {{50000, 50000}, {50100, 50000}, {150000, 50000}, {150000, 150000},
                               {50000, 150000}, {100000, 100000}};
    for (int i = 0; i < 6; ++i) walked.note(places[i], 1000u * std::uint32_t(i));
    const std::vector<ToyPoint> stops = bead_stops(walked, 4);
    check(stops.size() == 4, "four stops");
    bool corners = true;
    for (const ToyPoint& p : stops) corners = corners && (p.x == 150000 || p.x <= 50100) && p.y != 100000;
    check(corners, "the stops are the far corners");
    // Round the middle: each next stop turns the same way.
    bool round = true;
    for (std::size_t i = 0; i < stops.size(); ++i) {
        const ToyPoint a = stops[i], b = stops[(i + 1) % stops.size()];
        round = round && std::int64_t(a.x - 100000) * (b.y - 100000) - std::int64_t(a.y - 100000) * (b.x - 100000) > 0;
    }
    check(round, "stops in order round the middle");
    BeadSettings bead;
    bead.low = 300;
    bead.high = 2600;
    bead.clear = 700;
    bead.piece = 8000;
    const auto hill = [](std::int32_t x, std::int32_t y) {
        return x > 95000 && x < 105000 && y < 60000 ? 4000 : 0;
    };
    const std::vector<ToyPoint3> wire = bead_wire(stops, hill, bead);
    check(!wire.empty() && int(wire.size()) <= wire_most, "the wire fits its pieces");
    bool low_at_stops = true;
    for (const ToyPoint& p : stops) {
        bool found = false;
        for (const ToyPoint3& w : wire) found = found || (w.x == p.x && w.y == p.y && w.z == 300);
        low_at_stops = low_at_stops && found;
    }
    check(low_at_stops, "low at every stop");
    BeadState maze;
    bead_set_wire(maze, bead, wire);
    bool clear = true;
    for (std::int64_t d = 0; d < maze.length; d += 500) {
        const ToyPoint3 p = bead_point(maze, d);
        bool near_stop = false;
        for (const ToyPoint& s : stops) near_stop = near_stop || std::abs(p.x - s.x) + std::abs(p.y - s.y) < 4000;
        clear = clear && (near_stop || p.z >= hill(p.x, p.y) + 600);
    }
    check(clear, "clear of the ground and the hill");
    const std::vector<ToyPoint3> long_wire = bead_wire(stops, hill, [] { BeadSettings b; b.piece = 1000; return b; }());
    check(int(long_wire.size()) <= wire_most, "short pieces are lengthened to fit");

    // A square wire 40000 round at height 0, two beads.
    BeadSettings ride;
    ride.first_ms = 1000;
    ride.beads = 2;
    ride.slow = 1000;
    ride.fast = 4000;
    ride.board = 500;
    ride.reach = 900;
    ride.hop_ms = 1000;
    ride.bead_size = 200;
    BeadState beads;
    std::uint32_t no_press[2] = {0, 0};
    ToyPoint3 feet[2] = {{0, 0, -1500}, {30000, 30000, 0}};
    BeadChange bc2;
    bead_update(beads, ride, 100, feet, 2, no_press, bc2);
    check(!bc2.want_wire, "no wire before FirstMs");
    bead_update(beads, ride, 1100, feet, 2, no_press, bc2);
    check(bc2.want_wire, "asks for the wire");
    bead_set_wire(beads, ride, {{0, 0, 0}, {10000, 0, 0}, {10000, 10000, 0}, {0, 10000, 0}});
    check(beads.length == 40000 && bead_at(beads, 1).x == 10000 && bead_at(beads, 1).y == 10000, "beads spread out");
    bead_update(beads, ride, 1200, feet, 2, no_press, bc2);
    check(!bc2.boarded[0] && bead_at(beads, 0).x == 100, "an empty bead creeps; too far below to get on");
    feet[0] = {200, 100, -300};
    bead_update(beads, ride, 1300, feet, 2, no_press, bc2);
    check(bc2.boarded[0] && bead_ridden_by(beads, 0) == 0, "gets on");
    bead_update(beads, ride, 1400, feet, 2, no_press, bc2);
    check(bead_at(beads, 0).x == 600, "a ridden bead goes fast");
    std::uint32_t down[2] = {toy_pad_down, 0};
    bead_update(beads, ride, 1500, feet, 2, down, bc2);
    check(bc2.hopped[0] && bead_ridden_by(beads, 0) < 0, "Down lets go");
    feet[0] = {1000, 0, 0};
    bead_update(beads, ride, 1600, feet, 2, no_press, bc2);
    check(!bc2.boarded[0], "not straight back on");
    bool stayed_off = true;
    for (std::uint32_t t = 1700; t <= 2600; t += 100) {
        bead_update(beads, ride, t, feet, 2, no_press, bc2);
        stayed_off = stayed_off && !bc2.boarded[0];
    }
    check(stayed_off && bead_at(beads, 0).x == 2100, "the bead has gone by");
    feet[0] = {2200, 0, -100};
    bead_update(beads, ride, 2700, feet, 2, no_press, bc2);
    check(bc2.boarded[0], "on again after HopMs");
    std::uint32_t square[2] = {toy_pad_square, 0};
    bead_update(beads, ride, 2800, feet, 2, square, bc2);
    check(bc2.hopped[0] && bc2.leapt[0] && bead_ridden_by(beads, 0) < 0, "Square jumps off");
    check(!bc2.leapt[1], "only the one who pressed it");
    check(bead_point(beads, 45000).x == 5000 && bead_point(beads, -1000).y == 1000, "the wire is a loop");
    // A long ride ends at the next stop.
    BeadSettings long_ride = ride;
    long_ride.ride_ms = 2000;
    BeadState shuttle;
    bead_update(shuttle, long_ride, 100, feet, 2, no_press, bc2);
    bead_set_wire(shuttle, long_ride, {{0, 0, 0}, {10000, 0, 0}, {10000, 10000, 0}, {0, 10000, 0}},
                  {{0, 0}, {10000, 10000}});
    check(shuttle.stop_along.size() == 2 && shuttle.stop_along[1] == 20000, "the stops along the wire");
    feet[0] = {200, 0, -100};
    bead_update(shuttle, long_ride, 1100, feet, 2, no_press, bc2);
    check(!bc2.boarded[0], "not scooped up where the wire appears");
    feet[0] = {30000, 30000, 0};
    bead_update(shuttle, long_ride, 1150, feet, 2, no_press, bc2);
    feet[0] = {250, 0, -100};
    bead_update(shuttle, long_ride, 1200, feet, 2, no_press, bc2);
    check(bc2.boarded[0], "on by walking to the bead");
    bool carried = true;
    std::uint32_t t_off = 0;
    for (std::uint32_t t = 1200; t <= 9000 && t_off == 0; t += 100) {
        bead_update(shuttle, long_ride, t, feet, 2, no_press, bc2);
        if (bc2.hopped[0]) t_off = t;
        carried = carried && (bc2.hopped[0] || bead_ridden_by(shuttle, 0) == 0);
    }
    // On at 250 along, 4 units a millisecond: the next stop, at 20000, is
    // reached at 6200 ms, past RideMs.
    check(carried && t_off == 6200 && bead_ridden_by(shuttle, 0) < 0, "let off at the stop after RideMs");
    bool stayed_down = true;
    for (std::uint32_t t = t_off + 100; t <= t_off + 4000; t += 100) {
        const ToyPoint3 by = bead_at(shuttle, 0);
        feet[0] = {by.x + 100, by.y, by.z - 100};
        bead_update(shuttle, long_ride, t, feet, 2, no_press, bc2);
        stayed_down = stayed_down && !bc2.boarded[0];
    }
    check(stayed_down, "staying by the bead does not get on again");
    // An empty bead waits at each stop, and the wire moves in time.
    const LunchboxSettings climbing = lunchbox_settings(parse_toy_settings("ScaleUp = 900\nScaleUpMs = 1500\n"));
    check(climbing.scale_up == 900 && climbing.scale_up_ms == 1500 && LunchboxSettings{}.scale_up == 1300,
          "a ledge to scramble up is read from the pack");
    check(BowlingSettings{}.range == 70000, "the ball rolls 70 cells");
    BeadSettings bus = ride;
    bus.beads = 1;
    bus.pause_ms = 1000;
    bus.rebuild_ms = 0;
    BeadState line;
    ToyPoint3 far_off[2] = {{90000, 90000, 0}, {90000, 90000, 0}};
    bead_update(line, bus, 100, far_off, 2, no_press, bc2);
    bead_set_wire(line, bus, {{0, 0, 0}, {10000, 0, 0}, {10000, 10000, 0}, {0, 10000, 0}}, {{10000, 0}, {0, 10000}});
    std::int64_t waited_at = -1;
    for (std::uint32_t t = 200; t <= 11500; t += 100) {
        bead_update(line, bus, t, far_off, 2, no_press, bc2);
        // 1 unit a millisecond reaches the stop at 10000 at 10100 ms.
        if (t == 10600) waited_at = line.along[0] / 1000;
    }
    check(waited_at == 10000, "an empty bead waits at a stop");
    check(line.along[0] / 1000 > 10000, "and goes on after PauseMs");
    bus.rebuild_ms = 5000;
    BeadState moves;
    bead_update(moves, bus, 100, far_off, 2, no_press, bc2);
    bead_set_wire(moves, bus, {{0, 0, 0}, {10000, 0, 0}, {10000, 10000, 0}, {0, 10000, 0}}, {{10000, 0}, {0, 10000}});
    bead_update(moves, bus, 2000, far_off, 2, no_press, bc2);
    check(!bc2.want_wire, "the wire stays before RebuildMs");
    moves.rider[0] = 1;
    bead_update(moves, bus, 5200, far_off, 2, no_press, bc2);
    check(!bc2.want_wire, "not from under a rider");
    moves.rider[0] = -1;
    bead_update(moves, bus, 5300, far_off, 2, no_press, bc2);
    check(bc2.want_wire, "the wire moves after RebuildMs");

    // 11. Jack-in-the-Box: the box, passing, the pop and lives, events
    // won and lost, mixed-up controls and the screen lines.
    JackSettings js;
    js.lives = 2;
    js.start_ms = 1000;
    js.fuse_ms = 10000;
    js.pass_reach = 500;
    js.pass_back_ms = 2000;
    js.pop_ms = 1000;
    js.event_gap_ms = 3000;
    js.event_reach = 400;
    js.bonus_ms = 4000;
    js.combo_length = 3;
    js.combo_ms = 5000;
    js.simon_length = 2;
    js.simon_ms = 5000;
    js.simon_spread = 1000;
    js.tile_size = 300;
    js.scramble_ms = 4000;
    JackState jack;
    JackChange jc;
    ToyRandom jack_random;
    ToyPoint3 two[2] = {{0, 0, 0}, {20000, 0, 0}};
    std::uint32_t jack_none[2] = {0, 0};
    jack_update(jack, js, 100, two, 2, jack_none, jack_random, jc);
    check(!jc.started && jack.lives[0] == 2 && jack.lives[1] == 2, "lives; no box yet");
    check(jack_lines(jack, js, 0, 100).at(0) == "LIVES 2   LETTER BLOCK SOON", "the waiting line");
    jack_update(jack, js, 1100, two, 2, jack_none, jack_random, jc);
    check(jc.started && jack.phase == JackPhase::held && jack.fuse == 10000, "a box with a full fuse");
    const int first = jack.holder;
    jack_update(jack, js, 1200, two, 2, jack_none, jack_random, jc);
    check(jack.fuse == 9900, "the fuse runs");
    const std::vector<std::string> held_lines = jack_lines(jack, js, first, 1200);
    check(held_lines.size() == 2 && held_lines[0] == "LIVES 2   BLOCK 10   YOU HAVE IT!" &&
              held_lines[1] == "TOUCH THEM TO PASS IT",
          "the holder's lines");
    two[1] = {300, 0, 0};
    jack_update(jack, js, 1300, two, 2, jack_none, jack_random, jc);
    check(jc.passed && jack.holder == 1 - first, "touching passes it");
    jack_update(jack, js, 1400, two, 2, jack_none, jack_random, jc);
    check(!jc.passed && jack.holder == 1 - first, "not straight back");
    two[1] = {20000, 0, 0};
    // The event opens for the sarge without the box.
    jack_update(jack, js, 4500, two, 2, jack_none, jack_random, jc);
    check(jc.want_event, "time for an event");
    const int doer = 1 - jack.holder;
    jack_open_event(jack, js, {two[doer].x + 100, two[doer].y}, jack_random);
    jack.event = JackEvent::combo;
    jack.length = 3;
    jack.combo = {toy_pad_up, toy_pad_cross, toy_pad_left};
    jack_update(jack, js, 4600, two, 2, jack_none, jack_random, jc);
    check(jc.event_began && jack.player == doer, "the event begins under the sarge without the box");
    std::uint32_t press[2] = {0, 0};
    press[doer] = toy_pad_up;
    jack_update(jack, js, 4700, two, 2, press, jack_random, jc);
    check(jack.progress == 1, "the first button");
    check(jack_lines(jack, js, doer, 4700).back() == "COMBO: * X LEFT  5", "the combo line");
    press[doer] = toy_pad_cross;
    jack_update(jack, js, 4800, two, 2, press, jack_random, jc);
    press[doer] = toy_pad_left;
    const std::int32_t before = jack.fuse;
    jack_update(jack, js, 4900, two, 2, press, jack_random, jc);
    check(jc.event_won && jack.fuse == before - 100 - 4000 && jack.event == JackEvent::none, "a won combo shortens the fuse");
    // A wrong button loses and mixes up the controls.
    jack_open_event(jack, js, {two[doer].x, two[doer].y}, jack_random);
    jack.event = JackEvent::combo;
    jack.combo[0] = toy_pad_down;
    jack_update(jack, js, 5000, two, 2, jack_none, jack_random, jc);
    press[doer] = toy_pad_up | toy_pad_left;
    jack_update(jack, js, 5100, two, 2, press, jack_random, jc);
    check(jc.event_lost && jack_scrambled(jack, doer, 5100) && !jack_scrambled(jack, doer, 9100), "a wrong button loses");
    check(jack_lines(jack, js, doer, 5100).back() == "CONTROLS MIXED UP 4", "the mixed-up line");
    check(jack_scramble(toy_pad_up | toy_pad_cross | (std::uint32_t(toy_pad_left) << 16)) ==
              (toy_pad_down | toy_pad_cross | (std::uint32_t(toy_pad_right) << 16)),
          "Up for Down, Left for Right, in both halves");
    // Simon Says: walk on the named tiles in order.
    jack_open_event(jack, js, {50000, 50000}, jack_random);
    jack.event = JackEvent::simon;
    jack.length = 2;
    jack.simon = {1, 2};
    check(jack_tile_at(jack, js, {50000, 51000}) == 1 && jack_tile_at(jack, js, {49000, 50100}) == 2 &&
              jack_tile_at(jack, js, {50000, 50000}) < 0,
          "the tiles round the star");
    two[doer] = {50000, 50000, 0};
    jack_update(jack, js, 5200, two, 2, jack_none, jack_random, jc);
    check(jc.event_began, "Simon begins");
    two[doer] = {50000, 51100, 0};
    jack_update(jack, js, 5300, two, 2, jack_none, jack_random, jc);
    jack_update(jack, js, 5400, two, 2, jack_none, jack_random, jc);
    check(jack.progress == 1, "the first tile, standing on it counts once");
    check(jack_lines(jack, js, doer, 5400)[1] == "SIMON SAYS: * GREEN  5", "the Simon line");
    two[doer] = {48900, 50000, 0};
    jack_update(jack, js, 5500, two, 2, jack_none, jack_random, jc);
    check(jc.event_won, "Simon won");
    // The pop: the holder loses a life, the box goes to the other.
    const int unlucky = jack.holder;
    jack.fuse = 50;
    jack_update(jack, js, 5600, two, 2, jack_none, jack_random, jc);
    check(jc.popped && jack.lives[std::size_t(unlucky)] == 1 && jack.phase == JackPhase::popping, "pop");
    check(jack_lines(jack, js, unlucky, 5600)[1] == "YOU GOT SQUASHED", "the squash line");
    jack_update(jack, js, 6600, two, 2, jack_none, jack_random, jc);
    check(jc.next_box && jack.holder == 1 - unlucky && jack.fuse == 10000, "the next box goes to the other");
    jack.holder = unlucky;
    jack.fuse = 50;
    jack_update(jack, js, 6700, two, 2, jack_none, jack_random, jc);
    jack_update(jack, js, 7700, two, 2, jack_none, jack_random, jc);
    check(jc.over && jack.winner == 1 - unlucky && jack.phase == JackPhase::over, "no lives left: the other wins");
    check(jack_lines(jack, js, 1 - unlucky, 7700).empty() && jack_lines(jack, js, unlucky, 7700).empty(),
          "no lines over the game's win screen");

    if (failures == 0) std::printf("toys: ok\n");
    return failures == 0 ? 0 : 1;
}
