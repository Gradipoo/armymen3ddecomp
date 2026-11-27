// SPDX-License-Identifier: GPL-3.0-or-later
#include "alp1_map_span.hpp"

#include "psx_tim.hpp"

#include <fstream>
#include <vector>

namespace am3d::exe {
namespace {

std::uint32_t read_le32(const std::uint8_t* data) {
    return static_cast<std::uint32_t>(data[0]) |
           (static_cast<std::uint32_t>(data[1]) << 8u) |
           (static_cast<std::uint32_t>(data[2]) << 16u) |
           (static_cast<std::uint32_t>(data[3]) << 24u);
}

std::vector<std::uint8_t> read_file(const std::filesystem::path& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in)
        return {};
    in.seekg(0, std::ios::end);
    const auto length = in.tellg();
    if (length <= 0)
        return {};
    in.seekg(0);
    std::vector<std::uint8_t> bytes(static_cast<std::size_t>(length));
    in.read(reinterpret_cast<char*>(bytes.data()), length);
    if (!in)
        return {};
    return bytes;
}

const PsxTim* texture_for(const std::vector<PsxTim>& images, int index) {
    if (index < 0 || static_cast<std::size_t>(index) >= images.size())
        return nullptr;
    if (!images[static_cast<std::size_t>(index)].ok)
        return nullptr;
    return &images[static_cast<std::size_t>(index)];
}

}  // namespace

TmsDirectory read_tms_directory(const std::uint8_t* bytes, std::size_t size) {
    TmsDirectory out{};
    if (bytes == nullptr || size < 4u)
        return out;
    const unsigned count = read_le32(bytes);
    if (count == 0u || count > 256u)
        return out;
    const std::size_t names = 4u + static_cast<std::size_t>(count) * 16u;
    if (size < names)
        return out;
    std::size_t at = names;
    for (unsigned i = 0; i < count; ++i) {
        if (at + 4u > size)
            return TmsDirectory{};
        const unsigned length = read_le32(bytes + at);
        at += 4u;
        if (length < 8u || at + length > size)
            return TmsDirectory{};
        const PsxTim image = decode_psx_tim(bytes + at, length);
        if (!image.ok)
            return TmsDirectory{};
        out.widths.push_back(static_cast<std::uint16_t>(image.width));
        out.heights.push_back(static_cast<std::uint16_t>(image.height));
        out.flags.push_back(image.flag);
        at += length;
    }
    if (at != size)
        return TmsDirectory{};
    out.count = count;
    out.ok = true;
    return out;
}

TexturedMapSpan textured_map_span(const std::uint8_t* map, std::size_t map_size,
                                  const std::uint8_t* tms, std::size_t tms_size,
                                  unsigned cell_x, unsigned cell_y,
                                  unsigned cols, unsigned rows, unsigned scale) {
    TexturedMapSpan span{};
    const std::size_t need = kMapHeader + static_cast<std::size_t>(kMapGrid) * kMapGrid * 4u;
    if (map == nullptr || map_size < need || cols == 0 || rows == 0 || scale == 0)
        return span;
    if (cell_x + cols > kMapGrid || cell_y + rows > kMapGrid)
        return span;
    if (tms == nullptr || tms_size < 4u)
        return span;
    const unsigned count = read_le32(tms);
    std::vector<PsxTim> images;
    images.reserve(count);
    std::size_t at = 4u + static_cast<std::size_t>(count) * 16u;
    for (unsigned i = 0; i < count; ++i) {
        if (at + 4u > tms_size)
            return span;
        const unsigned length = read_le32(tms + at);
        at += 4u;
        if (at + length > tms_size)
            return span;
        images.push_back(decode_psx_tim(tms + at, length));
        at += length;
    }
    span.cell_x = cell_x;
    span.cell_y = cell_y;
    span.cols = cols;
    span.rows = rows;
    span.scale = scale;
    span.pixels.assign(static_cast<std::size_t>(cols * scale) * rows * scale, 0);
    for (unsigned row = 0; row < rows; ++row) {
        for (unsigned col = 0; col < cols; ++col) {
            const std::size_t cell_at =
                kMapHeader +
                (static_cast<std::size_t>(cell_y + row) * kMapGrid + (cell_x + col)) * 4u;
            const std::uint32_t word = read_le32(map + cell_at);
            const PsxTim* image = texture_for(images, map_cell_texture(word));
            for (unsigned py = 0; py < scale; ++py) {
                for (unsigned px = 0; px < scale; ++px) {
                    std::uint16_t color = 0;
                    if (image != nullptr && image->width != 0 && image->height != 0) {
                        const unsigned sx = (px * image->width) / scale;
                        const unsigned sy = (py * image->height) / scale;
                        color = image->pixels[sy * image->width + sx];
                    }
                    const std::size_t out =
                        (static_cast<std::size_t>(row) * scale + py) * cols * scale +
                        col * scale + px;
                    span.pixels[out] = color;
                }
            }
        }
    }
    span.ok = true;
    return span;
}

TexturedMapSpan load_alp1_textured_span(const std::filesystem::path& disc_root) {
    const auto map = read_file(disc_root / "DATA" / "ALP1.MAP");
    const auto tms = read_file(disc_root / "DATA" / "ALP1.TMS");
    // File offset 0xe00 is GLB span 0. Cell (0xe00 - 0x14) / 4 = 891 = 3*256+123.
    return textured_map_span(map.data(), map.size(), tms.data(), tms.size(), 123u, 3u, 16u, 16u,
                             4u);
}

}  // namespace am3d::exe
