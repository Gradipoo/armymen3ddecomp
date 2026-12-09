// SPDX-License-Identifier: GPL-3.0-or-later
#include "big_shoe.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <sstream>

namespace am3d::recomp::detail {

namespace {

// Maps hold 256 cells of 1024 units each way. Keep one cell from the edge.
constexpr std::int32_t map_low = 1024;
constexpr std::int32_t map_high = 255 * 1024;

std::string trim(const std::string& text) {
    std::size_t begin = 0;
    std::size_t end = text.size();
    while (begin < end && std::isspace(static_cast<unsigned char>(text[begin]))) ++begin;
    while (end > begin && std::isspace(static_cast<unsigned char>(text[end - 1]))) --end;
    return text.substr(begin, end - begin);
}

bool same_key(const std::string& a, const char* b) {
    std::size_t i = 0;
    for (; i < a.size() && b[i] != 0; ++i)
        if (std::tolower(static_cast<unsigned char>(a[i])) != std::tolower(static_cast<unsigned char>(b[i])))
            return false;
    return i == a.size() && b[i] == 0;
}

std::uint16_t new_presses(std::uint16_t held, std::uint16_t before) {
    return std::uint16_t(held & ~before);
}

} // namespace

bool parse_big_shoe_settings(const std::string& text, BigShoeSettings& settings) {
    struct Key {
        const char* name;
        std::int32_t BigShoeSettings::*field;
        std::int32_t low;
        std::int32_t high;
    };
    static const Key keys[] = {
        {"AimRadius", &BigShoeSettings::aim_radius, 0, 65536},
        {"ShoeRadius", &BigShoeSettings::shoe_radius, 1, 32768},
        {"ShoeDamage", &BigShoeSettings::shoe_damage, 0, 100000},
        {"FallMs", &BigShoeSettings::fall_ms, 1, 60000},
        {"DropHeight", &BigShoeSettings::drop_height, 0, 30000},
        {"AimMs", &BigShoeSettings::aim_ms, 1, 600000},
        {"CursorSpeed", &BigShoeSettings::cursor_speed, 1, 65536},
        {"LandMs", &BigShoeSettings::land_ms, 0, 60000},
    };
    bool any = false;
    std::istringstream lines(text);
    std::string line;
    while (std::getline(lines, line)) {
        if (const auto comment = line.find(';'); comment != std::string::npos) line.resize(comment);
        const auto equals = line.find('=');
        if (equals == std::string::npos) continue;
        const std::string key = trim(line.substr(0, equals));
        const std::string value = trim(line.substr(equals + 1));
        char* end = nullptr;
        const long number = std::strtol(value.c_str(), &end, 10);
        if (value.empty() || end == nullptr || *end != 0) continue;
        for (const Key& k : keys) {
            if (!same_key(key, k.name) || number < k.low || number > k.high) continue;
            settings.*k.field = std::int32_t(number);
            any = true;
        }
    }
    return any;
}

void big_shoe_start(BigShoeState& state, std::uint32_t player, BigShoePoint caller,
                    std::int32_t forward_x, std::int32_t forward_y, std::uint16_t held,
                    std::uint32_t now) {
    state = BigShoeState{};
    state.phase = BigShoePhase::aiming;
    state.player = player;
    state.caller = caller;
    state.cursor = caller;
    if (forward_x != 0 || forward_y != 0) {
        state.forward_x = forward_x;
        state.forward_y = forward_y;
    }
    state.held = held;
    state.since = now;
    state.moved = now;
}

bool big_shoe_aim(BigShoeState& state, std::uint16_t held, std::uint32_t now,
                  const BigShoeSettings& settings) {
    if (state.phase != BigShoePhase::aiming) return false;
    const std::uint16_t pressed = new_presses(held, state.held);
    state.held = held;
    const std::uint32_t elapsed = std::min<std::uint32_t>(now - state.moved, 200u);
    state.moved = now;
    const int ahead = ((held & pad_up) ? 1 : 0) - ((held & pad_down) ? 1 : 0);
    const int right = ((held & pad_right) ? 1 : 0) - ((held & pad_left) ? 1 : 0);
    if ((ahead != 0 || right != 0) && elapsed != 0) {
        // The right of a heading (fx, fy) is (fy, -fx).
        const double length = std::hypot(double(state.forward_x), double(state.forward_y));
        const double fx = state.forward_x / length;
        const double fy = state.forward_y / length;
        const double dx = ahead * fx + right * fy;
        const double dy = ahead * fy - right * fx;
        const double step = double(settings.cursor_speed) * elapsed / 1000.0 / std::hypot(dx, dy);
        double x = state.cursor.x + dx * step - state.caller.x;
        double y = state.cursor.y + dy * step - state.caller.y;
        const double reach = std::hypot(x, y);
        if (reach > settings.aim_radius) {
            x *= settings.aim_radius / reach;
            y *= settings.aim_radius / reach;
        }
        state.cursor.x = std::clamp(state.caller.x + std::int32_t(std::lround(x)), map_low, map_high);
        state.cursor.y = std::clamp(state.caller.y + std::int32_t(std::lround(y)), map_low, map_high);
    }
    if ((pressed & (pad_cross | pad_square)) != 0 || now - state.since >= std::uint32_t(settings.aim_ms)) {
        state.phase = BigShoePhase::falling;
        state.since = now;
        state.blasted = false;
        return true;
    }
    return false;
}

BigShoeFall big_shoe_fall(BigShoeState& state, std::uint32_t now, const BigShoeSettings& settings) {
    BigShoeFall fall;
    if (state.phase == BigShoePhase::falling) {
        const std::uint32_t elapsed = now - state.since;
        if (elapsed < std::uint32_t(settings.fall_ms)) {
            const double t = double(elapsed) / settings.fall_ms;
            fall.height = std::int32_t(std::lround(settings.drop_height * (1.0 - t)));
            return fall;
        }
        state.phase = BigShoePhase::landed;
        state.since = now;
        state.blasted = true;
        fall.impact = true;
        return fall;
    }
    if (state.phase == BigShoePhase::landed && now - state.since >= std::uint32_t(settings.land_ms)) {
        state.phase = BigShoePhase::idle;
        fall.done = true;
    }
    return fall;
}

std::int32_t big_shoe_escape_margin(const BigShoeSettings& settings, std::int32_t reaction_ms,
                                    std::int32_t speed) {
    if (speed <= 0) return -1;
    const std::int64_t run_ms = (std::int64_t(settings.shoe_radius) * 1000 + speed - 1) / speed;
    return std::int32_t(settings.fall_ms - reaction_ms - run_ms);
}

} // namespace am3d::recomp::detail
