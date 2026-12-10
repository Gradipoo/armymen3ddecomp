// SPDX-License-Identifier: GPL-3.0-or-later
#include "toys.hpp"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <sstream>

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

void ToySpots::note(ToyPoint at, std::uint32_t now, std::uint32_t gap_ms) {
    if (count != 0 && now - last < gap_ms) return;
    points[count % points.size()] = at;
    ++count;
    last = now;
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

}  // namespace am3d::recomp::detail
