// SPDX-License-Identifier: GPL-3.0-or-later
#include "toys.hpp"

#include <algorithm>
#include <cctype>
#include <climits>
#include <cmath>
#include <cstdlib>
#include <sstream>
#include <string>

namespace am3d::recomp::detail {

namespace {
std::string lower(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(), [](unsigned char ch) { return char(std::tolower(ch)); });
    return text;
}
}  // namespace

std::int32_t ToySettings::get(const std::string& key, std::int32_t fallback) const {
    const auto it = values.find(lower(key));
    return it == values.end() ? fallback : it->second;
}

ToySettings parse_toy_settings(const std::string& text) {
    ToySettings settings;
    std::istringstream lines(text);
    std::string line;
    const auto trim = [](std::string s) {
        while (!s.empty() && std::isspace(static_cast<unsigned char>(s.back()))) s.pop_back();
        std::size_t start = 0;
        while (start < s.size() && std::isspace(static_cast<unsigned char>(s[start]))) ++start;
        return s.substr(start);
    };
    while (std::getline(lines, line)) {
        line = line.substr(0, line.find(';'));
        const auto equals = line.find('=');
        if (equals == std::string::npos) continue;
        const std::string key = lower(trim(line.substr(0, equals)));
        const std::string value = trim(line.substr(equals + 1));
        if (key.empty() || value.empty()) continue;
        char* end = nullptr;
        const long number = std::strtol(value.c_str(), &end, 10);
        if (end && *end == '\0') settings.values[key] = std::int32_t(number);
    }
    return settings;
}

std::uint32_t ToyRandom::next() {
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    return state;
}

std::int32_t ToyRandom::range(std::int32_t lo, std::int32_t hi) {
    if (hi <= lo) return lo;
    return lo + std::int32_t(next() % std::uint32_t(hi - lo + 1));
}

void ToySpots::note(ToyPoint at, std::uint32_t now, int who, std::uint32_t gap_ms) {
    const std::size_t k = std::size_t(std::clamp(who, 0, 1));
    if (noted[k] && now - last[k] < gap_ms) return;
    points[count % points.size()] = at;
    ++count;
    last[k] = now;
    noted[k] = true;
}

ToyPoint ToySpots::pick(ToyRandom& random) const {
    if (count == 0) return {};
    const std::uint32_t kept = std::min<std::uint32_t>(count, std::uint32_t(points.size()));
    return points[random.next() % kept];
}

StampedeSettings stampede_settings(const ToySettings& settings) {
    StampedeSettings s;
    s.start_ms = settings.get("StartMs", s.start_ms);
    s.first_gap_ms = std::max(200, settings.get("FirstGapMs", s.first_gap_ms));
    s.last_gap_ms = std::max(200, settings.get("LastGapMs", s.last_gap_ms));
    s.ramp_ms = std::max(1, settings.get("RampMs", s.ramp_ms));
    s.warn_ms = std::max(0, settings.get("WarnMs", s.warn_ms));
    s.fall_ms = std::max(1, settings.get("FallMs", s.fall_ms));
    s.rest_ms = std::max(0, settings.get("RestMs", s.rest_ms));
    s.rise_ms = std::max(1, settings.get("RiseMs", s.rise_ms));
    s.drop_height = settings.get("DropHeight", s.drop_height);
    s.near = std::max(0, settings.get("Near", s.near));
    s.radius = std::max(1, settings.get("Radius", s.radius));
    s.damage = std::max(0, settings.get("Damage", s.damage));
    return s;
}

void stampede_update(StampedeState& state, const StampedeSettings& s, std::uint32_t now, const ToyPoint* targets,
                     int target_count, ToyRandom& random, std::array<StompChange, 3>& changes) {
    changes = {};
    if (state.begun == 0) state.begun = now == 0 ? 1 : now;
    const std::uint32_t age = now - state.begun;
    if (age < std::uint32_t(std::max(0, s.start_ms))) return;
    const std::uint32_t into = age - std::uint32_t(std::max(0, s.start_ms));
    if (state.next == 0) state.next = now;

    for (std::size_t i = 0; i < state.stomps.size(); ++i) {
        Stomp& stomp = state.stomps[i];
        StompChange& change = changes[i];
        const std::uint32_t t = now - stomp.since;
        switch (stomp.phase) {
        case StompPhase::idle:
            break;
        case StompPhase::warning:
            change.shadow = s.warn_ms > 0 ? std::int32_t(std::min<std::uint32_t>(4096, 4096u * t / std::uint32_t(s.warn_ms)))
                                          : 4096;
            change.height = s.drop_height;
            if (t >= std::uint32_t(s.warn_ms)) {
                stomp.phase = StompPhase::falling;
                stomp.since = now;
                change.fell = true;
            }
            break;
        case StompPhase::falling:
            change.shadow = 4096;
            // Falls faster and faster: height goes as the square of the
            // time left.
            if (t >= std::uint32_t(s.fall_ms)) {
                stomp.phase = StompPhase::resting;
                stomp.since = now;
                change.blast = true;
                change.height = 0;
            } else {
                const std::int64_t left = s.fall_ms - std::int32_t(t);
                change.height = std::int32_t(std::int64_t(s.drop_height) * left * left / (std::int64_t(s.fall_ms) * s.fall_ms));
            }
            break;
        case StompPhase::resting:
            change.shadow = 4096;
            if (t >= std::uint32_t(s.rest_ms)) {
                stomp.phase = StompPhase::rising;
                stomp.since = now;
            }
            break;
        case StompPhase::rising:
            change.height = std::int32_t(std::int64_t(s.drop_height) * std::min<std::uint32_t>(t, s.rise_ms) / s.rise_ms);
            change.shadow = 4096 - std::int32_t(std::int64_t(4096) * std::min<std::uint32_t>(t, s.rise_ms) / s.rise_ms);
            if (t >= std::uint32_t(s.rise_ms)) {
                stomp.phase = StompPhase::idle;
                change.gone = true;
            }
            break;
        }
    }

    if (now < state.next || target_count <= 0) return;
    const auto free_stomp = std::find_if(state.stomps.begin(), state.stomps.end(),
                                         [](const Stomp& stomp) { return stomp.phase == StompPhase::idle; });
    if (free_stomp == state.stomps.end()) return;
    const ToyPoint target = targets[random.next() % std::uint32_t(target_count)];
    Stomp& stomp = *free_stomp;
    stomp.phase = StompPhase::warning;
    stomp.since = now;
    stomp.at = {target.x + random.range(-s.near, s.near), target.y + random.range(-s.near, s.near)};
    stomp.heading = random.range(0, 4095);
    stomp.kind = random.next() % 2u;
    StompChange& change = changes[std::size_t(free_stomp - state.stomps.begin())];
    change.began = true;
    change.height = s.drop_height;
    const std::uint32_t ramp = std::min<std::uint32_t>(into, std::uint32_t(s.ramp_ms));
    const std::int64_t gap = s.first_gap_ms + (std::int64_t(s.last_gap_ms) - s.first_gap_ms) * ramp / s.ramp_ms;
    state.next = now + std::uint32_t(std::max<std::int64_t>(200, gap));
}

std::int32_t toy_sine(std::int32_t angle) {
    // sin(k * 2pi / 256) * 4096 for a quarter turn.
    static const std::int16_t quarter[65] = {
        0,    101,  201,  301,  401,  501,  601,  700,  799,  897,  995,  1092, 1189, 1285, 1380, 1474, 1567,
        1660, 1751, 1842, 1931, 2019, 2106, 2191, 2276, 2359, 2440, 2520, 2598, 2675, 2751, 2824, 2896, 2967,
        3035, 3102, 3166, 3229, 3290, 3349, 3406, 3461, 3513, 3564, 3612, 3659, 3703, 3745, 3784, 3822, 3857,
        3889, 3920, 3948, 3973, 3996, 4017, 4036, 4052, 4065, 4076, 4085, 4091, 4095, 4096};
    const std::int32_t k = ((angle % 4096) + 4096) % 4096 / 16;  // 0 to 255
    if (k <= 64) return quarter[k];
    if (k <= 128) return quarter[128 - k];
    if (k <= 192) return -quarter[k - 128];
    return -quarter[256 - k];
}

std::int32_t toy_cosine(std::int32_t angle) { return toy_sine(angle + 1024); }

BowlingSettings bowling_settings(const ToySettings& settings) {
    BowlingSettings s;
    s.first_pin_ms = std::max(0, settings.get("FirstPinMs", s.first_pin_ms));
    s.pin_gap_ms = std::max(0, settings.get("PinGapMs", s.pin_gap_ms));
    s.pickup = std::max(1, settings.get("Pickup", s.pickup));
    s.aim_ms = std::max(100, settings.get("AimMs", s.aim_ms));
    s.turn_speed = std::max(0, settings.get("TurnSpeed", s.turn_speed));
    s.speed = std::max(1, settings.get("Speed", s.speed));
    s.range = std::max(0, settings.get("Range", s.range));
    s.climb = std::max(1, settings.get("Climb", s.climb));
    s.start = settings.get("Start", s.start);
    s.hit_every_ms = std::max(50, settings.get("HitEveryMs", s.hit_every_ms));
    s.radius = std::max(1, settings.get("Radius", s.radius));
    s.damage = std::max(0, settings.get("Damage", s.damage));
    s.rest_ms = std::max(0, settings.get("RestMs", s.rest_ms));
    s.ball_size = std::max(0, settings.get("BallSize", s.ball_size));
    return s;
}

void bowling_stop(BowlingState& state, std::uint32_t now, BowlingChange& change) {
    if (state.phase != BowlingPhase::rolling) return;
    state.phase = BowlingPhase::resting;
    state.since = now;
    change.hit = true;
}

void bowling_update(BowlingState& state, const BowlingSettings& s, std::uint32_t now, const BowlingSarge* sarges,
                    int sarge_count, ToySpots& spots, ToyRandom& random, BowlingChange& change) {
    change = {};
    if (state.begun == 0) {
        state.begun = now == 0 ? 1 : now;
        state.since = state.begun;
        state.last = now;
    }
    const std::uint32_t step = now - state.last;
    state.last = now;
    const std::uint32_t t = now - state.since;
    switch (state.phase) {
    case BowlingPhase::waiting: {
        const bool first = state.since == state.begun;
        if (t < std::uint32_t(first ? s.first_pin_ms : s.pin_gap_ms) || spots.empty()) break;
        state.pin = spots.pick(random);
        state.phase = BowlingPhase::pin;
        state.since = now;
        change.pin_shown = true;
        break;
    }
    case BowlingPhase::pin:
        for (int i = 0; i < sarge_count; ++i) {
            const BowlingSarge& sarge = sarges[i];
            if (!sarge.present) continue;
            const std::int64_t dx = sarge.at.x - state.pin.x, dy = sarge.at.y - state.pin.y;
            if (dx * dx + dy * dy > std::int64_t(s.pickup) * s.pickup) continue;
            state.phase = BowlingPhase::aiming;
            state.since = now;
            state.player = std::uint32_t(i);
            state.heading = sarge.heading;
            state.held = sarge.held;
            state.armed = false;
            state.ball = sarge.at;
            change.aim_began = true;
            break;
        }
        break;
    case BowlingPhase::aiming: {
        const BowlingSarge& sarge = sarges[state.player];
        const std::uint16_t held = sarge.held;
        const std::uint16_t release = toy_pad_cross | toy_pad_square;
        int turn = 0;
        if (held & toy_pad_left) --turn;
        if (held & toy_pad_right) ++turn;
        if (turn != 0) {
            state.heading = (state.heading + turn * std::int32_t(std::int64_t(s.turn_speed) * step / 1000) + 4096) % 4096;
            change.aimed = true;
        }
        if ((held & release) == 0) state.armed = true;
        const bool let_go = state.armed && (held & release) != 0 && (state.held & release) == 0;
        state.held = held;
        if (let_go || t >= std::uint32_t(s.aim_ms)) {
            state.phase = BowlingPhase::rolling;
            state.since = now;
            state.ball = {sarge.at.x + s.start * toy_sine(state.heading) / 4096,
                          sarge.at.y + s.start * toy_cosine(state.heading) / 4096};
            state.travelled = 0;
            state.spin = 0;
            state.next_hit = now;
            change.released = true;
        }
        break;
    }
    case BowlingPhase::rolling: {
        const std::int32_t move = std::int32_t(std::int64_t(s.speed) * step / 1000);
        state.ball.x += move * toy_sine(state.heading) / 4096;
        state.ball.y += move * toy_cosine(state.heading) / 4096;
        state.travelled += move;
        state.spin = (state.spin + move) % 4096;
        change.rolled = true;
        if (now >= state.next_hit) {
            change.hit = true;
            state.next_hit = now + std::uint32_t(s.hit_every_ms);
        }
        if (state.travelled >= s.range) bowling_stop(state, now, change);
        break;
    }
    case BowlingPhase::resting:
        if (t >= std::uint32_t(s.rest_ms)) {
            state.phase = BowlingPhase::waiting;
            state.since = now;
            change.done = true;
        }
        break;
    }
}

LavaSettings lava_settings(const ToySettings& settings) {
    LavaSettings s;
    s.first_ms = std::max(0, settings.get("FirstMs", s.first_ms));
    s.gap_ms = std::max(500, settings.get("GapMs", s.gap_ms));
    s.grow_ms = std::max(500, settings.get("GrowMs", s.grow_ms));
    s.most = std::clamp(settings.get("Most", s.most), 1, lava_patches);
    s.keep_away = std::max(0, settings.get("KeepAway", s.keep_away));
    s.burn_every_ms = std::max(100, settings.get("BurnEveryMs", s.burn_every_ms));
    s.damage = std::max(0, settings.get("Damage", s.damage));
    for (int i = 0; i < lava_sizes; ++i)
        s.radius[std::size_t(i)] = std::max(1, settings.get("Radius" + std::to_string(i + 1), s.radius[std::size_t(i)]));
    return s;
}

void lava_update(LavaState& state, const LavaSettings& s, std::uint32_t now, const ToyPoint* sarges, int sarge_count,
                 const ToySpots& spots, ToyRandom& random, LavaChange& change) {
    change = {};
    if (state.begun == 0) {
        state.begun = now == 0 ? 1 : now;
        state.next_patch = state.begun + std::uint32_t(s.first_ms);
    }
    int open = 0;
    for (std::size_t i = 0; i < state.patches.size(); ++i) {
        LavaPatch& patch = state.patches[i];
        if (!patch.open) continue;
        ++open;
        if (patch.size + 1 < lava_sizes && now - patch.grew >= std::uint32_t(s.grow_ms)) {
            ++patch.size;
            patch.grew = now;
            change.grew[i] = true;
        }
    }
    if (now >= state.next_patch && open < s.most && !spots.empty()) {
        // A spot away from every sarge, from a few tries.
        for (int attempt = 0; attempt < 8; ++attempt) {
            ToyPoint at = spots.pick(random);
            at.x += random.range(-1500, 1500);
            at.y += random.range(-1500, 1500);
            bool clear = true;
            for (int k = 0; k < sarge_count && clear; ++k) {
                const std::int64_t dx = at.x - sarges[k].x, dy = at.y - sarges[k].y;
                clear = dx * dx + dy * dy >= std::int64_t(s.keep_away) * s.keep_away;
            }
            if (!clear) continue;
            for (std::size_t i = 0; i < state.patches.size(); ++i) {
                LavaPatch& patch = state.patches[i];
                if (patch.open) continue;
                patch = {true, at, 0, now};
                change.opened[i] = true;
                break;
            }
            break;
        }
        state.next_patch = now + std::uint32_t(s.gap_ms);
    }
    if (open > 0 && now >= state.next_burn) {
        change.burn = true;
        state.next_burn = now + std::uint32_t(s.burn_every_ms);
    }
}

std::vector<ToyFloor> parse_toy_floors(const std::string& text) {
    std::vector<ToyFloor> floors;
    std::istringstream lines(text);
    std::string line;
    while (std::getline(lines, line)) {
        line = line.substr(0, line.find(';'));
        const auto equals = line.find('=');
        if (equals == std::string::npos) continue;
        std::string key = lower(line.substr(0, equals));
        key.erase(std::remove_if(key.begin(), key.end(), [](unsigned char ch) { return std::isspace(ch); }), key.end());
        if (key != "floor") continue;
        std::string values = line.substr(equals + 1);
        std::replace(values.begin(), values.end(), ',', ' ');
        std::istringstream numbers(values);
        ToyFloor floor;
        if (!(numbers >> floor.x0 >> floor.y0 >> floor.x1 >> floor.y1 >> floor.low >> floor.high >> floor.rise)) continue;
        if (floor.x1 <= floor.x0 || floor.y1 <= floor.y0 || floor.rise < 0 || floor.rise > 4) continue;
        floors.push_back(floor);
    }
    return floors;
}

bool toy_floor_at(const std::vector<ToyFloor>& floors, std::int32_t x, std::int32_t y, std::int32_t& height) {
    for (auto it = floors.rbegin(); it != floors.rend(); ++it) {
        const ToyFloor& f = *it;
        if (x < f.x0 || x >= f.x1 || y < f.y0 || y >= f.y1) continue;
        const std::int64_t span = f.high - f.low;
        switch (f.rise) {
        case 1: height = f.low + std::int32_t(span * (y - f.y0) / (f.y1 - f.y0)); break;
        case 2: height = f.low + std::int32_t(span * (f.y1 - y) / (f.y1 - f.y0)); break;
        case 3: height = f.low + std::int32_t(span * (x - f.x0) / (f.x1 - f.x0)); break;
        case 4: height = f.low + std::int32_t(span * (f.x1 - x) / (f.x1 - f.x0)); break;
        default: height = f.high; break;
        }
        return true;
    }
    return false;
}

ToyPoint toy_local(ToyPoint world, ToyPoint origin, std::int32_t heading) {
    // The model's x axis is (cos, -sin) in the world and its y axis is
    // (sin, cos), as turn() writes them.
    const std::int64_t dx = world.x - origin.x, dy = world.y - origin.y;
    const std::int64_t s = toy_sine(heading), c = toy_cosine(heading);
    return {std::int32_t((dx * c - dy * s) / 4096), std::int32_t((dx * s + dy * c) / 4096)};
}

LunchboxSettings lunchbox_settings(const ToySettings& settings) {
    LunchboxSettings s;
    s.first_ms = std::max(0, settings.get("FirstMs", s.first_ms));
    s.gap_ms = std::max(1000, settings.get("GapMs", s.gap_ms));
    s.warn_ms = std::max(0, settings.get("WarnMs", s.warn_ms));
    s.fall_ms = std::max(1, settings.get("FallMs", s.fall_ms));
    s.drop_height = settings.get("DropHeight", s.drop_height);
    s.stand_ms = std::max(1000, settings.get("StandMs", s.stand_ms));
    s.after_prize_ms = std::max(0, settings.get("AfterPrizeMs", s.after_prize_ms));
    s.leave_ms = std::max(1, settings.get("LeaveMs", s.leave_ms));
    s.open_ms = std::max(0, settings.get("OpenMs", s.open_ms));
    s.unfold_ms = std::max(0, settings.get("UnfoldMs", s.unfold_ms));
    s.away_ms = std::max(0, settings.get("AwayMs", s.away_ms));
    s.hinge_y = settings.get("HingeY", s.hinge_y);
    s.hinge_z = settings.get("HingeZ", s.hinge_z);
    s.damage = std::max(0, settings.get("Damage", s.damage));
    s.radius = std::max(1, settings.get("Radius", s.radius));
    s.step = std::max(1, settings.get("Step", s.step));
    s.scale_up = std::max(0, settings.get("ScaleUp", s.scale_up));
    s.scale_up_ms = std::max(0, settings.get("ScaleUpMs", s.scale_up_ms));
    s.keep_away = std::max(0, settings.get("KeepAway", s.keep_away));
    s.flat = std::max(0, settings.get("Flat", s.flat));
    s.prize = std::clamp(settings.get("Prize", s.prize), 2, 9);
    s.ammo = std::clamp(settings.get("Ammo", s.ammo), 1, 99);
    s.pickup = std::max(1, settings.get("Pickup", s.pickup));
    s.prize_x = settings.get("PrizeX", s.prize_x);
    s.prize_y = settings.get("PrizeY", s.prize_y);
    return s;
}

void lunchbox_drop(LunchboxState& state, ToyPoint at, std::int32_t heading, std::uint32_t now) {
    state.phase = LunchboxPhase::warning;
    state.since = now;
    state.at = at;
    state.heading = heading;
    state.prize_gone = 0;
    state.opened = false;
}

void lunchbox_retry(LunchboxState& state, std::uint32_t now) { state.next = now + 3000; }

void lunchbox_prize_taken(LunchboxState& state, std::uint32_t now) {
    if (state.phase == LunchboxPhase::standing && state.prize_gone == 0) state.prize_gone = now == 0 ? 1 : now;
}

bool lunchbox_floors_up(const LunchboxState& state) {
    return state.phase == LunchboxPhase::standing && state.opened;
}

void lunchbox_update(LunchboxState& state, const LunchboxSettings& s, std::uint32_t now, LunchboxChange& change) {
    change = {};
    if (state.begun == 0) {
        state.begun = now == 0 ? 1 : now;
        state.next = state.begun + std::uint32_t(s.first_ms);
    }
    const std::uint32_t t = now - state.since;
    switch (state.phase) {
    case LunchboxPhase::waiting:
        change.want_spot = now >= state.next;
        break;
    case LunchboxPhase::warning:
        change.height = s.drop_height;
        change.shadow = s.warn_ms > 0 ? std::int32_t(std::min<std::uint32_t>(4096, 4096u * t / std::uint32_t(s.warn_ms))) : 4096;
        if (t >= std::uint32_t(s.warn_ms)) {
            state.phase = LunchboxPhase::falling;
            state.since = now;
            change.fell = true;
        }
        break;
    case LunchboxPhase::falling:
        change.shadow = 4096;
        if (t >= std::uint32_t(s.fall_ms)) {
            state.phase = LunchboxPhase::standing;
            state.since = now;
            change.landed = true;
        } else {
            const std::int64_t left = s.fall_ms - std::int32_t(t);
            change.height = std::int32_t(std::int64_t(s.drop_height) * left * left / (std::int64_t(s.fall_ms) * s.fall_ms));
        }
        break;
    case LunchboxPhase::standing: {
        const auto part = [](std::uint32_t done, std::int32_t whole) {
            return whole <= 0 ? 4096 : std::int32_t(std::min<std::uint32_t>(4096, 4096u * done / std::uint32_t(whole)));
        };
        change.lid = part(t, s.open_ms);
        change.unfold = t < std::uint32_t(s.open_ms) ? 0 : part(t - std::uint32_t(s.open_ms), s.unfold_ms);
        if (!state.opened && change.unfold >= 4096) {
            state.opened = true;
            change.opened = true;
        }
        // Then a hand lifts the lunchbox off, faster and faster.
        const std::uint32_t up = std::uint32_t(s.open_ms) + std::uint32_t(s.unfold_ms);
        if (t >= up) {
            const std::int64_t part_up = part(t - up, s.away_ms);
            change.box_lift = std::int32_t(std::int64_t(s.drop_height) * part_up * part_up / (4096 * 4096));
            change.box_gone = part_up >= 4096;
        }
        if (t >= std::uint32_t(s.stand_ms) ||
            (state.prize_gone != 0 && now - state.prize_gone >= std::uint32_t(s.after_prize_ms))) {
            state.phase = LunchboxPhase::leaving;
            state.since = now;
            change.left = true;
        }
        break;
    }
    case LunchboxPhase::leaving:
        if (state.opened) {
            // The dollhouse folds back down and is gone.
            change.lid = 4096;
            change.box_lift = s.drop_height;
            change.box_gone = true;
            change.unfold = 4096 - std::int32_t(std::int64_t(4096) * std::min<std::uint32_t>(t, s.leave_ms) / s.leave_ms);
        } else {
            change.height = std::int32_t(std::int64_t(s.drop_height) * std::min<std::uint32_t>(t, s.leave_ms) / s.leave_ms);
            change.shadow = 4096 - std::int32_t(std::int64_t(4096) * std::min<std::uint32_t>(t, s.leave_ms) / s.leave_ms);
        }
        if (t >= std::uint32_t(s.leave_ms)) {
            state.phase = LunchboxPhase::waiting;
            state.since = now;
            state.next = now + std::uint32_t(s.gap_ms);
            change.gone = true;
        }
        break;
    }
}

BeadSettings bead_settings(const ToySettings& settings) {
    BeadSettings s;
    s.first_ms = std::max(0, settings.get("FirstMs", s.first_ms));
    s.stops = std::clamp(settings.get("Stops", s.stops), 3, 8);
    s.high = std::max(0, settings.get("High", s.high));
    s.low = settings.get("Low", s.low);
    s.clear = std::max(0, settings.get("Clear", s.clear));
    s.piece = std::clamp(settings.get("Piece", s.piece), 1000, 12000);
    s.beads = std::clamp(settings.get("Beads", s.beads), 1, bead_most);
    s.slow = std::max(0, settings.get("Slow", s.slow));
    s.pause_ms = std::max(0, settings.get("PauseMs", s.pause_ms));
    s.rebuild_ms = std::max(0, settings.get("RebuildMs", s.rebuild_ms));
    s.fast = std::max(0, settings.get("Fast", s.fast));
    s.board = std::max(1, settings.get("Board", s.board));
    s.reach = std::max(0, settings.get("Reach", s.reach));
    s.hop_ms = std::max(0, settings.get("HopMs", s.hop_ms));
    s.ride_ms = std::max(0, settings.get("RideMs", s.ride_ms));
    s.bead_size = std::max(1, settings.get("BeadSize", s.bead_size));
    return s;
}

namespace {
std::int64_t distance2(ToyPoint a, ToyPoint b) {
    const std::int64_t dx = a.x - b.x, dy = a.y - b.y;
    return dx * dx + dy * dy;
}

std::int64_t root(std::int64_t value) {
    return value <= 0 ? 0 : std::int64_t(std::sqrt(double(value)));
}
}  // namespace

std::vector<ToyPoint> bead_stops(const ToySpots& spots, int count) {
    const std::uint32_t kept = std::min<std::uint32_t>(spots.count, std::uint32_t(spots.points.size()));
    std::vector<ToyPoint> stops;
    if (kept == 0) return stops;
    // Start from the spot farthest from the first, then keep adding the
    // spot farthest from every stop so far.
    std::vector<ToyPoint> pool(spots.points.begin(), spots.points.begin() + kept);
    ToyPoint first = pool[0];
    for (const ToyPoint& p : pool)
        if (distance2(p, pool[0]) > distance2(first, pool[0])) first = p;
    stops.push_back(first);
    while (int(stops.size()) < count) {
        ToyPoint best = pool[0];
        std::int64_t best_gap = -1;
        for (const ToyPoint& p : pool) {
            std::int64_t gap = INT64_MAX;
            for (const ToyPoint& s : stops) gap = std::min(gap, distance2(p, s));
            if (gap > best_gap) best_gap = gap, best = p;
        }
        if (best_gap <= 0) break;
        stops.push_back(best);
    }
    std::int64_t cx = 0, cy = 0;
    for (const ToyPoint& s : stops) cx += s.x, cy += s.y;
    cx /= std::int64_t(stops.size()), cy /= std::int64_t(stops.size());
    // Round the middle by angle, in whole numbers so every peer agrees:
    // the upper half first, then by the turn from one to the other.
    std::sort(stops.begin(), stops.end(), [&](ToyPoint a, ToyPoint b) {
        const std::int64_t ax = a.x - cx, ay = a.y - cy, bx = b.x - cx, by = b.y - cy;
        const int ha = ay < 0 || (ay == 0 && ax < 0), hb = by < 0 || (by == 0 && bx < 0);
        if (ha != hb) return ha < hb;
        return ax * by - ay * bx > 0;
    });
    return stops;
}

std::vector<ToyPoint3> bead_wire(const std::vector<ToyPoint>& stops,
                                 const std::function<std::int32_t(std::int32_t, std::int32_t)>& ground,
                                 const BeadSettings& s) {
    std::vector<ToyPoint3> wire;
    if (stops.size() < 2) return wire;
    std::int64_t loop = 0;
    for (std::size_t i = 0; i < stops.size(); ++i) loop += root(distance2(stops[i], stops[(i + 1) % stops.size()]));
    // Each span between stops takes whole pieces; lengthen the piece until
    // they all fit.
    std::int64_t piece = std::max<std::int64_t>(s.piece, (loop + wire_most - 1) / wire_most);
    const auto pieces_for = [&](std::int64_t length) {
        std::int64_t total = 0;
        for (std::size_t i = 0; i < stops.size(); ++i)
            total += std::max<std::int64_t>(1, (root(distance2(stops[i], stops[(i + 1) % stops.size()])) + length - 1) / length);
        return total;
    };
    while (pieces_for(piece) > wire_most) piece += piece / 16 + 1;
    std::vector<bool> stop_point;
    for (std::size_t i = 0; i < stops.size(); ++i) {
        const ToyPoint a = stops[i], b = stops[(i + 1) % stops.size()];
        const std::int64_t span = root(distance2(a, b));
        const int pieces = int(std::max<std::int64_t>(1, (span + piece - 1) / piece));
        for (int k = 0; k < pieces; ++k) {
            const ToyPoint p{a.x + std::int32_t(std::int64_t(b.x - a.x) * k / pieces),
                             a.y + std::int32_t(std::int64_t(b.y - a.y) * k / pieces)};
            // Low at the stop, rising as a sine to high halfway.
            const std::int32_t lift = k == 0 ? s.low
                                             : std::max(s.clear, s.low + std::int32_t((s.high - s.low) *
                                                                                      toy_sine(2048 * k / pieces) / 4096));
            wire.push_back({p.x, p.y, ground(p.x, p.y) + lift});
            stop_point.push_back(k == 0);
        }
    }
    // Lift a piece whose middle would run into a hill, a stop's end only
    // when the other end cannot take it all.
    for (int pass = 0; pass < 4; ++pass) {
        for (std::size_t i = 0; i < wire.size(); ++i) {
            ToyPoint3& a = wire[i];
            ToyPoint3& b = wire[(i + 1) % wire.size()];
            for (int q = 1; q < 4; ++q) {
                const std::int32_t x = a.x + (b.x - a.x) * q / 4, y = a.y + (b.y - a.y) * q / 4;
                const std::int32_t line = a.z + (b.z - a.z) * q / 4;
                const std::int32_t need = ground(x, y) + s.clear - line;
                if (need <= 0) continue;
                const bool a_stop = stop_point[i], b_stop = stop_point[(i + 1) % wire.size()];
                if (a_stop && !b_stop) b.z += need * 4 / q;
                else if (b_stop && !a_stop) a.z += need * 4 / (4 - q);
                else a.z += need, b.z += need;
            }
        }
    }
    return wire;
}

void bead_set_wire(BeadState& state, const BeadSettings& settings, std::vector<ToyPoint3> wire,
                   const std::vector<ToyPoint>& stops) {
    state.wire = std::move(wire);
    state.starts.clear();
    state.stop_along.clear();
    state.length = 0;
    state.fresh = true;
    for (std::size_t i = 0; i < state.wire.size(); ++i) {
        state.starts.push_back(state.length);
        for (const ToyPoint& stop : stops)
            if (stop.x == state.wire[i].x && stop.y == state.wire[i].y) state.stop_along.push_back(state.length);
        const ToyPoint3 a = state.wire[i], b = state.wire[(i + 1) % state.wire.size()];
        const std::int64_t dx = b.x - a.x, dy = b.y - a.y, dz = b.z - a.z;
        state.length += std::max<std::int64_t>(1, root(dx * dx + dy * dy + dz * dz));
    }
    // Beads start spread evenly round the loop.
    for (int k = 0; k < bead_most; ++k) {
        state.along[std::size_t(k)] = state.length * 1000 * k / std::max(1, settings.beads);
        state.rider[std::size_t(k)] = -1;
        state.wait_until[std::size_t(k)] = 0;
    }
    state.built = state.last;
}

ToyPoint3 bead_point(const BeadState& state, std::int64_t along) {
    if (state.wire.empty()) return {};
    along %= state.length;
    if (along < 0) along += state.length;
    const auto next = std::upper_bound(state.starts.begin(), state.starts.end(), along);
    const std::size_t i = std::size_t(next - state.starts.begin()) - 1;
    const std::int64_t start = state.starts[i];
    const std::int64_t end = i + 1 < state.starts.size() ? state.starts[i + 1] : state.length;
    const ToyPoint3 a = state.wire[i], b = state.wire[(i + 1) % state.wire.size()];
    const std::int64_t t = along - start, span = std::max<std::int64_t>(1, end - start);
    return {a.x + std::int32_t((b.x - a.x) * t / span), a.y + std::int32_t((b.y - a.y) * t / span),
            a.z + std::int32_t((b.z - a.z) * t / span)};
}

ToyPoint3 bead_at(const BeadState& state, int bead, ToyPoint3* direction) {
    const std::int64_t along = state.along[std::size_t(bead)] / 1000;
    const ToyPoint3 here = bead_point(state, along);
    if (direction) {
        const ToyPoint3 ahead = bead_point(state, along + 64);
        const std::int64_t dx = ahead.x - here.x, dy = ahead.y - here.y, dz = ahead.z - here.z;
        const std::int64_t length = std::max<std::int64_t>(1, root(dx * dx + dy * dy + dz * dz));
        *direction = {std::int32_t(dx * 4096 / length), std::int32_t(dy * 4096 / length), std::int32_t(dz * 4096 / length)};
    }
    return here;
}

int bead_ridden_by(const BeadState& state, int player) {
    for (int k = 0; k < bead_most; ++k)
        if (state.rider[std::size_t(k)] == player) return k;
    return -1;
}

void bead_update(BeadState& state, const BeadSettings& s, std::uint32_t now, const ToyPoint3* sarges, int sarge_count,
                 const std::uint32_t* pressed, BeadChange& change) {
    change = {};
    if (state.begun == 0) {
        state.begun = now == 0 ? 1 : now;
        state.last = now;
    }
    if (state.wire.empty()) {
        change.want_wire = now - state.begun >= std::uint32_t(s.first_ms);
        state.last = now;
        return;
    }
    // In time the wire moves to take in where the sarges have been since,
    // but never from under a rider.
    bool ridden = false;
    for (int k = 0; k < bead_most; ++k) ridden = ridden || state.rider[std::size_t(k)] >= 0;
    if (s.rebuild_ms > 0 && !ridden && now - state.built >= std::uint32_t(s.rebuild_ms)) {
        change.want_wire = true;
        state.last = now;
        return;
    }
    const std::int64_t dt = std::int64_t(std::min<std::uint32_t>(now - state.last, 200u));
    state.last = now;
    for (int k = 0; k < s.beads; ++k) {
        const int rider = state.rider[std::size_t(k)];
        // An empty bead waits at a stop, low over the ground, for a rider.
        if (rider < 0 && std::int32_t(now - state.wait_until[std::size_t(k)]) < 0) continue;
        const std::int64_t speed = rider >= 0 ? s.fast : s.slow;
        const std::int64_t from = state.along[std::size_t(k)];
        std::int64_t to = from + speed * dt;
        if (rider < 0 && s.pause_ms > 0) {
            for (const std::int64_t stop : state.stop_along) {
                for (const std::int64_t at : {stop * 1000, (stop + state.length) * 1000}) {
                    if (from < at && at <= to) {
                        to = at;
                        state.wait_until[std::size_t(k)] = now + std::uint32_t(s.pause_ms);
                    }
                }
            }
        }
        state.along[std::size_t(k)] = to % (state.length * 1000);
        // A long ride ends at the next stop, low over the ground, so a
        // rider who does not know about Down is not carried for ever.
        if (rider < 0 || now - state.ride_since[std::size_t(k)] < std::uint32_t(s.ride_ms)) continue;
        for (const std::int64_t stop : state.stop_along) {
            for (const std::int64_t at : {stop * 1000, (stop + state.length) * 1000}) {
                if (from < at && at <= to) {
                    state.rider[std::size_t(k)] = -1;
                    state.hop_until[std::size_t(rider)] = now + std::uint32_t(s.hop_ms);
                    change.hopped[std::size_t(rider)] = true;
                }
            }
        }
    }
    for (int p = 0; p < std::min(sarge_count, 2); ++p) {
        const int riding = bead_ridden_by(state, p);
        if (riding >= 0) {
            state.near[std::size_t(p)] = true;
            if (pressed[p] & (toy_pad_down | toy_pad_square)) {
                state.rider[std::size_t(riding)] = -1;
                state.hop_until[std::size_t(p)] = now + std::uint32_t(s.hop_ms);
                change.hopped[std::size_t(p)] = true;
                change.leapt[std::size_t(p)] = (pressed[p] & toy_pad_square) != 0;
            }
            continue;
        }
        int reached = -1;
        for (int k = 0; k < s.beads && reached < 0; ++k) {
            if (state.rider[std::size_t(k)] >= 0) continue;
            const ToyPoint3 bead = bead_at(state, k);
            const ToyPoint3 feet = sarges[p];
            const std::int64_t dx = bead.x - feet.x, dy = bead.y - feet.y;
            const std::int32_t above = bead.z - feet.z;
            if (dx * dx + dy * dy <= std::int64_t(s.board) * s.board && above >= -s.bead_size && above <= s.reach)
                reached = k;
        }
        const bool was_near = state.near[std::size_t(p)];
        state.near[std::size_t(p)] = reached >= 0;
        if (reached < 0 || was_near || state.fresh || std::int32_t(now - state.hop_until[std::size_t(p)]) < 0) continue;
        state.rider[std::size_t(reached)] = p;
        state.ride_since[std::size_t(reached)] = now;
        change.boarded[std::size_t(p)] = true;
    }
    state.fresh = false;
}

JackSettings jack_settings(const ToySettings& settings) {
    JackSettings s;
    s.lives = std::clamp(settings.get("Lives", s.lives), 1, 9);
    s.start_ms = std::max(0, settings.get("StartMs", s.start_ms));
    s.fuse_ms = std::max(3000, settings.get("FuseMs", s.fuse_ms));
    s.pass_reach = std::max(1, settings.get("PassReach", s.pass_reach));
    s.pass_back_ms = std::max(0, settings.get("PassBackMs", s.pass_back_ms));
    s.pop_ms = std::max(500, settings.get("PopMs", s.pop_ms));
    s.fall_ms = std::max(1, settings.get("FallMs", s.fall_ms));
    s.hover = std::max(0, settings.get("Hover", s.hover));
    s.damage = std::max(0, settings.get("Damage", s.damage));
    s.event_gap_ms = std::max(1000, settings.get("EventGapMs", s.event_gap_ms));
    s.event_reach = std::max(1, settings.get("EventReach", s.event_reach));
    s.bonus_ms = std::max(0, settings.get("BonusMs", s.bonus_ms));
    s.combo_length = std::clamp(settings.get("ComboLength", s.combo_length), 1, jack_combo_most);
    s.combo_ms = std::max(1000, settings.get("ComboMs", s.combo_ms));
    s.simon_length = std::clamp(settings.get("SimonLength", s.simon_length), 1, jack_combo_most);
    s.simon_ms = std::max(1000, settings.get("SimonMs", s.simon_ms));
    s.simon_spread = std::max(1, settings.get("SimonSpread", s.simon_spread));
    s.tile_size = std::max(1, settings.get("TileSize", s.tile_size));
    s.scramble_ms = std::max(0, settings.get("ScrambleMs", s.scramble_ms));
    return s;
}

namespace {
constexpr std::uint16_t combo_buttons[] = {toy_pad_up, toy_pad_down, toy_pad_left, toy_pad_right,
                                           toy_pad_cross, toy_pad_circle};
constexpr std::uint16_t any_combo_button =
    toy_pad_up | toy_pad_down | toy_pad_left | toy_pad_right | toy_pad_cross | toy_pad_circle | toy_pad_square |
    toy_pad_triangle;
const char* const tile_names[jack_tiles] = {"RED", "BLUE", "GREEN", "YELLOW"};

const char* button_name(std::uint16_t button) {
    switch (button) {
    case toy_pad_up: return "UP";
    case toy_pad_down: return "DOWN";
    case toy_pad_left: return "LEFT";
    case toy_pad_right: return "RIGHT";
    case toy_pad_cross: return "X";
    case toy_pad_circle: return "O";
    default: return "?";
    }
}

void close_event(JackState& state, const JackSettings& s, std::uint32_t now, JackChange& change) {
    state.event = JackEvent::none;
    state.player = -1;
    state.next_event = now + std::uint32_t(s.event_gap_ms);
    change.event_closed = true;
}

void win_event(JackState& state, const JackSettings& s, std::uint32_t now, JackChange& change) {
    state.fuse = std::max(1000, state.fuse - s.bonus_ms);
    change.event_won = true;
    close_event(state, s, now, change);
}

void lose_event(JackState& state, const JackSettings& s, std::uint32_t now, JackChange& change) {
    state.scrambled_until[std::size_t(state.player)] = now + std::uint32_t(s.scramble_ms);
    change.event_lost = true;
    close_event(state, s, now, change);
}

std::string seconds(std::int64_t ms) { return std::to_string(std::max<std::int64_t>(0, (ms + 999) / 1000)); }
}  // namespace

ToyPoint jack_tile_centre(const JackState& state, const JackSettings& s, int tile) {
    const std::int32_t d = s.simon_spread;
    const ToyPoint offsets[jack_tiles] = {{d, 0}, {0, d}, {-d, 0}, {0, -d}};
    return {state.event_at.x + offsets[tile].x, state.event_at.y + offsets[tile].y};
}

int jack_tile_at(const JackState& state, const JackSettings& s, ToyPoint at) {
    for (int k = 0; k < jack_tiles; ++k) {
        const ToyPoint c = jack_tile_centre(state, s, k);
        if (std::abs(at.x - c.x) <= s.tile_size && std::abs(at.y - c.y) <= s.tile_size) return k;
    }
    return -1;
}

void jack_open_event(JackState& state, const JackSettings& s, ToyPoint at, ToyRandom& random) {
    state.event = random.range(0, 1) == 0 ? JackEvent::combo : JackEvent::simon;
    state.event_at = at;
    state.player = -1;
    state.progress = 0;
    state.on_tile = -1;
    if (state.event == JackEvent::combo) {
        state.length = s.combo_length;
        for (int k = 0; k < state.length; ++k)
            state.combo[std::size_t(k)] = combo_buttons[random.range(0, int(std::size(combo_buttons)) - 1)];
    } else {
        state.length = s.simon_length;
        for (int k = 0; k < state.length; ++k) {
            // Never the same tile twice in a row: a step must go somewhere.
            int tile = random.range(0, jack_tiles - 1);
            if (k > 0 && tile == state.simon[std::size_t(k - 1)]) tile = (tile + 1) % jack_tiles;
            state.simon[std::size_t(k)] = std::int8_t(tile);
        }
    }
}

bool jack_scrambled(const JackState& state, int player, std::uint32_t now) {
    return player >= 0 && player < 2 && std::int32_t(state.scrambled_until[std::size_t(player)] - now) > 0;
}

std::uint32_t jack_scramble(std::uint32_t word) {
    std::uint32_t out = word & ~((0xf0u << 16) | 0xf0u);
    for (const std::uint32_t shift : {0u, 16u}) {
        const std::uint32_t half = word >> shift;
        std::uint32_t swapped = 0;
        if (half & toy_pad_up) swapped |= toy_pad_down;
        if (half & toy_pad_down) swapped |= toy_pad_up;
        if (half & toy_pad_left) swapped |= toy_pad_right;
        if (half & toy_pad_right) swapped |= toy_pad_left;
        out |= swapped << shift;
    }
    return out;
}

void jack_update(JackState& state, const JackSettings& s, std::uint32_t now, const ToyPoint3* sarges, int sarge_count,
                 const std::uint32_t* pressed, ToyRandom& random, JackChange& change) {
    change = {};
    if (state.begun == 0) {
        state.begun = now == 0 ? 1 : now;
        state.since = state.begun;
        state.last = now;
        state.lives = {s.lives, s.lives};
        state.next_event = state.begun + std::uint32_t(s.start_ms) + std::uint32_t(s.event_gap_ms) / 2;
    }
    const std::int32_t dt = std::int32_t(std::min<std::uint32_t>(now - state.last, 200u));
    state.last = now;
    const bool both = sarge_count >= 2;
    switch (state.phase) {
    case JackPhase::waiting:
        if (both && now - state.begun >= std::uint32_t(s.start_ms)) {
            state.phase = JackPhase::held;
            state.holder = random.range(0, 1);
            state.fuse = s.fuse_ms;
            state.pass_after = now;
            change.started = true;
        }
        return;
    case JackPhase::over:
        return;
    case JackPhase::popping:
        if (now - state.since >= std::uint32_t(s.pop_ms)) {
            if (state.lives[std::size_t(state.holder)] <= 0) {
                state.phase = JackPhase::over;
                state.winner = 1 - state.holder;
                change.over = true;
                return;
            }
            state.phase = JackPhase::held;
            state.holder = 1 - state.holder;
            state.fuse = s.fuse_ms;
            state.pass_after = now + std::uint32_t(s.pass_back_ms);
            change.next_box = true;
        }
        return;
    case JackPhase::held:
        break;
    }
    state.fuse -= dt;
    if (both && std::int32_t(now - state.pass_after) >= 0) {
        const std::int64_t dx = sarges[0].x - sarges[1].x, dy = sarges[0].y - sarges[1].y;
        if (dx * dx + dy * dy <= std::int64_t(s.pass_reach) * s.pass_reach) {
            state.holder = 1 - state.holder;
            state.pass_after = now + std::uint32_t(s.pass_back_ms);
            change.passed = true;
        }
    }
    // The event.
    if (state.event == JackEvent::none) {
        change.want_event = std::int32_t(now - state.next_event) >= 0;
    } else if (state.player < 0) {
        const int p = 1 - state.holder;
        if (p < sarge_count) {
            const std::int64_t dx = sarges[p].x - state.event_at.x, dy = sarges[p].y - state.event_at.y;
            if (dx * dx + dy * dy <= std::int64_t(s.event_reach) * s.event_reach) {
                state.player = p;
                state.event_since = now;
                state.progress = 0;
                state.on_tile = -1;
                change.event_began = true;
            }
        }
    } else {
        const int p = state.player;
        const std::uint32_t limit = std::uint32_t(state.event == JackEvent::combo ? s.combo_ms : s.simon_ms);
        if (state.event == JackEvent::combo) {
            const std::uint32_t buttons = pressed[p] & any_combo_button;
            if (buttons != 0) {
                if (buttons == state.combo[std::size_t(state.progress)]) ++state.progress;
                else return lose_event(state, s, now, change);
            }
        } else {
            const int tile = jack_tile_at(state, s, {sarges[p].x, sarges[p].y});
            if (tile >= 0 && tile != state.on_tile) {
                if (tile == state.simon[std::size_t(state.progress)]) ++state.progress;
                else return lose_event(state, s, now, change);
            }
            state.on_tile = tile;
        }
        if (state.progress >= state.length) return win_event(state, s, now, change);
        if (now - state.event_since >= limit) return lose_event(state, s, now, change);
    }
    if (state.fuse <= 0) {
        state.fuse = 0;
        state.phase = JackPhase::popping;
        state.since = now;
        --state.lives[std::size_t(state.holder)];
        change.popped = true;
        // The event goes with the pop.
        if (state.event != JackEvent::none) close_event(state, s, now, change);
    }
}

std::vector<std::string> jack_lines(const JackState& state, const JackSettings& s, int player, std::uint32_t now) {
    std::vector<std::string> lines;
    if (state.begun == 0) return lines;
    const std::string lives = "LIVES " + std::to_string(state.lives[std::size_t(player)]);
    switch (state.phase) {
    case JackPhase::waiting:
        lines.push_back(lives + "   LETTER BLOCK SOON");
        return lines;
    case JackPhase::over:
        // The game's own Player N Wins! screen follows.
        return lines;
    case JackPhase::popping:
        lines.push_back(lives + "   SQUASH!");
        lines.push_back(state.holder == player ? "YOU GOT SQUASHED" : "THEY GOT SQUASHED");
        return lines;
    case JackPhase::held:
        break;
    }
    const bool holding = state.holder == player;
    lines.push_back(lives + "   BLOCK " + seconds(state.fuse) + (holding ? "   YOU HAVE IT!" : ""));
    if (holding) {
        lines.push_back("TOUCH THEM TO PASS IT");
    } else if (state.event != JackEvent::none && state.player < 0) {
        lines.push_back("FIND THE STAR FOR AN EVENT");
    } else if (state.player == player) {
        const std::uint32_t limit = std::uint32_t(state.event == JackEvent::combo ? s.combo_ms : s.simon_ms);
        std::string line = state.event == JackEvent::combo ? "COMBO:" : "SIMON SAYS:";
        for (int k = 0; k < state.length; ++k) {
            line += ' ';
            if (k < state.progress) line += '*';
            else if (state.event == JackEvent::combo) line += button_name(state.combo[std::size_t(k)]);
            else line += tile_names[state.simon[std::size_t(k)]];
        }
        lines.push_back(line + "  " + seconds(std::int64_t(limit) - std::int64_t(now - state.event_since)));
    }
    if (jack_scrambled(state, player, now))
        lines.push_back("CONTROLS MIXED UP " + seconds(std::int64_t(state.scrambled_until[std::size_t(player)] - now)));
    return lines;
}

}  // namespace am3d::recomp::detail
