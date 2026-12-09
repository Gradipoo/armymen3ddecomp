// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>
#include <string>

namespace am3d::recomp::detail {

// The Big Shoe mod, see docs/mods/big-shoe.md and
// docs/research/re/big-shoe-host.md. A player who picks up a radio aims
// a giant shoe with the D-pad, inside a ring around them, and drops it
// with X or Square. Its shadow appears at once and the shoe lands
// fall_ms later with an explosives blast. The runtime moves the game's
// own objects; this file holds the rules, which read only guest state,
// so both peers of an online match agree.

// Numbers from DATA\BIGSHOE.INI. World units are 1024 to a map cell.
// Times are milliseconds of the game's clock.
struct BigShoeSettings {
    std::int32_t aim_radius = 6144;  // how far from the caller the shoe can be aimed
    std::int32_t shoe_radius = 2000; // blast reach; full damage within half of it
    std::int32_t shoe_damage = 200;  // at the centre; a sarge has 110
    std::int32_t fall_ms = 2000;     // shadow to impact
    std::int32_t drop_height = 5000; // where the shoe starts above the ground
    std::int32_t aim_ms = 12000;     // aiming ends with a drop at the cursor after this
    std::int32_t cursor_speed = 4096; // cursor movement a second while the D-pad is held
    std::int32_t land_ms = 1500;     // the shoe stays on the ground this long
};

// Reads "Key = Value" lines. ';' starts a comment. Unknown keys and bad
// values are skipped. Returns false when no line set a value.
bool parse_big_shoe_settings(const std::string& text, BigShoeSettings& settings);

// Pad record bits, as the game's record at 0x800dd748 holds them.
constexpr std::uint16_t pad_up = 0x0010u;
constexpr std::uint16_t pad_right = 0x0020u;
constexpr std::uint16_t pad_down = 0x0040u;
constexpr std::uint16_t pad_left = 0x0080u;
constexpr std::uint16_t pad_cross = 0x4000u;
constexpr std::uint16_t pad_square = 0x8000u;

struct BigShoePoint {
    std::int32_t x = 0;
    std::int32_t y = 0;
};

enum class BigShoePhase { idle, aiming, falling, landed };

struct BigShoeState {
    BigShoePhase phase = BigShoePhase::idle;
    std::uint32_t player = 0;    // the caller's pad record
    BigShoePoint caller;         // where the caller stands, frozen while aiming
    BigShoePoint cursor;         // aim, and then the target
    std::int32_t forward_x = 0;  // the caller's heading, 4096 to one
    std::int32_t forward_y = 4096;
    std::uint32_t since = 0;     // clock when this phase began
    std::uint32_t moved = 0;     // clock at the last cursor update
    std::uint16_t held = 0;      // buttons at the last update
    bool blasted = false;
};

// Starts aiming for this player. Buttons already held do not drop.
void big_shoe_start(BigShoeState& state, std::uint32_t player, BigShoePoint caller,
                    std::int32_t forward_x, std::int32_t forward_y, std::uint16_t held,
                    std::uint32_t now);

// One update of the aiming player's pad. Up moves the cursor along the
// caller's heading and Right to the caller's right, cursor_speed for each
// second of the clock since the last update (at most 200 ms, so a stall
// does not jump). The game copies a pad more than once an update, so a
// step per call would not give a steady speed. The cursor stays
// inside aim_radius of the caller and inside the map. A new press of X
// or Square, or aim_ms, starts the fall. Returns true when it did.
bool big_shoe_aim(BigShoeState& state, std::uint16_t held, std::uint32_t now,
                  const BigShoeSettings& settings);

// What the falling shoe does at this clock.
struct BigShoeFall {
    std::int32_t height = 0; // shoe above the ground
    bool impact = false;     // the blast goes off now
    bool done = false;       // the shoe has stayed land_ms; park it all
};

// Advances a falling or landed shoe. The shoe drops at a steady speed
// from drop_height to the ground in fall_ms. A split-screen camera looks
// down from about a sarge's height, so a shoe that fell as under gravity
// would stay out of view until the last frames.
BigShoeFall big_shoe_fall(BigShoeState& state, std::uint32_t now, const BigShoeSettings& settings);

// The time a unit at the centre that starts moving reaction_ms after the
// shadow has left when the shoe lands, or a negative value when it is
// still inside. speed is in world units a second.
std::int32_t big_shoe_escape_margin(const BigShoeSettings& settings, std::int32_t reaction_ms,
                                    std::int32_t speed);

} // namespace am3d::recomp::detail
