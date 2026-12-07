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

std::int32_t map_ground_height(const std::uint32_t* cells, std::int32_t world_x,
                               std::int32_t world_z) {
    if (cells == nullptr || world_x < 0 || world_z < 0 || world_x > 0x3ffff || world_z > 0x3ffff)
        return 0;
    const std::int32_t cell_x = world_x >> 10;
    std::int32_t frac_x = world_x - (cell_x << 10);
    const std::int32_t cell_z = world_z >> 10;
    const std::int32_t frac_z = world_z - (cell_z << 10);
    auto word = [&](int cx, int cz) -> std::uint32_t {
        if (cx < 0 || cz < 0 || cx >= static_cast<int>(kMapGrid) || cz >= static_cast<int>(kMapGrid))
            return 0;
        return cells[static_cast<std::size_t>(cz) * kMapGrid + static_cast<std::size_t>(cx)];
    };
    const std::uint32_t north = word(cell_x, cell_z + 1);
    const std::int32_t h00 = static_cast<std::int32_t>(word(cell_x, cell_z) & 0x1fe0u);
    const std::int32_t h10 = static_cast<std::int32_t>(word(cell_x + 1, cell_z) & 0x1fe0u);
    const std::int32_t h01 = static_cast<std::int32_t>(north & 0x1fe0u);
    const std::int32_t h11 = static_cast<std::int32_t>(word(cell_x + 1, cell_z + 1) & 0x1fe0u);
    std::int32_t base;
    std::int32_t other;
    std::int32_t across;
    if ((north & 8u) == 0u) {
        frac_x = 0x3ff - frac_x;
        base = h10;
        other = h01;
        across = h00;
    } else {
        base = h00;
        other = h11;
        across = h10;
    }
    if (frac_z < frac_x) {
        if (frac_x == 0)
            return base;
        const std::int32_t rise = (frac_x * (other - base)) >> 10;
        const std::int32_t span = (frac_x * (across - base)) >> 10;
        const std::int32_t delta = rise - span;
        return (frac_z * delta) / frac_x + base + span;
    }
    if (frac_z == 0)
        return base;
    const std::int32_t rise = (frac_z * (other - base)) >> 10;
    const std::int32_t span = (frac_z * (across - base)) >> 10;
    const std::int32_t delta = rise - span;
    return (frac_x * delta) / frac_z + base + span;
}

void map_scale_height_bits(std::uint32_t* cells, std::uint8_t factor, std::uint32_t start_x) {
    if (cells == nullptr)
        return;
    for (std::uint32_t x = start_x; x < kMapGrid; ++x) {
        for (std::uint32_t y = 0; y < kMapGrid; ++y) {
            std::uint32_t& word = cells[x + y * kMapGrid];
            const std::uint32_t field = ((word & 0x1fe0u) >> 5) * factor;
            word = (word & ~0x1fe0u) | ((field >> 8) << 5);
        }
    }
}

struct Camera {
    int x;
    int y;
    int z;
};

struct Proj {
    int x;
    int y;
    int depth;
    bool ok;
};

Proj project_point(Camera camera, int wx, int wy, int wz) {
    const int depth = camera.z - wz;
    Proj out{0, 0, depth, false};
    if (depth < 256)
        return out;
    out.x = 110 + (wx - camera.x) * 160 / depth;
    out.y = 70 - (wy - camera.y) * 160 / depth;
    out.ok = true;
    return out;
}

void paint_span(TerrainView& view, int x, int y, std::uint16_t color) {
    if (!view.ok && view.pixels.empty())
        return;
    if (x < 0 || y < 0 || static_cast<unsigned>(x) >= view.width ||
        static_cast<unsigned>(y) >= view.height || color == 0)
        return;
    view.pixels[static_cast<unsigned>(y) * view.width + static_cast<unsigned>(x)] = color;
}

void fill_tri(TerrainView& view, Proj a, Proj b, Proj c, std::uint16_t color) {
    if (!a.ok || !b.ok || !c.ok || color == 0)
        return;
    int min_x = a.x < b.x ? a.x : b.x;
    min_x = min_x < c.x ? min_x : c.x;
    int max_x = a.x > b.x ? a.x : b.x;
    max_x = max_x > c.x ? max_x : c.x;
    int min_y = a.y < b.y ? a.y : b.y;
    min_y = min_y < c.y ? min_y : c.y;
    int max_y = a.y > b.y ? a.y : b.y;
    max_y = max_y > c.y ? max_y : c.y;
    if (min_x < 0)
        min_x = 0;
    if (min_y < 0)
        min_y = 0;
    if (max_x >= static_cast<int>(view.width))
        max_x = static_cast<int>(view.width) - 1;
    if (max_y >= static_cast<int>(view.height))
        max_y = static_cast<int>(view.height) - 1;
    const int area = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
    if (area == 0)
        return;
    for (int y = min_y; y <= max_y; ++y) {
        for (int x = min_x; x <= max_x; ++x) {
            const int w0 = (b.x - a.x) * (y - a.y) - (b.y - a.y) * (x - a.x);
            const int w1 = (c.x - b.x) * (y - b.y) - (c.y - b.y) * (x - b.x);
            const int w2 = (a.x - c.x) * (y - c.y) - (a.y - c.y) * (x - c.x);
            if ((area > 0 && w0 >= 0 && w1 >= 0 && w2 >= 0) ||
                (area < 0 && w0 <= 0 && w1 <= 0 && w2 <= 0))
                paint_span(view, x, y, color);
        }
    }
}

std::uint16_t texture_color(const std::vector<PsxTim>& images, int index, int height) {
    const PsxTim* image = texture_for(images, index);
    if (image == nullptr || image->pixels.empty()) {
        const unsigned shade = static_cast<unsigned>(height & 31u);
        return static_cast<std::uint16_t>((shade << 10) | (shade << 5) | shade);
    }
    const std::size_t at = (image->height / 2u) * image->width + image->width / 2u;
    const std::uint16_t color = image->pixels[at];
    return color != 0 ? color : static_cast<std::uint16_t>(0x421u);
}

TerrainView project_map_window(const std::uint8_t* map, std::size_t map_size,
                               const std::uint8_t* tms, std::size_t tms_size,
                               unsigned cell_x, unsigned cell_y,
                               unsigned cols, unsigned rows) {
    TerrainView view{};
    const std::size_t need = kMapHeader + static_cast<std::size_t>(kMapGrid) * kMapGrid * 4u;
    if (map == nullptr || map_size < need || cols < 2u || rows < 2u)
        return view;
    if (cell_x + cols > kMapGrid || cell_y + rows > kMapGrid)
        return view;
    std::vector<PsxTim> images;
    if (tms != nullptr && tms_size >= 4u) {
        const unsigned count = read_le32(tms);
        std::size_t at = 4u + static_cast<std::size_t>(count) * 16u;
        images.reserve(count);
        for (unsigned i = 0; i < count && at + 4u <= tms_size; ++i) {
            const unsigned length = read_le32(tms + at);
            at += 4u;
            if (at + length > tms_size)
                break;
            images.push_back(decode_psx_tim(tms + at, length));
            at += length;
        }
    }
    view.width = 220;
    view.height = 140;
    view.cell_x = cell_x;
    view.cell_y = cell_y;
    view.pixels.assign(static_cast<std::size_t>(view.width) * view.height, 0);
    view.ok = true;
    const unsigned mid_x = cell_x + cols / 2u;
    const unsigned mid_y = cell_y + rows / 2u;
    const std::size_t mid_at = kMapHeader + (static_cast<std::size_t>(mid_y) * kMapGrid + mid_x) * 4u;
    // 0x8002708c subtracts the masked 0x1fe0 fields, so that is the
    // elevation unit used here, not the shifted count from bits 5-12.
    const int mid_h = static_cast<int>(read_le32(map + mid_at) & 0x1fe0u);
    const Camera camera{
        static_cast<int>(mid_x) * 1024,
        mid_h + 1200,
        static_cast<int>(cell_y + rows + 3u) * 1024,
    };
    auto height_at = [&](unsigned x, unsigned y) {
        const std::size_t at = kMapHeader + (static_cast<std::size_t>(y) * kMapGrid + x) * 4u;
        return static_cast<int>(read_le32(map + at) & 0x1fe0u);
    };
    auto word_at = [&](unsigned x, unsigned y) {
        const std::size_t at = kMapHeader + (static_cast<std::size_t>(y) * kMapGrid + x) * 4u;
        return read_le32(map + at);
    };
    for (unsigned y = 0; y < rows - 1u; ++y) {
        for (unsigned x = 0; x < cols - 1u; ++x) {
            const unsigned cx = cell_x + x;
            const unsigned cy = cell_y + y;
            const std::uint32_t word = word_at(cx, cy);
            const std::uint16_t color = texture_color(images, map_cell_texture(word), height_at(cx, cy));
            const Proj p00 = project_point(camera, static_cast<int>(cx) * 1024, height_at(cx, cy),
                                           static_cast<int>(cy) * 1024);
            const Proj p10 = project_point(camera, static_cast<int>(cx + 1u) * 1024, height_at(cx + 1u, cy),
                                           static_cast<int>(cy) * 1024);
            const Proj p11 = project_point(camera, static_cast<int>(cx + 1u) * 1024,
                                           height_at(cx + 1u, cy + 1u), static_cast<int>(cy + 1u) * 1024);
            const Proj p01 = project_point(camera, static_cast<int>(cx) * 1024, height_at(cx, cy + 1u),
                                           static_cast<int>(cy + 1u) * 1024);
            fill_tri(view, p00, p10, p11, color);
            fill_tri(view, p00, p11, p01, color);
        }
    }
    return view;
}

TerrainView load_alp1_terrain_view(const std::filesystem::path& disc_root,
                                   unsigned cell_x, unsigned cell_y) {
    const auto map = read_file(disc_root / "DATA" / "ALP1.MAP");
    const auto tms = read_file(disc_root / "DATA" / "ALP1.TMS");
    unsigned origin_x = cell_x > 16u ? cell_x - 16u : 0u;
    unsigned origin_y = cell_y > 16u ? cell_y - 16u : 0u;
    if (origin_x + 32u > kMapGrid)
        origin_x = kMapGrid - 32u;
    if (origin_y + 32u > kMapGrid)
        origin_y = kMapGrid - 32u;
    return project_map_window(map.data(), map.size(), tms.data(), tms.size(), origin_x, origin_y,
                             32u, 32u);
}

TexturedMapSpan load_alp1_textured_span(const std::filesystem::path& disc_root) {
    const auto map = read_file(disc_root / "DATA" / "ALP1.MAP");
    const auto tms = read_file(disc_root / "DATA" / "ALP1.TMS");
    // File offset 0xe00 is GLB span 0. Cell (0xe00 - 0x14) / 4 = 891 = 3*256+123.
    return textured_map_span(map.data(), map.size(), tms.data(), tms.size(), 123u, 3u, 16u, 16u,
                             4u);
}

}  // namespace am3d::exe
