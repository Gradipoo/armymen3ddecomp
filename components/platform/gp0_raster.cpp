// SPDX-License-Identifier: GPL-3.0-or-later
#include "gp0_raster.hpp"
#include "gp0_commands.hpp"
#include "prompt_glyphs.hpp"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <utility>

namespace am3d::platform {
namespace {

// https://psx-spx.consoledev.net/graphicsprocessingunitgpu/
using Word = std::uint32_t;
using Pixel = std::uint16_t;
constexpr unsigned x_mask = FillVram::width - 1;
constexpr unsigned y_mask = FillVram::height - 1;

int coordinate(Word word) {
    const int value = int(word & 0x7ffu);
    return value < 1024 ? value : value - 2048;
}

struct Color {
    int r, g, b;
};

Color color(Word word) {
    return {int(word & 255u), int((word >> 8u) & 255u), int((word >> 16u) & 255u)};
}

struct Vertex {
    int x, y;
    Color color;
    int u = 0, v = 0;
};

constexpr std::int64_t attribute_scale = 1 << 12;

struct AttributePlane {
    std::int64_t origin = 0, step_x = 0, step_y = 0;

    int sample(int x, int y) const {
        return int((origin + x * step_x + y * step_y) / attribute_scale);
    }
};

int edge(const Vertex& a, const Vertex& b, int x, int y) {
    return (b.x - a.x) * (y - a.y) - (b.y - a.y) * (x - a.x);
}

bool top_left(const Vertex& a, const Vertex& b) {
    return a.y > b.y || (a.y == b.y && a.x < b.x);
}

int mix_channel(int background, int foreground, unsigned mode) {
    switch (mode) {
    case 0: return background / 2 + foreground / 2;
    case 1: return std::min(31, background + foreground);
    case 2: return std::max(0, background - foreground);
    default: return std::min(31, background + foreground / 4);
    }
}

int transfer_size(Word encoded, unsigned mask) {
    return int(((encoded - 1) & mask) + 1);
}

struct Raster {
    FillVram& vram;
    int left = 0, top = 0, right = 0, bottom = 0;
    int offset_x = 0, offset_y = 0;
    Word page = 0, texture_window = 0, mask = 0;
    std::uint16_t* coverage = nullptr;
    std::uint16_t command = 0;  // id written to coverage, never 0
    // Key cap prompts: glyph parts are collected here instead of drawn.
    const PromptLabels* prompts = nullptr;
    std::vector<PromptBox> prompt_boxes;
    // Button words: the boxes, and for each one drawn its cap.
    std::vector<PromptWordBox> words;
    std::vector<std::pair<int, PromptBox>> word_caps;

    void next_command() {
        if (++command == 0) command = 1;
    }

    void reset() {
        left = top = right = bottom = offset_x = offset_y = 0;
        page = texture_window = mask = 0;
    }

    Vertex vertex(Word xy, Word rgb) const {
        return {coordinate(xy) + offset_x, coordinate(xy >> 16) + offset_y, color(rgb)};
    }

    void environment(unsigned op, Word word) {
        switch (op) {
        case 0xe1: page = word & 0x3fffu; break;
        case 0xe2: texture_window = word & 0xfffffu; break;
        case 0xe3: left = word & x_mask; top = (word >> 10) & y_mask; break;
        case 0xe4: right = word & x_mask; bottom = (word >> 10) & y_mask; break;
        case 0xe5: offset_x = coordinate(word); offset_y = coordinate(word >> 11); break;
        case 0xe6: mask = word & 3; break;
        }
    }

    Pixel read(unsigned x, unsigned y) const {
        return vram.pixel(x & x_mask, y & y_mask);
    }

    void store(unsigned x, unsigned y, Pixel pixel) {
        if ((mask & 2u) != 0 && (read(x, y) & 0x8000u) != 0) return;
        if ((mask & 1u) != 0) pixel |= 0x8000u;
        vram.write_pixel(x & x_mask, y & y_mask, pixel);
        if (coverage) coverage[(y & y_mask) * FillVram::width + (x & x_mask)] = command;
    }

    Pixel texel(unsigned u, unsigned v, Word clut) const {
        const unsigned mx = (texture_window & 31u) * 8;
        const unsigned my = ((texture_window >> 5) & 31u) * 8;
        u = ((u & 255u) & ~mx) | (((texture_window >> 10) & 31u) * 8 & mx);
        v = ((v & 255u) & ~my) | (((texture_window >> 15) & 31u) * 8 & my);
        const unsigned x = (page & 15u) * 64;
        const unsigned y = ((page >> 4) & 1u) * 256;
        const unsigned depth = (page >> 7) & 3u;
        if (depth >= 2) return read(x + u, y + v);
        const unsigned texels_per_word = depth == 0 ? 4 : 2;
        const unsigned bits = 16 / texels_per_word;
        const unsigned index = (read(x + u / texels_per_word, y + v) >>
                                ((u % texels_per_word) * bits)) & ((1u << bits) - 1);
        return read((clut & 63u) * 16 + index, (clut >> 6) & y_mask);
    }

    void shade(int x, int y, Color rgb, int u, int v, Word clut, unsigned op, bool dither) {
        constexpr int dither_matrix[4][4] = {
            {-4, 0, -3, 1}, {2, -2, 3, -1}, {-3, 1, -4, 0}, {3, -1, 2, -2},
        };
        const bool textured = (op >> 5) != 2 && (op & 4) != 0;
        const bool raw = textured && (op & 1) != 0;
        const Pixel source = textured ? texel(unsigned(u), unsigned(v), clut) : 0;
        if (textured && source == 0) return;
        const unsigned source_mask = source & 0x8000u;
        if (textured && !raw) {
            rgb.r = rgb.r * (source & 31) / 16;
            rgb.g = rgb.g * ((source >> 5) & 31) / 16;
            rgb.b = rgb.b * ((source >> 10) & 31) / 16;
        }
        const int bias = dither ? dither_matrix[y & 3][x & 3] : 0;
        const auto quantize = [bias](int value) { return std::clamp(value + bias, 0, 255) / 8; };
        const bool blend = (op & 2) != 0 && (!textured || source_mask != 0);
        int r = raw ? source & 31 : quantize(rgb.r);
        int g = raw ? (source >> 5) & 31 : quantize(rgb.g);
        int b = raw ? (source >> 10) & 31 : quantize(rgb.b);
        if (blend) {
            const Pixel background = read(x, y);
            const unsigned mode = (page >> 5) & 3u;
            r = mix_channel(background & 31, r, mode);
            g = mix_channel((background >> 5) & 31, g, mode);
            b = mix_channel((background >> 10) & 31, b, mode);
        }
        store(x, y, Pixel(source_mask | r | (g << 5) | (b << 10)));
    }

    void triangle(Vertex a, Vertex b, Vertex c, Word clut, unsigned op) {
        int area = edge(a, b, c.x, c.y);
        if (area == 0) return;
        // Interpolation starts at the leftmost packet vertex. Ties prefer the
        // second vertex, then the first, even if coverage reverses the winding.
        const Vertex anchor = b.x <= a.x && b.x <= c.x ? b : (a.x <= c.x ? a : c);
        if (area < 0) {
            std::swap(b, c);
            area = -area;
        }
        const int x0 = std::min({a.x, b.x, c.x});
        const int x1 = std::max({a.x, b.x, c.x});
        const int y0 = std::min({a.y, b.y, c.y});
        const int y1 = std::max({a.y, b.y, c.y});
        if (x1 - x0 >= 1024 || y1 - y0 >= 512) return;
        const bool textured = (op & 4) != 0;
        const bool gouraud = (op & 16) != 0;
        const bool dither = (page & 0x200u) != 0 && (gouraud || (textured && (op & 1) == 0));
        const int ab = top_left(a, b) ? 0 : 1;
        const int bc = top_left(b, c) ? 0 : 1;
        const int ca = top_left(c, a) ? 0 : 1;
        const auto plane = [&](int first, int second, int third, int start) {
            const int from_b = second - first;
            const int from_c = third - first;
            const int dx = from_b * (c.y - a.y) - from_c * (b.y - a.y);
            const int dy = from_c * (b.x - a.x) - from_b * (c.x - a.x);
            return AttributePlane{start * attribute_scale + attribute_scale / 2,
                                  dx * attribute_scale / area, dy * attribute_scale / area};
        };
        AttributePlane red, green, blue, u, v;
        if (gouraud) {
            red = plane(a.color.r, b.color.r, c.color.r, anchor.color.r);
            green = plane(a.color.g, b.color.g, c.color.g, anchor.color.g);
            blue = plane(a.color.b, b.color.b, c.color.b, anchor.color.b);
        }
        if (textured) {
            u = plane(a.u, b.u, c.u, anchor.u);
            v = plane(a.v, b.v, c.v, anchor.v);
        }
        for (int y = std::max(top, y0); y <= std::min(bottom, y1); ++y) {
            for (int x = std::max(left, x0); x <= std::min(right, x1); ++x) {
                const int wa = edge(b, c, x, y);
                const int wb = edge(c, a, x, y);
                const int wc = edge(a, b, x, y);
                if (wa < bc || wb < ca || wc < ab) continue;
                const int dx = x - anchor.x;
                const int dy = y - anchor.y;
                Color rgb = a.color;
                if (gouraud) {
                    rgb = {red.sample(dx, dy), green.sample(dx, dy), blue.sample(dx, dy)};
                }
                shade(x, y, rgb, u.sample(dx, dy), v.sample(dx, dy), clut, op, dither);
            }
        }
    }

    void polygon(const Word* words, unsigned op) {
        const bool gouraud = (op & 16) != 0;
        const bool textured = (op & 4) != 0;
        const unsigned count = (op & 8) != 0 ? 4 : 3;
        std::array<Vertex, 4> vertices{};
        const Word flat = words[0];
        Word clut = 0;
        for (unsigned index = 0; index < count; ++index) {
            const Word rgb = index == 0 || gouraud ? *words++ : flat;
            Vertex point = vertex(*words++, rgb);
            if (textured) {
                const Word uv = *words++;
                point.u = uv & 255u;
                point.v = (uv >> 8) & 255u;
                if (index == 0) clut = uv >> 16;
                if (index == 1) page = (page & ~0x9ffu) | ((uv >> 16) & 0x9ffu);
            }
            vertices[index] = point;
        }
        if (prompts && !textured && !gouraud && (op & 2) == 0 && prompt_part(vertices.data(), count, flat)) return;
        if (!textured && !gouraud && word_part(vertices.data(), count, flat)) return;
        triangle(vertices[0], vertices[1], vertices[2], clut, op);
        if (count == 4) triangle(vertices[1], vertices[2], vertices[3], clut, op);
    }

    // A face button glyph drawn as an opaque flat polygon becomes part of
    // a key cap box. See prompt_glyphs.hpp.
    bool prompt_part(const Vertex* vertices, unsigned count, Word flat) {
        int x0 = vertices[0].x, x1 = x0, y0 = vertices[0].y, y1 = y0;
        for (unsigned i = 1; i < count; ++i) {
            x0 = std::min(x0, vertices[i].x);
            x1 = std::max(x1, vertices[i].x);
            y0 = std::min(y0, vertices[i].y);
            y1 = std::max(y1, vertices[i].y);
        }
        return add_prompt_part(prompt_boxes, flat, x0, y0, x1, y1, left, top, right, bottom);
    }

    void draw_prompts() {
        for (const auto& box : prompt_boxes) draw_key_cap(vram, box, prompts->label[box.glyph]);
        prompt_boxes.clear();
        for (auto [index, box] : word_caps) {
            // The cap hugs its label inside the old word's box.
            const std::string& label = prompts->button(words[std::size_t(index)].button);
            const int width = int(label.size()) * 4 + 5;
            if (box.x1 - box.x0 + 1 > width) {
                box.x0 = (box.x0 + box.x1 + 1 - width) / 2;
                box.x1 = box.x0 + width - 1;
            }
            draw_key_cap(vram, box, label);
        }
        word_caps.clear();
    }

    // Opaque grey or white text inside a button word's box is not drawn.
    // The word's cap covers the box as it is in VRAM, in the drawing area
    // of its first part.
    bool word_part(const Vertex* vertices, unsigned count, Word rgb) {
        if (!prompts || words.empty() || !prompt_text_color(rgb) || ((rgb >> 24) & 2u) != 0) return false;
        std::array<int, 64> xs{}, ys{};
        if (count > xs.size()) return false;
        for (unsigned i = 0; i < count; ++i) {
            xs[i] = vertices[i].x - offset_x;
            ys[i] = vertices[i].y - offset_y;
        }
        const int index = prompt_word_part(words, xs.data(), ys.data(), count);
        if (index < 0) return false;
        // The split screen draws the same word for each view at another
        // drawing offset, so one box can need a cap in each place.
        const auto& word = words[std::size_t(index)];
        const PromptBox box{0, 0xc0c0c0u, word.x0 + offset_x, word.y0 + offset_y, word.x1 + offset_x,
                            word.y1 + offset_y, left, top, right, bottom};
        const bool drawn = std::any_of(word_caps.begin(), word_caps.end(), [&](const auto& cap) {
            return cap.first == index && cap.second.x0 == box.x0 && cap.second.y0 == box.y0;
        });
        if (!drawn) word_caps.emplace_back(index, box);
        return true;
    }

    void rectangle(const Word* words, unsigned op) {
        const Vertex start = vertex(words[1], words[0]);
        const bool textured = (op & 4) != 0;
        // The small font draws a dot as a 1 by 1 rectangle.
        if (!textured && ((op >> 3) & 3u) == 1u && word_part(&start, 1, words[0])) return;
        const Word uv = textured ? words[2] : 0;
        const Word size = (op & 24) == 0 ? words[2 + textured] : 0;
        const int fixed[] = {0, 1, 8, 16};
        const int w = size != 0 ? size & x_mask : fixed[(op >> 3) & 3u];
        const int h = size != 0 ? (size >> 16) & y_mask : fixed[(op >> 3) & 3u];
        for (int y = std::max(top, start.y); y <= bottom && y < start.y + h; ++y) {
            for (int x = std::max(left, start.x); x <= right && x < start.x + w; ++x) {
                const int u = int(uv & 255u) + (x - start.x) * ((page & 0x1000u) != 0 ? -1 : 1);
                const int v = int((uv >> 8) & 255u) + (y - start.y) * ((page & 0x2000u) != 0 ? -1 : 1);
                shade(x, y, start.color, u, v, uv >> 16, op, false);
            }
        }
    }

    void line(const Word* words, std::size_t size, unsigned op) {
        const bool polyline = (op & 8) != 0;
        const bool gouraud = (op & 16) != 0;
        const bool dither = (page & 0x200u) != 0;
        if (!gouraud && prompts && !this->words.empty()) {
            // The small font draws with flat lines and polylines.
            std::array<Vertex, 64> points{};
            unsigned count = 0;
            points[count++] = vertex(words[1], words[0]);
            for (std::size_t i = 2; i < size - polyline && count < points.size(); ++i)
                points[count++] = vertex(words[i], words[0]);
            if (word_part(points.data(), count, words[0])) return;
        }
        Vertex a = vertex(words[1], words[0]);
        for (std::size_t i = 2; i < size - polyline;) {
            const Word rgb = gouraud ? words[i++] : words[0];
            const Vertex b = vertex(words[i++], rgb);
            const int dx = b.x - a.x, dy = b.y - a.y;
            const int steps = std::max(std::abs(dx), std::abs(dy));
            const int divisor = std::max(1, steps);
            if (std::abs(dx) < 1024 && std::abs(dy) < 512) {
                for (int index = 0; index <= steps; ++index) {
                    const auto lerp = [=](int first, int last) {
                        return (first * (divisor - index) + last * index) / divisor;
                    };
                    const int x = lerp(a.x, b.x), y = lerp(a.y, b.y);
                    if (x < left || x > right || y < top || y > bottom) continue;
                    shade(x, y, {lerp(a.color.r, b.color.r), lerp(a.color.g, b.color.g),
                                 lerp(a.color.b, b.color.b)}, 0, 0, 0, op, dither);
                }
            }
            a = b;
        }
    }

    void upload(const Word* words, unsigned w, unsigned h) {
        const unsigned x = words[1] & x_mask, y = (words[1] >> 16) & y_mask;
        for (unsigned i = 0; i < w * h; ++i) {
            store(x + i % w, y + i / w, Pixel(words[3 + i / 2] >> ((i & 1u) * 16)));
        }
    }

    void copy(const Word* words) {
        const unsigned sx = words[1] & x_mask, sy = (words[1] >> 16) & y_mask;
        const unsigned dx = words[2] & x_mask, dy = (words[2] >> 16) & y_mask;
        const unsigned w = transfer_size(words[3], x_mask), h = transfer_size(words[3] >> 16, y_mask);
        std::vector<Pixel> pixels(w * h);
        for (unsigned y = 0; y < h; ++y)
            for (unsigned x = 0; x < w; ++x) pixels[y * w + x] = read(sx + x, sy + y);
        for (unsigned y = 0; y < h; ++y)
            for (unsigned x = 0; x < w; ++x) store(dx + x, dy + y, pixels[y * w + x]);
    }
};

struct DisplayControl {
    unsigned x = 0, y = 0;
    Word horizontal = 0xc00200u, vertical = 0x40010u, mode = 0;
    bool enabled = false;

    void write(Word word) {
        switch (word >> 24) {
        case 0: *this = {}; break;
        case 3: enabled = (word & 1u) == 0; break;
        case 5: x = word & x_mask; y = (word >> 10) & y_mask; break;
        case 6: horizontal = word & 0xffffffu; break;
        case 7: vertical = word & 0xfffffu; break;
        case 8: mode = word & 0xffu; break;
        }
    }

    GpuDisplay view() const {
        constexpr int dots[] = {10, 8, 5, 4};
        const int step = (mode & 0x40u) != 0 ? 7 : dots[mode & 3u];
        const int clocks = int(horizontal >> 12) - int(horizontal & 0xfffu);
        const int lines = int(vertical >> 10) - int(vertical & 0x3ffu);
        const bool interlaced = (mode & 0x20u) != 0;
        const unsigned width = unsigned((std::max(0, clocks) / step + 2) & ~3);
        const unsigned height = unsigned(std::max(0, lines)) * (interlaced && (mode & 4) ? 2u : 1u);
        return {x, y, width, height, enabled, (mode & 16) != 0, interlaced};
    }
};

std::size_t command_words(const Word* words, std::size_t remaining, unsigned) {
    return gp0_command_words(words, remaining);
}

}

Gp0RasterStats rasterize_gp0_stream(FillVram& vram, const Word* words, std::size_t count,
                                    const std::vector<GpuControlWrite>& controls,
                                    Gp0RasterContext* context, Gp0Coverage* coverage) {
    Raster raster{vram};
    if (coverage) {
        coverage->assign(std::size_t(FillVram::width) * FillVram::height, 0);
        raster.coverage = coverage->data();
    }
    DisplayControl display;
    if (context) {
        raster.left = context->left;
        raster.top = context->top;
        raster.right = context->right;
        raster.bottom = context->bottom;
        raster.offset_x = context->offset_x;
        raster.offset_y = context->offset_y;
        raster.page = context->page;
        raster.texture_window = context->texture_window;
        raster.mask = context->mask;
        raster.prompts = context->prompts;
        raster.words = context->words;
        display.x = context->display_x;
        display.y = context->display_y;
        display.horizontal = context->display_horizontal;
        display.vertical = context->display_vertical;
        display.mode = context->display_mode;
        display.enabled = context->display_enabled;
    }
    Gp0RasterStats stats;
    std::size_t i = 0;
    std::size_t control = 0;
    const auto consume_controls = [&]() {
        while (control < controls.size() && controls[control].gp0_offset <= i) {
            const Word word = controls[control++].word;
            if (word >> 24 == 0) raster.reset();
            display.write(word);
        }
    };
    while (i < count) {
        consume_controls();
        const Word* packet = words + i;
        const unsigned op = packet[0] >> 24;
        const std::size_t length = command_words(packet, count - i, op);
        if (length == 0 || length > count - i) break;
        if (op >= 0x20u && op < 0xe0u) raster.next_command();
        switch (op >> 5) {
        case 0:
            if (op == 2) {
                vram.draw_prim(exe::FillPacket{3u << 24, packet[0], packet[1], packet[2]});
                ++stats.fills;
            } else if (op != 0 && op != 1) {
                ++stats.skipped;
            }
            break;
        case 1: raster.polygon(packet, op); ++stats.polygons; break;
        case 2: raster.line(packet, length, op); ++stats.lines; break;
        case 3: raster.rectangle(packet, op); ++stats.rectangles; break;
        case 4: raster.copy(packet); ++stats.copies; break;
        case 5:
            raster.upload(packet, transfer_size(packet[2], x_mask), transfer_size(packet[2] >> 16, y_mask));
            ++stats.uploads;
            break;
        default:
            if (op >= 0xe1 && op <= 0xe6) {
                raster.environment(op, packet[0]);
                ++stats.env;
            } else {
                ++stats.skipped;
            }
        }
        i += length;
    }
    consume_controls();
    if (raster.prompts) raster.draw_prompts();
    stats.leftover = count - i;
    stats.controls_consumed = control;
    stats.display = display.view();
    if (context) {
        context->left = raster.left;
        context->top = raster.top;
        context->right = raster.right;
        context->bottom = raster.bottom;
        context->offset_x = raster.offset_x;
        context->offset_y = raster.offset_y;
        context->page = raster.page;
        context->texture_window = raster.texture_window;
        context->mask = raster.mask;
        context->display_x = display.x;
        context->display_y = display.y;
        context->display_horizontal = display.horizontal;
        context->display_vertical = display.vertical;
        context->display_mode = display.mode;
        context->display_enabled = display.enabled;
    }
    return stats;
}

}
