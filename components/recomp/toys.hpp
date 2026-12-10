// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <array>
#include <cstdint>
#include <map>
#include <string>

namespace am3d::recomp::detail {

// The rules of the toy mods, see docs/mods/toy-kit.md. The runtime
// (components/recomp/toys_guest.cpp) moves the game's objects; these
// functions read only guest state and the toy's settings, so both peers
// of an online match and a replay do the same.

// "Key = Value" lines from a pack's settings, keys in any case. ';'
// starts a comment. A value that is not a whole number is skipped.
struct ToySettings {
    std::map<std::string, std::int32_t> values;
    std::int32_t get(const std::string& key, std::int32_t fallback) const;
};
ToySettings parse_toy_settings(const std::string& text);

// A small generator every peer seeds the same way.
struct ToyRandom {
    std::uint32_t state = 0x2545f491u;
    std::uint32_t next();
    // lo to hi, both included.
    std::int32_t range(std::int32_t lo, std::int32_t hi);
};

struct ToyPoint {
    std::int32_t x = 0;
    std::int32_t y = 0;
};

// Places the sarges stood. A toy that needs a spot on open ground picks
// one, since a sarge reached it.
struct ToySpots {
    std::array<ToyPoint, 256> points{};
    std::uint32_t count = 0;  // all noted, the newest 256 are kept
    std::uint32_t last = 0;   // clock of the last note
    // Keeps a sarge's place when at least gap_ms passed since the last.
    void note(ToyPoint at, std::uint32_t now, std::uint32_t gap_ms = 500);
    bool empty() const { return count == 0; }
    ToyPoint pick(ToyRandom& random) const;
};

// Slipper Stampede: once the match has run start_ms, slippers and shoes
// stomp near the players. A shadow grows where a foot will land, the
// foot falls, blasts, rests and lifts away. Stomps come more often as
// time goes on.
struct StampedeSettings {
    std::int32_t start_ms = 180000;   // match time before the first stomp
    std::int32_t first_gap_ms = 6000; // between stomps at the start
    std::int32_t last_gap_ms = 1500;  // the shortest gap
    std::int32_t ramp_ms = 120000;    // how long the gap takes to shrink
    std::int32_t warn_ms = 1600;      // shadow before the fall
    std::int32_t fall_ms = 350;
    std::int32_t rest_ms = 700;
    std::int32_t rise_ms = 600;
    std::int32_t drop_height = 6000;
    std::int32_t near = 2500;         // how far from a sarge a foot lands
    std::int32_t radius = 1400;       // blast reach
    std::int32_t damage = 150;
};
StampedeSettings stampede_settings(const ToySettings& settings);

enum class StompPhase { idle, warning, falling, resting, rising };

struct Stomp {
    StompPhase phase = StompPhase::idle;
    ToyPoint at;
    std::int32_t heading = 0;  // 0 to 4095
    std::uint32_t kind = 0;    // which foot model
    std::uint32_t since = 0;
};

struct StampedeState {
    std::uint32_t begun = 0;       // clock when the match was first seen
    std::uint32_t next = 0;        // clock of the next stomp, 0 before the first
    std::array<Stomp, 3> stomps{};
};

// What one update did to one stomp.
struct StompChange {
    bool began = false;   // shadow placed at at
    bool fell = false;    // the foot starts its fall
    bool blast = false;   // the foot hit the ground
    bool gone = false;    // foot and shadow are put away
    std::int32_t height = 0;    // foot above the ground while it moves
    std::int32_t shadow = 0;    // 0 to 4096, how grown the shadow is
};

// Runs the stampede to now. targets are the sarges' places. Fills one
// change a stomp.
void stampede_update(StampedeState& state, const StampedeSettings& settings, std::uint32_t now,
                     const ToyPoint* targets, int target_count, ToyRandom& random,
                     std::array<StompChange, 3>& changes);

}  // namespace am3d::recomp::detail
