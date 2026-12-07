// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>
#include <string_view>

namespace am3d::platform {

// Our own 5 by 7 capital font, for the launcher and host screens. It is
// not the game's font. Lowercase letters draw as
// capitals, like the game's menus. Each row is 5 bits, bit 4 on the left.
constexpr int kGlyphWidth = 5;
constexpr int kGlyphHeight = 7;
constexpr int kGlyphAdvance = 6;

// Rows of one glyph, or nullptr when the character has none.
const std::uint8_t* glyph_rows(char c);

// True when every character of text has a glyph.
bool font_covers(std::string_view text);

}  // namespace am3d::launcher
