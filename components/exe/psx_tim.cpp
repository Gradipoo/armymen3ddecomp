// SPDX-License-Identifier: GPL-3.0-or-later
#include "psx_tim.hpp"

namespace am3d::exe {
namespace {

bool read_u16(const std::uint8_t* bytes, std::size_t size, std::size_t at, unsigned* out) {
    if (at > size || size - at < 2u)
        return false;
    *out = bytes[at] | (static_cast<unsigned>(bytes[at + 1]) << 8);
    return true;
}

bool read_u32(const std::uint8_t* bytes, std::size_t size, std::size_t at, unsigned* out) {
    if (at > size || size - at < 4u)
        return false;
    *out = bytes[at] | (static_cast<unsigned>(bytes[at + 1]) << 8) |
           (static_cast<unsigned>(bytes[at + 2]) << 16) |
           (static_cast<unsigned>(bytes[at + 3]) << 24);
    return true;
}

}  // namespace

PsxTim decode_psx_tim(const std::uint8_t* bytes, std::size_t size) {
    PsxTim image{};
    unsigned magic = 0, flag = 0;
    if (!read_u32(bytes, size, 0, &magic) || magic != 0x10u)
        return image;
    if (!read_u32(bytes, size, 4, &flag))
        return image;
    const unsigned depth = flag & 7u;
    const bool has_clut = (flag & 8u) != 0;
    if (depth > 2u)
        return image;
    std::size_t at = 8;
    unsigned clut_colors = 0;
    std::size_t colors_at = 0;
    if (has_clut) {
        unsigned clut_bytes = 0, clut_w = 0, clut_h = 0;
        if (!read_u32(bytes, size, at, &clut_bytes) || clut_bytes < 12u)
            return image;
        if (!read_u16(bytes, size, at + 8, &clut_w) || !read_u16(bytes, size, at + 10, &clut_h))
            return image;
        if (clut_w == 0 || clut_h == 0)
            return image;
        clut_colors = clut_w * clut_h;
        if (clut_bytes != 12u + clut_colors * 2u)
            return image;
        colors_at = at + 12;
        at += clut_bytes;
    } else if (depth != 2u) {
        return image;
    }
    unsigned image_bytes = 0, word_w = 0, image_h = 0;
    if (!read_u32(bytes, size, at, &image_bytes) || image_bytes < 12u)
        return image;
    if (!read_u16(bytes, size, at + 8, &word_w) || !read_u16(bytes, size, at + 10, &image_h))
        return image;
    if (word_w == 0 || image_h == 0)
        return image;
    if (image_bytes != 12u + static_cast<unsigned>(word_w) * 2u * image_h)
        return image;
    if (at + image_bytes != size)
        return image;
    const unsigned pixels_per_word = depth == 0 ? 4u : depth == 1 ? 2u : 1u;
    image.width = word_w * pixels_per_word;
    image.height = image_h;
    image.flag = flag;
    image.pixels.assign(static_cast<std::size_t>(image.width) * image.height, 0);
    const std::size_t pixels_at = at + 12;
    for (unsigned row = 0; row < image_h; ++row) {
        for (unsigned word_i = 0; word_i < word_w; ++word_i) {
            unsigned packed = 0;
            if (!read_u16(bytes, size, pixels_at + (row * word_w + word_i) * 2u, &packed))
                return PsxTim{};
            for (unsigned sub = 0; sub < pixels_per_word; ++sub) {
                std::uint16_t color = 0;
                if (depth == 2) {
                    color = static_cast<std::uint16_t>(packed & 0x7fffu);
                } else {
                    const unsigned shift = depth == 0 ? sub * 4u : sub * 8u;
                    const unsigned mask = depth == 0 ? 0xfu : 0xffu;
                    const unsigned index = (packed >> shift) & mask;
                    if (index >= clut_colors)
                        return PsxTim{};
                    unsigned raw = 0;
                    if (!read_u16(bytes, size, colors_at + index * 2u, &raw))
                        return PsxTim{};
                    if (index == 0 || raw == 0)
                        continue;
                    color = static_cast<std::uint16_t>(raw & 0x7fffu);
                }
                image.pixels[row * image.width + word_i * pixels_per_word + sub] = color;
            }
        }
    }
    image.ok = true;
    return image;
}

}  // namespace am3d::exe
