// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "runtime.hpp"

#include <cstddef>
#include <cstdint>

namespace am3d::recomp {

// The Online entry in the original 2 Players menu. The original menu code
// draws and runs both screens. See
// docs/research/re/two-player-menu-objects.md for the objects and offsets.
// cancelled: the player left the wait for the other player. The session
// restarts into the menus.
enum class OnlineChoice : std::uint32_t { none = 0, host = 1, join = 2, cancelled = 3 };

// Guest addresses of the installed objects, in RAM the game leaves unused.
inline constexpr std::uint32_t kOnlineMenuBase = 0x8000e000u;
inline constexpr std::uint32_t kTwoPlayersCopy = kOnlineMenuBase;
inline constexpr std::uint32_t kOnlineScreen = kOnlineMenuBase + 0x100u;
// Host game leads here: a copy of the original Choose Map screen.
inline constexpr std::uint32_t kChooseMapCopy = kOnlineMenuBase + 0x200u;

// Writes a copy of the 2 Players screen with an Online row under New
// Game, the Online screen with Host game and Join game, and a copy of
// Choose Map that Host game leads to. Points the
// main menu's 2 players item at the copy. ram is guest RAM from physical
// address 0, at least 2 MB. Returns false and writes nothing when the
// words at the 2 Players screen are not the USA release layout.
bool install_online_menu(std::uint8_t* ram);

// Host functions for the copy and the Online items. Merge them into the
// runtime overrides after install_online_menu succeeds.
const Override* online_menu_overrides(std::size_t* count);

// The row the player confirmed in the Online screen, or none. Host is
// set once the host has picked a map.
OnlineChoice online_menu_choice();
// The map index the host picked in the Choose Map copy, from 0.
std::uint32_t online_menu_map();
void reset_online_menu_choice();

}  // namespace am3d::recomp
