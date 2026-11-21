// SPDX-License-Identifier: GPL-3.0-or-later
#include "alp1_glb_map_index.hpp"

#include "disc_data_file_read.hpp"

#include <cstdint>
#include <vector>

namespace am3d::exe {
namespace {

constexpr std::size_t kMaxGlbTableDwords = 64u;
constexpr std::size_t kGlbReadCap = 65536u;
constexpr std::size_t kMapReadCap = 512u * 1024u;

std::uint32_t read_le32(const std::uint8_t* data, std::size_t offset) {
    return static_cast<std::uint32_t>(data[offset]) |
           (static_cast<std::uint32_t>(data[offset + 1u]) << 8u) |
           (static_cast<std::uint32_t>(data[offset + 2u]) << 16u) |
           (static_cast<std::uint32_t>(data[offset + 3u]) << 24u);
}

}  // namespace

Alp1GlbMapIndexResult parse_alp1_glb_map_spans(const std::uint8_t* glb_bytes,
                                                 std::size_t glb_size,
                                                 std::uint32_t map_bytes) {
    Alp1GlbMapIndexResult result{};
    result.map_bytes = map_bytes;
    if (glb_bytes == nullptr || glb_size < 4u || map_bytes == 0u) {
        return result;
    }
    std::vector<std::uint32_t> offsets;
    for (std::size_t index = 0u; index < kMaxGlbTableDwords; ++index) {
        const std::size_t off = index * 4u;
        if (off + 4u > glb_size) {
            break;
        }
        const std::uint32_t value = read_le32(glb_bytes, off);
        if (value == 0u) {
            break;
        }
        if (value >= map_bytes) {
            return result;
        }
        offsets.push_back(value);
    }
    if (offsets.empty()) {
        return result;
    }
    result.spans.reserve(offsets.size());
    for (std::size_t i = 0u; i < offsets.size(); ++i) {
        const std::uint32_t start = offsets[i];
        const std::uint32_t end =
            (i + 1u < offsets.size()) ? offsets[i + 1u] : map_bytes;
        if (end <= start || end > map_bytes) {
            return result;
        }
        result.spans.push_back(Alp1MapSpan{start, end - start});
    }
    result.ok = true;
    return result;
}

Alp1GlbMapIndexResult load_alp1_glb_map_spans_from_disc_root(
    const std::filesystem::path& disc_root) {
    const std::filesystem::path map_path = disc_root / MissionSliceDeclaration::kMapPath;
    const std::filesystem::path glb_path = disc_root / MissionSliceDeclaration::kGlbPath;
    std::vector<std::uint8_t> map_buffer(kMapReadCap);
    const am3d::platform::DiscDataFileReadResult map_read = am3d::platform::read_disc_data_file(
        map_path, kMapReadCap, map_buffer.data());
    if (!map_read.ok || map_read.bytes_read == 0u) {
        return {};
    }
    std::vector<std::uint8_t> glb_buffer(kGlbReadCap);
    const am3d::platform::DiscDataFileReadResult glb_read = am3d::platform::read_disc_data_file(
        glb_path, kGlbReadCap, glb_buffer.data());
    if (!glb_read.ok || glb_read.bytes_read < 4u) {
        return {};
    }
    return parse_alp1_glb_map_spans(glb_buffer.data(), glb_read.bytes_read,
                                    static_cast<std::uint32_t>(map_read.bytes_read));
}

}  // namespace am3d::exe