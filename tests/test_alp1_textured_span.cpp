// SPDX-License-Identifier: GPL-3.0-or-later
#include "alp1_map_span.hpp"
#include "psx_tim.hpp"

#include <cstdint>
#include <vector>

namespace {

std::vector<std::uint8_t> tiny_tim() {
    // 4-bit, 16 colors, one word, four texels. Every index is 1. Color 1 is 0x7c00.
    std::vector<std::uint8_t> bytes(8 + 44 + 14, 0);
    bytes[0] = 0x10;
    bytes[4] = 0x08;
    bytes[8] = 0x2c;
    bytes[16] = 16;
    bytes[18] = 1;
    bytes[22] = 0x00;
    bytes[23] = 0x7c;
    bytes[52] = 0x0e;
    bytes[60] = 1;
    bytes[62] = 1;
    bytes[64] = 0x11;
    bytes[65] = 0x11;
    return bytes;
}

}  // namespace

int main() {
    const std::uint32_t cell = (39u << 13) | (17u << 5);
    if (am3d::exe::map_cell_height(cell) != 17)
        return 1;
    if (am3d::exe::map_cell_texture(cell) != 38)
        return 2;
    if (am3d::exe::map_cell_texture(0) != -1)
        return 3;

    const auto tim = tiny_tim();
    const auto image = am3d::exe::decode_psx_tim(tim.data(), tim.size());
    if (!image.ok || image.width != 4 || image.height != 1 || image.pixels[1] != 0x7c00)
        return 4;

    std::vector<std::uint8_t> tms = {1, 0, 0, 0};
    tms.resize(4 + 16, 0);
    tms[4] = 'A';
    const auto length = static_cast<std::uint32_t>(tim.size());
    tms.push_back(static_cast<std::uint8_t>(length));
    tms.push_back(static_cast<std::uint8_t>(length >> 8));
    tms.push_back(static_cast<std::uint8_t>(length >> 16));
    tms.push_back(static_cast<std::uint8_t>(length >> 24));
    tms.insert(tms.end(), tim.begin(), tim.end());
    const auto directory = am3d::exe::read_tms_directory(tms.data(), tms.size());
    if (!directory.ok || directory.count != 1 || directory.widths[0] != 4)
        return 5;

    std::vector<std::uint8_t> map(am3d::exe::kMapHeader + 256u * 256u * 4u, 0);
    const std::size_t at = am3d::exe::kMapHeader + (3u * 256u + 123u) * 4u;
    // Texture slot 1 is bit 13, which is bit 5 of the second byte.
    map[at + 1] = static_cast<std::uint8_t>(1u << 5);
    const auto span = am3d::exe::textured_map_span(map.data(), map.size(), tms.data(), tms.size(),
                                                   123u, 3u, 1u, 1u, 2u);
    if (!span.ok || span.pixels.size() != 4 || span.pixels[1] == 0)
        return 6;
    std::vector<std::uint32_t> cells(256u * 256u, 0x3404e223u);
    am3d::exe::map_scale_height_bits(cells.data(), 98, 0);
    if (cells[0] != 0x3404e0c3u || cells[255u + 255u * 256u] != 0x3404e0c3u)
        return 7;
    return 0;
}
