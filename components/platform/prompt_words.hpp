// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace am3d::platform {

// Words of game text that name a button, for keyboard prompts. The
// runtime finds their screen boxes, the host rasterizer draws a key cap
// over each. See docs/research/re/keyboard-prompts.md. The code is in
// this header, so the runtime needs no platform library.

// The four direction buttons as one, for words like "directional".
constexpr int prompt_directions = -1;

// A word in a line of game text that names a button. begin and end are
// byte offsets, end past the last letter.
struct PromptWord {
    std::size_t begin = 0, end = 0;
    int button = 0;  // pad bit, or prompt_directions
};

// The words that name a button: SELECT, START, L1, L2, R1, R2, UP, DOWN,
// LEFT, RIGHT and DIRECTIONAL, in any case, when the next word is BUTTON
// or BUTTONS. The text may hold line breaks.
inline std::vector<PromptWord> find_prompt_words(std::string_view text) {
    static const std::pair<const char*, int> names[] = {
        {"select", 0}, {"start", 3}, {"up", 4},  {"right", 5},  {"down", 6},  {"left", 7},
        {"l2", 8},     {"r2", 9},    {"l1", 10}, {"r1", 11},    {"directional", prompt_directions},
    };
    const auto letter = [](char c) {
        return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9');
    };
    const auto lower = [](std::string_view word) {
        std::string out(word);
        for (char& c : out)
            if (c >= 'A' && c <= 'Z') c = char(c - 'A' + 'a');
        return out;
    };
    // The words, as offsets.
    std::vector<std::pair<std::size_t, std::size_t>> words;
    for (std::size_t i = 0; i < text.size();) {
        if (!letter(text[i])) {
            ++i;
            continue;
        }
        std::size_t end = i;
        while (end < text.size() && letter(text[end])) ++end;
        words.emplace_back(i, end);
        i = end;
    }
    std::vector<PromptWord> found;
    for (std::size_t w = 0; w + 1 < words.size(); ++w) {
        const auto next = lower(text.substr(words[w + 1].first, words[w + 1].second - words[w + 1].first));
        if (next != "button" && next != "buttons") continue;
        const auto word = lower(text.substr(words[w].first, words[w].second - words[w].first));
        for (const auto& [name, bit] : names)
            if (word == name) found.push_back({words[w].first, words[w].second, bit});
    }
    return found;
}

// One letter of a bootcamp briefing. The game keeps each letter apart
// with its own place, in the large font's units, and draws them in no
// text order. width is the letter's advance; a space is 64.
struct BriefingLetter {
    std::uint32_t record = 0;
    char letter = 0;
    int x = 0, y = 0;
    int width = 0;
};

// A button word among the briefing letters, by record.
struct BriefingWord {
    int button = 0;
    std::vector<std::uint32_t> records;
};

// The button words of a briefing. Letters on one y are a line, in x order.
// A gap of at least half a space between one letter's end and the next
// letter is a space.
inline std::vector<BriefingWord> briefing_words(std::vector<BriefingLetter> letters) {
    std::sort(letters.begin(), letters.end(), [](const BriefingLetter& a, const BriefingLetter& b) {
        return a.y != b.y ? a.y < b.y : a.x < b.x;
    });
    std::vector<BriefingWord> words;
    for (std::size_t first = 0; first < letters.size();) {
        std::size_t last = first;
        while (last < letters.size() && letters[last].y == letters[first].y) ++last;
        std::string text;
        std::vector<std::size_t> at;  // the letter of each text byte, or npos
        for (std::size_t i = first; i < last; ++i) {
            if (i > first && letters[i].x - (letters[i - 1].x + letters[i - 1].width) >= 32) {
                text += ' ';
                at.push_back(std::string::npos);
            }
            text += letters[i].letter;
            at.push_back(i);
        }
        for (const auto& word : find_prompt_words(text)) {
            BriefingWord found{word.button, {}};
            for (std::size_t i = word.begin; i < word.end; ++i)
                if (at[i] != std::string::npos) found.records.push_back(letters[at[i]].record);
            words.push_back(std::move(found));
        }
        first = last;
    }
    return words;
}

// A button word's box on screen, inclusive, in GP0 coordinates before the
// drawing offset.
struct PromptWordBox {
    int button = 0;
    int x0 = 0, y0 = 0, x1 = 0, y1 = 0;
};

// The boxes of the button words in one call of the game's small font
// (FUN_8007c4ec). Each character is a cell of advance by line pixels from
// (x, y); a line break starts the next line at x.
inline std::vector<PromptWordBox> small_font_word_boxes(std::string_view text, int x, int y, int advance, int line) {
    std::vector<PromptWordBox> boxes;
    for (const auto& word : find_prompt_words(text)) {
        int column = 0, row = 0;
        for (std::size_t i = 0; i < word.begin; ++i) {
            if (text[i] == '\n') {
                column = 0;
                ++row;
            } else {
                ++column;
            }
        }
        const int x0 = x + column * advance;
        const int y0 = y + row * line;
        boxes.push_back({word.button, x0, y0, x0 + int(word.end - word.begin) * advance - 1, y0 + line - 1});
    }
    return boxes;
}

// Whether a primitive with these vertices, in GP0 coordinates before the
// drawing offset, is part of a box's word. It is when every vertex is in
// the box. Returns the box's index, else -1.
inline int prompt_word_part(const std::vector<PromptWordBox>& boxes, const int* xs, const int* ys, unsigned count) {
    for (std::size_t b = 0; b < boxes.size(); ++b) {
        const auto& box = boxes[b];
        bool inside = count > 0;
        for (unsigned i = 0; i < count && inside; ++i)
            inside = xs[i] >= box.x0 && xs[i] <= box.x1 && ys[i] >= box.y0 && ys[i] <= box.y1;
        if (inside) return int(b);
    }
    return -1;
}

// Whether a GP0 colour is grey or white text, every channel the same.
inline bool prompt_text_color(std::uint32_t color) {
    const std::uint32_t r = color & 0xffu, g = (color >> 8) & 0xffu, b = (color >> 16) & 0xffu;
    return r == g && g == b && r >= 0x40u;
}

}  // namespace am3d::platform
