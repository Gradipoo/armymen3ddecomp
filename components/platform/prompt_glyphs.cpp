// SPDX-License-Identifier: GPL-3.0-or-later
#include "prompt_glyphs.hpp"

#include <algorithm>
#include <cctype>

namespace am3d::platform {
namespace {

// Flat polygon colours of the four glyphs, from a GP0 log of the unit
// placement help panel (keyboard-prompts.md).
// The colour pattern of each glyph, blue green red, one bit a channel.
// In game the lit channels are 0xfe; the frontend menus draw the same
// glyphs at 0xbe.
constexpr std::array<unsigned, prompt_glyph_count> glyph_channels = {
    0b010u,  // triangle, green
    0b110u,  // cross, cyan
    0b001u,  // circle, red
    0b101u,  // square, magenta
};
// The dimmest lit channel still taken for a glyph.
constexpr std::uint32_t dimmest_glyph = 0x80u;

// The largest polygon that can be part of a glyph. The help panel's
// glyphs are about 12 by 8 pixels.
constexpr int largest_part = 24;
// Pad bit names, as in InputSettings.
constexpr std::array<const char*, 16> pad_names = {
    "select", "l3", "r3", "start", "up", "right", "down", "left",
    "l2", "r2", "l1", "r1", "triangle", "circle", "cross", "square",
};
// Parts of one glyph closer than this join.
constexpr int join_gap = 2;

// A 3 by 5 pixel font for key cap labels. Each row is three bits, the
// left pixel in bit 2.
struct CapGlyph {
    char c;
    std::array<std::uint8_t, 5> rows;
};
constexpr CapGlyph cap_font[] = {
    {'A', {2, 5, 7, 5, 5}}, {'B', {6, 5, 6, 5, 6}}, {'C', {3, 4, 4, 4, 3}}, {'D', {6, 5, 5, 5, 6}},
    {'E', {7, 4, 6, 4, 7}}, {'F', {7, 4, 6, 4, 4}}, {'G', {3, 4, 5, 5, 3}}, {'H', {5, 5, 7, 5, 5}},
    {'I', {7, 2, 2, 2, 7}}, {'J', {1, 1, 1, 5, 2}}, {'K', {5, 5, 6, 5, 5}}, {'L', {4, 4, 4, 4, 7}},
    {'M', {5, 7, 7, 5, 5}}, {'N', {6, 5, 5, 5, 5}}, {'O', {2, 5, 5, 5, 2}}, {'P', {6, 5, 6, 4, 4}},
    {'Q', {2, 5, 5, 6, 3}}, {'R', {6, 5, 6, 5, 5}}, {'S', {3, 4, 2, 1, 6}}, {'T', {7, 2, 2, 2, 2}},
    {'U', {5, 5, 5, 5, 7}}, {'V', {5, 5, 5, 5, 2}}, {'W', {5, 5, 7, 7, 5}}, {'X', {5, 5, 2, 5, 5}},
    {'Y', {5, 5, 2, 2, 2}}, {'Z', {7, 1, 2, 4, 7}}, {'0', {7, 5, 5, 5, 7}}, {'1', {2, 6, 2, 2, 7}},
    {'2', {6, 1, 2, 4, 7}}, {'3', {6, 1, 2, 1, 6}}, {'4', {5, 5, 7, 1, 1}}, {'5', {7, 4, 6, 1, 6}},
    {'6', {3, 4, 7, 5, 7}}, {'7', {7, 1, 2, 2, 2}}, {'8', {7, 5, 7, 5, 7}}, {'9', {7, 5, 7, 1, 6}},
};

const CapGlyph* cap_glyph(char c) {
    for (const auto& glyph : cap_font)
        if (glyph.c == c) return &glyph;
    return nullptr;
}

std::string lower(std::string_view text) {
    std::string out(text);
    for (auto& c : out) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return out;
}

std::uint16_t rgb555(std::uint32_t color) {
    return static_cast<std::uint16_t>(((color & 0xffu) >> 3) | (((color >> 8) & 0xffu) >> 3) << 5 |
                                      (((color >> 16) & 0xffu) >> 3) << 10);
}

}  // namespace

int prompt_glyph(std::uint32_t color) {
    // Every channel is 0 or one shared level, bright enough.
    std::uint32_t level = 0;
    unsigned channels = 0;
    for (int i = 0; i < 3; ++i) {
        const std::uint32_t value = (color >> (8 * i)) & 0xffu;
        if (value == 0) continue;
        if (level != 0 && value != level) return -1;
        level = value;
        channels |= 1u << i;
    }
    if (level < dimmest_glyph) return -1;
    for (int i = 0; i < prompt_glyph_count; ++i)
        if (glyph_channels[i] == channels) return i;
    return -1;
}

std::string key_label(std::string_view key_name) {
    static const std::pair<const char*, const char*> names[] = {
        {"space", "SPC"},     {"return", "ENT"},     {"enter", "ENT"},       {"tab", "TAB"},
        {"backspace", "BSP"}, {"escape", "ESC"},     {"left shift", "SHF"},  {"right shift", "SHF"},
        {"left ctrl", "CTL"}, {"right ctrl", "CTL"}, {"left alt", "ALT"},    {"right alt", "ALT"},
        {"capslock", "CAP"},  {"up", "UP"},          {"down", "DN"},         {"left", "LT"},
        {"right", "RT"},      {"delete", "DEL"},     {"insert", "INS"},      {"home", "HOM"},
        {"end", "END"},       {"pageup", "PGU"},     {"pagedown", "PGD"},
    };
    const auto name = lower(key_name);
    for (const auto& [full, label] : names)
        if (name == full) return label;
    std::string out;
    for (const char c : name) {
        const char upper = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
        if (cap_glyph(upper) && out.size() < 3) out += upper;
    }
    return out.empty() ? "KEY" : out;
}

std::string mouse_label(std::string_view button) {
    const auto name = lower(button);
    if (name == "left") return "LMB";
    if (name == "right") return "RMB";
    if (name == "middle") return "MMB";
    if (name == "x1") return "MB4";
    if (name == "x2") return "MB5";
    return "M";
}

const std::string& PromptLabels::button(int pad_bit) const {
    static const std::string none;
    if (pad_bit == prompt_directions) return directions;
    if (pad_bit < 0 || pad_bit >= int(pad.size())) return none;
    return pad[std::size_t(pad_bit)];
}

PromptLabels prompt_labels(const std::vector<std::pair<std::string, std::string>>& keys,
                           const std::vector<std::pair<std::string, std::string>>& mouse_buttons) {
    PromptLabels labels;
    for (std::size_t bit = 0; bit < pad_names.size(); ++bit) {
        for (const auto& [key, button] : keys) {
            if (lower(button) == pad_names[bit]) {
                labels.pad[bit] = key_label(key);
                break;
            }
        }
        if (!labels.pad[bit].empty()) continue;
        for (const auto& [mouse, button] : mouse_buttons) {
            if (lower(button) == pad_names[bit]) {
                labels.pad[bit] = mouse_label(mouse);
                break;
            }
        }
    }
    static const int glyph_bits[prompt_glyph_count] = {12, 14, 13, 15};
    for (int i = 0; i < prompt_glyph_count; ++i) labels.label[i] = labels.pad[std::size_t(glyph_bits[i])];
    // Up, left, down, right: one letter keys join, as WASD.
    static const int direction_bits[] = {4, 7, 6, 5};
    for (const int bit : direction_bits) {
        if (labels.pad[std::size_t(bit)].size() != 1) {
            labels.directions = "DIR";
            break;
        }
        labels.directions += labels.pad[std::size_t(bit)];
    }
    return labels;
}

bool prompts_follow_keyboard(bool keyboard, std::uint16_t last_keyboard, std::uint16_t keyboard_word,
                             std::uint16_t last_controller, std::uint16_t controller_word) {
    const auto pressed = [](std::uint16_t before, std::uint16_t now) { return (before & ~now) != 0; };
    if (pressed(last_controller, controller_word)) return false;
    if (pressed(last_keyboard, keyboard_word)) return true;
    return keyboard;
}

bool add_prompt_part(std::vector<PromptBox>& boxes, std::uint32_t color, int x0, int y0, int x1, int y1,
                     int left, int top, int right, int bottom) {
    const int glyph = prompt_glyph(color);
    if (glyph < 0 || x1 - x0 > largest_part || y1 - y0 > largest_part) return false;
    PromptBox part{glyph, color & 0xffffffu, x0, y0, x1, y1, left, top, right, bottom};
    const auto touches = [&](const PromptBox& box) {
        return box.glyph == part.glyph && box.x0 <= part.x1 + join_gap && part.x0 <= box.x1 + join_gap &&
               box.y0 <= part.y1 + join_gap && part.y0 <= box.y1 + join_gap;
    };
    for (auto it = std::find_if(boxes.begin(), boxes.end(), touches); it != boxes.end();
         it = std::find_if(boxes.begin(), boxes.end(), touches)) {
        part.x0 = std::min(part.x0, it->x0);
        part.y0 = std::min(part.y0, it->y0);
        part.x1 = std::max(part.x1, it->x1);
        part.y1 = std::max(part.y1, it->y1);
        boxes.erase(it);
    }
    boxes.push_back(part);
    return true;
}

void draw_key_cap(FillVram& vram, const PromptBox& box, const std::string& label) {
    // Each label character is 3 pixels wide with a 1 pixel gap. The cap
    // keeps a 1 pixel border and 1 pixel of padding around the label.
    const int label_width = label.empty() ? 0 : int(label.size()) * 4 - 1;
    const int width = std::max(box.x1 - box.x0 + 1, label_width + 4);
    const int height = std::max(box.y1 - box.y0 + 1, 9);
    const int x0 = (box.x0 + box.x1 + 1 - width) / 2;
    const int y0 = (box.y0 + box.y1 + 1 - height) / 2;
    const std::uint16_t border = rgb555(box.color);
    const std::uint16_t fill = 0x0421u;
    const std::uint16_t ink = 0x7fffu;
    const auto put = [&](int x, int y, std::uint16_t pixel) {
        if (x < box.left || x > box.right || y < box.top || y > box.bottom) return;
        vram.write_pixel(unsigned(x) & (FillVram::width - 1), unsigned(y) & (FillVram::height - 1), pixel);
    };
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            const bool edge = x == 0 || y == 0 || x == width - 1 || y == height - 1;
            // Rounded corners: leave the four corner pixels alone.
            if ((x == 0 || x == width - 1) && (y == 0 || y == height - 1)) continue;
            put(x0 + x, y0 + y, edge ? border : fill);
        }
    }
    const int text_x = x0 + (width - label_width) / 2;
    const int text_y = y0 + (height - 5) / 2;
    for (std::size_t i = 0; i < label.size(); ++i) {
        const CapGlyph* glyph = cap_glyph(label[i]);
        if (!glyph) continue;
        for (int row = 0; row < 5; ++row)
            for (int col = 0; col < 3; ++col)
                if (glyph->rows[row] & (4 >> col)) put(text_x + int(i) * 4 + col, text_y + row, ink);
    }
}

}  // namespace am3d::platform
