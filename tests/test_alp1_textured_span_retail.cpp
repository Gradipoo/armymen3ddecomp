// SPDX-License-Identifier: GPL-3.0-or-later
#include "alp1_map_span.hpp"
#include "alp1_scn.hpp"

#include <filesystem>
#include <fstream>
#include <vector>

namespace {

constexpr int kSkipNoDisc = 77;

std::filesystem::path resolve_disc_root() {
    if (std::filesystem::is_directory("build/disc"))
        return "build/disc";
    if (std::filesystem::is_directory("disc"))
        return "disc";
    return {};
}

}  // namespace

int main() {
    const auto root = resolve_disc_root();
    const auto tms_path = root / "DATA" / "ALP1.TMS";
    if (root.empty() || !std::filesystem::is_regular_file(tms_path))
        return kSkipNoDisc;
    std::ifstream in(tms_path, std::ios::binary);
    std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(in)),
                                    std::istreambuf_iterator<char>());
    const auto directory = am3d::exe::read_tms_directory(bytes.data(), bytes.size());
    if (!directory.ok || directory.count != 64u)
        return 1;
    unsigned flagged[3] = {};
    for (unsigned flag : directory.flags) {
        if (flag == 0x8u)
            flagged[0] += 1u;
        else if (flag == 0x9u)
            flagged[1] += 1u;
        else if (flag == 0x2u)
            flagged[2] += 1u;
        else
            return 2;
    }
    if (flagged[0] != 61u || flagged[1] != 2u || flagged[2] != 1u)
        return 3;
    const auto span = am3d::exe::load_alp1_textured_span(root);
    if (!span.ok || span.cell_x != 123u || span.cell_y != 3u || span.pixels.empty())
        return 4;
    bool painted = false;
    for (std::uint16_t color : span.pixels) {
        if (color != 0)
            painted = true;
    }
    if (!painted)
        return 5;
    const auto view = am3d::exe::load_alp1_terrain_view(root, 128u, 128u);
    if (!view.ok || view.cell_x != 112u || view.width != 220u)
        return 6;
    unsigned colors = 0;
    std::uint16_t seen[8] = {};
    for (std::uint16_t color : view.pixels) {
        if (color == 0)
            continue;
        bool known = false;
        for (unsigned i = 0; i < colors; ++i) {
            if (seen[i] == color)
                known = true;
        }
        if (!known && colors < 8u)
            seen[colors++] = color;
    }
    if (colors < 2u)
        return 7;
    const auto player = am3d::exe::load_alp1_scn_player(root);
    if (!player.ok || player.world_x != 0x3b640 || player.world_z != 0x1f29f ||
        player.cell_x != 237u || player.cell_y != 124u)
        return 8;
    return 0;
}
