// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "fill_vram.hpp"
#include "prompt_words.hpp"

#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace am3d::platform {

// Keyboard and mouse prompts. The game draws its face button glyphs as
// small opaque flat polygons in four pure colours (green triangle, cyan
// cross, red circle, magenta square). While the player uses the keyboard
// or mouse, the host rasterizer draws a key cap with the bound key in
// place of each glyph. Only the host's picture changes. The game never
// sees it, so replays and lockstep stay in step. See
// docs/research/re/keyboard-prompts.md.

enum class PromptGlyph { triangle, cross, circle, square };
constexpr int prompt_glyph_count = 4;

// The glyph a flat polygon colour (GP0 0xBBGGRR) draws, else -1.
int prompt_glyph(std::uint32_t color);

// Up to three characters of the key cap font per glyph, by PromptGlyph.
struct PromptLabels {
    std::array<std::string, prompt_glyph_count> label;
    // By pad bit: select 0, start 3, up 4, right 5, down 6, left 7, L2 8,
    // R2 9, L1 10, R1 11, triangle 12, circle 13, cross 14, square 15.
    std::array<std::string, 16> pad;
    // Up, left, down and right in one label: WASD with the default keys.
    std::string directions;

    // A pad bit's label, or the directions for prompt_directions.
    const std::string& button(int pad_bit) const;
};

// A short upper-case label for an SDL scancode name: "Space" is SPC,
// "Return" ENT, "Left Shift" SHF, "F" F. Never empty.
std::string key_label(std::string_view key_name);

// A label for a mouse button name (left, right, middle, x1, x2).
std::string mouse_label(std::string_view button);

// The labels for the bindings: the first key bound to each button, or
// its mouse button when no key is bound. Bindings are host key name or
// mouse button name to PS1 button name, as in InputSettings.
PromptLabels prompt_labels(const std::vector<std::pair<std::string, std::string>>& keys,
                           const std::vector<std::pair<std::string, std::string>>& mouse_buttons);

// Whether the prompts follow the keyboard and mouse after one poll. A new
// press on the keyboard or mouse switches to it, a new press on the
// controller switches back. Words are active low pad words, 0xffff when
// nothing is held.
bool prompts_follow_keyboard(bool keyboard, std::uint16_t last_keyboard, std::uint16_t keyboard_word,
                             std::uint16_t last_controller, std::uint16_t controller_word);

// One glyph's screen box in VRAM coordinates, inclusive, and the drawing
// area it was drawn in.
struct PromptBox {
    int glyph = 0;
    std::uint32_t color = 0;
    int x0 = 0, y0 = 0, x1 = 0, y1 = 0;
    int left = 0, top = 0, right = 0, bottom = 0;
};

// Adds a polygon's box to the glyph it belongs to, joining boxes of the
// same glyph that touch. Returns false when the polygon is not a glyph
// part: a colour that is no glyph, or a box larger than a glyph.
bool add_prompt_part(std::vector<PromptBox>& boxes, std::uint32_t color, int x0, int y0, int x1, int y1,
                     int left, int top, int right, int bottom);

// Draws one key cap: a dark cap with a border in the glyph colour and the
// label in white, centred on the box and widened to fit the label.
void draw_key_cap(FillVram& vram, const PromptBox& box, const std::string& label);

}  // namespace am3d::platform
