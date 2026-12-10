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

// Pad record bits, as the game's record at 0x800dd748 holds them.
constexpr std::uint16_t toy_pad_up = 0x0010u;
constexpr std::uint16_t toy_pad_right = 0x0020u;
constexpr std::uint16_t toy_pad_down = 0x0040u;
constexpr std::uint16_t toy_pad_left = 0x0080u;
constexpr std::uint16_t toy_pad_triangle = 0x1000u;
constexpr std::uint16_t toy_pad_circle = 0x2000u;
constexpr std::uint16_t toy_pad_cross = 0x4000u;
constexpr std::uint16_t toy_pad_square = 0x8000u;

// The sine of an angle, 4096 to the circle, 4096 to one.
std::int32_t toy_sine(std::int32_t angle);
std::int32_t toy_cosine(std::int32_t angle);

// Bowling Ball: a bowling pin turns up where a sarge has been. The sarge
// who reaches it stands and aims with Left and Right, and lets go with X
// or Square. A giant ball rolls out along the aim, over the ground,
// knocking over everyone it passes, until it has gone its range, hits a
// steep rise or leaves the map.
struct BowlingSettings {
    std::int32_t first_pin_ms = 40000;  // match time before the first pin
    std::int32_t pin_gap_ms = 45000;    // after a roll, before the next pin
    std::int32_t pickup = 450;          // how near a sarge takes the pin
    std::int32_t aim_ms = 8000;         // the ball goes by itself after this
    std::int32_t turn_speed = 1400;     // aim turn a second, 4096 to the circle
    std::int32_t speed = 5200;          // ball travel a second
    std::int32_t range = 40000;
    std::int32_t climb = 450;           // a rise this steep in one step stops it
    std::int32_t start = 900;           // the ball starts this far ahead
    std::int32_t hit_every_ms = 250;
    std::int32_t radius = 900;          // reach of each hit
    std::int32_t damage = 45;           // each hit, at the centre
    std::int32_t rest_ms = 1200;        // the stopped ball stays this long
    std::int32_t ball_size = 650;       // the model's radius: it rides this high
};
BowlingSettings bowling_settings(const ToySettings& settings);

enum class BowlingPhase { waiting, pin, aiming, rolling, resting };

struct BowlingState {
    BowlingPhase phase = BowlingPhase::waiting;
    std::uint32_t begun = 0;  // clock when the match was first seen
    std::uint32_t since = 0;  // clock when this phase began
    std::uint32_t last = 0;   // clock of the last update
    std::uint32_t next_hit = 0;
    ToyPoint pin;
    std::uint32_t player = 0;
    std::int32_t heading = 0;  // 4096 to the circle; 0 is +y, 1024 is +x
    std::uint16_t held = 0;
    bool armed = false;        // the release buttons were up since aiming began
    ToyPoint ball;
    std::int32_t travelled = 0;
    std::int32_t spin = 0;     // the ball's roll, 4096 to the circle
};

struct BowlingChange {
    bool pin_shown = false;   // the pin appears at state.pin
    bool aim_began = false;   // state.player aims; the pin goes
    bool aimed = false;       // the heading changed
    bool released = false;    // the ball starts at state.ball
    bool rolled = false;      // the ball moved to state.ball
    bool hit = false;         // knock over everyone near the ball
    bool done = false;        // the ball goes away
};

// One sarge as the bowling rules see it.
struct BowlingSarge {
    bool present = false;
    ToyPoint at;
    std::int32_t heading = 0;
    std::uint16_t held = 0;
};

void bowling_update(BowlingState& state, const BowlingSettings& settings, std::uint32_t now,
                    const BowlingSarge* sarges, int sarge_count, ToySpots& spots, ToyRandom& random,
                    BowlingChange& change);
// The ground rose too steeply, or the ball left the map: it stops.
void bowling_stop(BowlingState& state, std::uint32_t now, BowlingChange& change);

// Lava: glowing patches open where sarges have walked, away from where
// they stand now, and keep growing all match. Anyone in a patch is
// burned a little every BurnEveryMs, more near its middle.
constexpr int lava_sizes = 6;
constexpr int lava_patches = 8;

struct LavaSettings {
    std::int32_t first_ms = 30000;     // match time before the first patch
    std::int32_t gap_ms = 25000;       // between new patches
    std::int32_t grow_ms = 12000;      // between sizes of one patch
    std::int32_t most = 6;             // patches at once, up to 8
    std::int32_t keep_away = 2500;     // a new patch opens this far from every sarge
    std::int32_t burn_every_ms = 500;
    std::int32_t damage = 10;          // each burn at a patch's middle
    std::array<std::int32_t, lava_sizes> radius{600, 1000, 1500, 2000, 2600, 3200};
};
LavaSettings lava_settings(const ToySettings& settings);

struct LavaPatch {
    bool open = false;
    ToyPoint at;
    int size = 0;           // 0 to lava_sizes - 1
    std::uint32_t grew = 0; // clock of the last growth
};

struct LavaState {
    std::uint32_t begun = 0;
    std::uint32_t next_patch = 0;
    std::uint32_t next_burn = 0;
    std::array<LavaPatch, lava_patches> patches{};
};

struct LavaChange {
    std::array<bool, lava_patches> opened{};
    std::array<bool, lava_patches> grew{};
    bool burn = false;  // burn every open patch now
};

void lava_update(LavaState& state, const LavaSettings& settings, std::uint32_t now, const ToyPoint* sarges,
                 int sarge_count, const ToySpots& spots, ToyRandom& random, LavaChange& change);

}  // namespace am3d::recomp::detail
