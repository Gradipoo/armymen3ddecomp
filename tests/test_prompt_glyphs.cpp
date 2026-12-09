// SPDX-License-Identifier: GPL-3.0-or-later
// Disc-free checks of the keyboard and mouse prompts: glyph colours, key
// labels, and the rasterizer drawing a key cap in place of a glyph.
#include "gp0_raster.hpp"
#include "prompt_glyphs.hpp"

#include <cstdint>
#include <cstdio>
#include <vector>

using namespace am3d::platform;

static int failures = 0;

static void check(bool ok, const char* what) {
    if (!ok) {
        std::printf("FAIL %s\n", what);
        ++failures;
    }
}

static std::uint32_t xy(int x, int y) {
    return std::uint32_t(y & 0x7ff) << 16 | std::uint32_t(x & 0x7ff);
}

// An opaque flat quad (GP0 0x28) or a semi-transparent one (0x2a).
static void quad(std::vector<std::uint32_t>& words, unsigned op, std::uint32_t color, int x0, int y0, int x1,
                 int y1) {
    words.push_back(op << 24 | color);
    words.push_back(xy(x0, y0));
    words.push_back(xy(x1, y0));
    words.push_back(xy(x0, y1));
    words.push_back(xy(x1, y1));
}

static std::vector<std::uint32_t> scene() {
    std::vector<std::uint32_t> words = {0xe3000000u, 0xe4000000u | (239u << 10) | 511u, 0xe5000000u};
    // A triangle glyph in two touching parts, as the help panel draws it.
    quad(words, 0x28, 0x00fe00u, 20, 10, 26, 17);
    quad(words, 0x28, 0x00fe00u, 27, 10, 31, 17);
    // A large green quad is no glyph.
    quad(words, 0x28, 0x00fe00u, 100, 100, 160, 160);
    // A semi-transparent red quad is no glyph either.
    quad(words, 0x2a, 0x0000feu, 200, 10, 208, 17);
    return words;
}

int main() {
    // 1. Glyph colours.
    check(prompt_glyph(0x00fe00u) == int(PromptGlyph::triangle), "green is the triangle");
    check(prompt_glyph(0xfefe00u) == int(PromptGlyph::cross), "cyan is the cross");
    check(prompt_glyph(0x0000feu) == int(PromptGlyph::circle), "red is the circle");
    check(prompt_glyph(0xfe00feu) == int(PromptGlyph::square), "magenta is the square");
    check(prompt_glyph(0x808080u) == -1, "grey is no glyph");
    check(prompt_glyph(0xbebe00u) == int(PromptGlyph::cross), "the frontend's dimmer cyan is the cross");
    check(prompt_glyph(0x00be00u) == int(PromptGlyph::triangle), "the frontend's dimmer green is the triangle");
    check(prompt_glyph(0x404000u) == -1, "a dark cyan is no glyph");
    check(prompt_glyph(0xfe8000u) == -1, "two levels is no glyph");
    check(prompt_glyph(0xfefefeu) == -1, "white is no glyph");
    check(prompt_glyph(0x28fe00feu) == int(PromptGlyph::square), "the command byte is ignored");

    // 2. Labels.
    check(key_label("Space") == "SPC", "space");
    check(key_label("F") == "F", "letter");
    check(key_label("Left Shift") == "SHF", "shift");
    check(key_label("F11") == "F11", "function key");
    check(key_label(",") == "KEY", "a key the cap font cannot draw");
    check(mouse_label("left") == "LMB", "left mouse");
    const auto labels = prompt_labels({{"Q", "triangle"}, {"Space", "cross"}, {"F", "circle"}},
                                      {{"left", "cross"}, {"middle", "square"}});
    check(labels.label[0] == "Q" && labels.label[1] == "SPC" && labels.label[2] == "F", "keys first");
    check(labels.label[3] == "MMB", "a mouse button when no key is bound");

    // 3. Without prompts the rasterizer draws the glyph as the game does.
    const auto words = scene();
    const std::uint16_t green = 0x1f << 5;
    FillVram plain;
    rasterize_gp0_stream(plain, words);
    check(plain.pixel(24, 13) == green, "glyph drawn without prompts");

    // 4. With prompts it draws one key cap over both parts.
    PromptLabels caps;
    caps.label = {"Q", "SPC", "F", "E"};
    Gp0RasterContext context;
    context.prompts = &caps;
    FillVram swapped;
    rasterize_gp0_stream(swapped, words, {}, &context);
    int green_inside = 0, white = 0;
    for (int y = 11; y <= 16; ++y)
        for (int x = 21; x <= 30; ++x) {
            if (swapped.pixel(x, y) == green) ++green_inside;
            if (swapped.pixel(x, y) == 0x7fff) ++white;
        }
    check(green_inside == 0, "glyph parts not drawn");
    check(white > 0, "label drawn");
    // The cap is 12 wide and 9 tall, centred on the 12 by 8 box: x 20 to
    // 31, y 9 to 17. Its border is the glyph colour.
    check(swapped.pixel(25, 9) == green && swapped.pixel(20, 13) == green, "border in the glyph colour");
    check(swapped.pixel(20, 9) == 0, "rounded corner left alone");
    check(swapped.pixel(130, 130) == green, "large quad still drawn");
    check(swapped.pixel(204, 13) != 0, "semi-transparent quad still drawn");

    // 5. A wide label widens the cap around the box.
    caps.label = {"SHF", "SPC", "F", "E"};
    FillVram wide;
    rasterize_gp0_stream(wide, words, {}, &context);
    check(wide.pixel(20, 13) != green && wide.pixel(31, 13) != 0, "cap fits the label");

    // 6. The device the prompts follow. Holding a key is not a new press.
    check(prompts_follow_keyboard(false, 0xffff, 0xbfff, 0xffff, 0xffff), "key press switches to keys");
    check(prompts_follow_keyboard(true, 0xbfff, 0xbfff, 0xffff, 0xffff), "held key keeps keys");
    check(!prompts_follow_keyboard(true, 0xbfff, 0xbfff, 0xffff, 0xdfff), "controller press switches back");
    check(!prompts_follow_keyboard(false, 0xffff, 0xffff, 0xdfff, 0xdfff), "held controller keeps it");
    check(prompts_follow_keyboard(true, 0xbfff, 0xffff, 0xffff, 0xffff), "a release changes nothing");

    if (failures == 0) std::printf("prompt_glyphs: ok\n");
    return failures == 0 ? 0 : 1;
}
