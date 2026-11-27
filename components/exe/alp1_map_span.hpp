// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <vector>

namespace am3d::exe {

// MAP body is file+0x14, 256 by 256 words. 0x80026d04 walks that grid.
// Bits 5-12 are the field that walk scales. Bits 13-18 are the texture
// slot at 0x8001ddf0: (word >> 13) & 0x3f, then minus 1. Zero means none.
inline constexpr unsigned kMapGrid = 256u;
inline constexpr std::size_t kMapHeader = 0x14u;

inline int map_cell_height(std::uint32_t word) {
    return static_cast<int>((word >> 5) & 0xffu);
}

inline int map_cell_texture(std::uint32_t word) {
    const int slot = static_cast<int>((word >> 13) & 0x3fu);
    return slot == 0 ? -1 : slot - 1;
}

// Cell address from 0x80027060 through 0x80027088. Returns the byte offset
// from the map body, or -1 when the position is outside the tested range.
// 0x800272a4. Bilinear sample of the 0x1fe0 field. Returns 0 outside
// the map. The grid is the body the retail code loads from 0x800a0238.
std::int32_t map_ground_height(const std::uint32_t* cells, std::int32_t world_x,
                               std::int32_t world_z);

inline int map_body_offset(std::int32_t world_x, std::int32_t world_z) {
    if (world_x < 0 || world_z < 0 || world_x > 0x3ffff || world_z > 0x3ffff)
        return -1;
    const int cell_x = world_x >> 10;
    const int cell_z = world_z >> 10;
    return (((cell_z + 1) << 8) + cell_x) << 2;
}

struct TmsDirectory {
    bool ok = false;
    unsigned count = 0;
    // Parallel to the 16-byte names. Each image is one TIM.
    std::vector<std::uint16_t> widths;
    std::vector<std::uint16_t> heights;
    std::vector<unsigned> flags;
};

// Owner ALP1.TMS: word 0 is the name count, then 16-byte names, then one
// record per name. A record is a little-endian byte length and that many
// TIM bytes. 64 records fill the file.
TmsDirectory read_tms_directory(const std::uint8_t* bytes, std::size_t size);

struct TexturedMapSpan {
    bool ok = false;
    unsigned cell_x = 0;
    unsigned cell_y = 0;
    unsigned cols = 0;
    unsigned rows = 0;
    unsigned scale = 0;
    std::vector<std::uint16_t> pixels;
};

// 0x80026d04. For each column from start_x through 255, and each row,
// bits 5-12 are multiplied by factor and shifted right 8, then stored.
// Index is x + y*256. The retail body loads the grid from 0x800a0238.
void map_scale_height_bits(std::uint32_t* cells, std::uint8_t factor, std::uint32_t start_x);

// A perspective view of a cell window. X and Z are cell*1024, from the
// shift by 10 at 0x80027060. Y is bits 5-12. This is not the gameplay camera.
struct TerrainView {
    bool ok = false;
    unsigned width = 0;
    unsigned height = 0;
    unsigned cell_x = 0;
    unsigned cell_y = 0;
    std::vector<std::uint16_t> pixels;
};

TerrainView project_map_window(const std::uint8_t* map, std::size_t map_size,
                               const std::uint8_t* tms, std::size_t tms_size,
                               unsigned cell_x, unsigned cell_y,
                               unsigned cols, unsigned rows);

TerrainView load_alp1_terrain_view(const std::filesystem::path& disc_root,
                                   unsigned cell_x, unsigned cell_y);

// GLB span 0 begins at file offset 0xe00, which is cell x 123, y 3.
TexturedMapSpan textured_map_span(const std::uint8_t* map, std::size_t map_size,
                                  const std::uint8_t* tms, std::size_t tms_size,
                                  unsigned cell_x, unsigned cell_y,
                                  unsigned cols, unsigned rows, unsigned scale);

TexturedMapSpan load_alp1_textured_span(const std::filesystem::path& disc_root);

}  // namespace am3d::exe
