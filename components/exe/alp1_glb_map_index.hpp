// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "mission_movement_slice.hpp"

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <vector>

namespace am3d::exe {

struct Alp1MapSpan {
    std::uint32_t offset = 0u;
    std::uint32_t size = 0u;
};

struct Alp1GlbMapIndexResult {
    bool ok = false;
    std::uint32_t map_bytes = 0u;
    std::vector<Alp1MapSpan> spans;
};

// Behavior reference: docs/research/re/alp1-glb-map-index.md.
Alp1GlbMapIndexResult parse_alp1_glb_map_spans(const std::uint8_t* glb_bytes,
                                                 std::size_t glb_size,
                                                 std::uint32_t map_bytes);
Alp1GlbMapIndexResult load_alp1_glb_map_spans_from_disc_root(
    const std::filesystem::path& disc_root);

}  // namespace am3d::exe