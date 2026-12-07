// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace am3d::exe {

constexpr std::uint32_t kCaptureModeWord = 0x8009f820u;
constexpr std::uint32_t kCaptureEventWord = 0x8009f860u;
constexpr std::uint32_t kPlayerWinsScreenWord = 0x800a0200u;

// FUN_8004232c stores 4 at 0x8009f860 when object+0x1cc is 0, else 5.
std::uint32_t capture_event_80042718(std::uint32_t carry_slot);

// Own-flag AABB from FUN_8004232c. Cell x uses (flag_x-1)<<10. Cell y
// uses 0x3ffff-(flag_y+1)<<10. The window is 0x800 on each axis. Signed
// slt, exclusive bounds. See docs/research/re/call-8004232c.md.
bool flag_return_hit_800426b4(std::int32_t actor_x, std::int32_t actor_y,
                              std::int32_t flag_x, std::int32_t flag_y);

// FUN_80023c18 edge on 0x8009f860: 4 becomes screen 5 (Player 1 Wins),
// 5 becomes screen 6 (Player 2 Wins). Other events return 0.
std::uint32_t player_wins_screen_80024190(std::uint32_t capture_event);

}  // namespace am3d::exe
